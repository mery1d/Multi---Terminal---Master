"""
设备管理器
管理所有用户的设备对象，提供设备生命周期管理
"""
import json
import threading
from typing import Dict, List, Optional, Any
from datetime import datetime

from App.models import Device, User
from App.exts import db
import logging
# 创建模块专用日志器
logger = logging.getLogger(__name__)
from App.Mqtt.mqtt_ext import mqtt_service
from .smart_device import SmartDevice


class DeviceManager:
    """全局设备管理器"""
    
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls):
        if cls._instance is None:
            with cls._lock:
                if cls._instance is None:
                    cls._instance = super(DeviceManager, cls).__new__(cls)
                    cls._instance._initialized = False
        return cls._instance
    
    def __init__(self):
        if self._initialized:
            return
            
        self._initialized = True
        self.devices: Dict[str, Dict[str, SmartDevice]] = {}  # {user_id: {device_sn: SmartDevice}}
        self.user_subscriptions: Dict[str, List[str]] = {}  # {user_id: [topic_list]}
        
        logger.info("设备管理器已初始化")
    
    def get_user_devices(self, user_id: str) -> List[SmartDevice]:
        """获取用户的所有设备对象"""
        user_devices = self.devices.get(str(user_id), {})
        return list(user_devices.values())
    
    def get_device(self, user_id: str, device_sn: str) -> Optional[SmartDevice]:
        """获取特定设备对象"""
        user_devices = self.devices.get(str(user_id), {})
        return user_devices.get(device_sn)
    
    def add_device(self, user_id: str, device_sn: str, device_data: Optional[Dict] = None) -> SmartDevice:
        """添加设备到管理器"""
        user_id_str = str(user_id)
        
        if user_id_str not in self.devices:
            self.devices[user_id_str] = {}
        
        # 检查设备是否已存在
        if device_sn in self.devices[user_id_str]:
            return self.devices[user_id_str][device_sn]
        
        # 创建新设备对象
        device = SmartDevice(device_sn, user_id, device_data)
        self.devices[user_id_str][device_sn] = device
        
        logger.info(f"设备 {device_sn} 已添加到用户 {user_id} 的管理器")
        return device
    
    def remove_device(self, user_id: str, device_sn: str) -> bool:
        """从管理器中移除设备"""
        user_id_str = str(user_id)
        
        if user_id_str in self.devices and device_sn in self.devices[user_id_str]:
            device = self.devices[user_id_str][device_sn]
            device.cleanup()
            del self.devices[user_id_str][device_sn]
            
            logger.info(f"设备 {device_sn} 已从用户 {user_id} 的管理器移除")
            return True
        
        return False
    
    def load_user_devices(self, user_id: str) -> List[SmartDevice]:
        """从数据库加载用户的所有设备"""
        user_id_str = str(user_id)
        
        # 先清理现有设备
        if user_id_str in self.devices:
            for device in list(self.devices[user_id_str].values()):
                device.cleanup()
            self.devices[user_id_str] = {}
        
        # 从数据库加载设备
        devices = Device.query.filter_by(
            user_id=user_id
        ).all()
        
        loaded_devices = []
        for device_db in devices:
            device_data = {
                'id': device_db.id,
                'device_name': device_db.device_name,
                'device_mac': device_db.device_mac,
                'online': device_db.status == 1,
                'last_seen': device_db.last_seen_at.isoformat() if device_db.last_seen_at else None,
                'created_at': device_db.created_at.isoformat() if device_db.created_at else None
            }
            
            device = self.add_device(user_id, device_db.device_sn, device_data)
            loaded_devices.append(device)
            
            # 要求设备上报全量数据
            device.send_command('sync_request', {'type': 'full_sync'})
        
        logger.info(f"已为用户 {user_id} 加载 {len(loaded_devices)} 个设备")
        return loaded_devices
    
    def get_all_devices(self) -> List[SmartDevice]:
        """获取所有设备对象"""
        all_devices = []
        for user_devices in self.devices.values():
            all_devices.extend(user_devices.values())
        return all_devices
    
    def broadcast_command(self, user_id: str, action: str, parameters: Optional[Dict] = None) -> List[str]:
        """向用户的所有设备广播命令"""
        user_devices = self.get_user_devices(user_id)
        command_ids = []
        
        for device in user_devices:
            try:
                command_id = device.send_command(action, parameters)
                command_ids.append(command_id)
            except Exception as e:
                logger.error(f"向设备 {device.device_sn} 广播命令失败: {e}")
        
        return command_ids
    
    def get_device_statistics(self) -> Dict[str, Any]:
        """获取设备统计信息"""
        total_devices = 0
        online_devices = 0
        user_count = 0
        
        for user_id, user_devices in self.devices.items():
            user_count += 1
            total_devices += len(user_devices)
            
            for device in user_devices.values():
                if device.current_state.get('online', False):
                    online_devices += 1
        
        return {
            'total_users': user_count,
            'total_devices': total_devices,
            'online_devices': online_devices,
            'offline_devices': total_devices - online_devices,
            'online_rate': online_devices / total_devices if total_devices > 0 else 0
        }
    
    def sync_all_devices(self):
        """同步所有设备状态到数据库"""
        for device in self.get_all_devices():
            device._sync_to_database()
    
    def cleanup_user_devices(self, user_id: str):
        """清理用户的所有设备"""
        user_id_str = str(user_id)
        
        if user_id_str in self.devices:
            for device in list(self.devices[user_id_str].values()):
                device.cleanup()
            
            del self.devices[user_id_str]
            logger.info(f"已清理用户 {user_id} 的所有设备")
    
    def cleanup_all(self):
        """清理所有设备"""
        for user_devices in list(self.devices.values()):
            for device in list(user_devices.values()):
                device.cleanup()
        
        self.devices = {}
        logger.info("所有设备已清理")