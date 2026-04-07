"""
设备生命周期管理
处理用户登录/登出时的设备加载和清理
"""
import json
import logging
from datetime import datetime
from typing import Optional

from App.models import Device, User
from App.exts import db
from App.Mqtt.mqtt_ext import mqtt_service
from .device_manager import DeviceManager
from .smart_device import SmartDevice

logger = logging.getLogger(__name__)


class DeviceLifecycleManager:
    """设备生命周期管理器"""
    
    def __init__(self):
        self.device_manager = DeviceManager()
    
    def on_user_login(self, user_id: int) -> bool:
        """
        用户登录 - 加载设备
        
        Args:
            user_id: 用户ID
            
        Returns:
            是否成功
        """
        try:
            # 从数据库加载设备
            devices = Device.query.filter_by(
                user_id=user_id
            ).all()
            
            loaded_devices = []
            for device_db in devices:
                # 加载设备初始状态
                device_data = {
                    'online': device_db.status == 1,
                    'last_seen': device_db.last_seen_at.isoformat() if device_db.last_seen_at else None,
                    'device_name': device_db.device_name,
                    'device_type': getattr(device_db, 'device_type', 'light') or 'light'
                }
                
                # 创建设备对象
                device_obj = self.device_manager.add_device(
                    str(user_id), 
                    device_db.device_sn, 
                    device_data
                )
                
                # 要求设备上报全量数据
                device_obj.send_command('sync_request', {'type': 'full_sync'})
                loaded_devices.append(device_obj)
            
            # 如果用户有设备，启动用户设备状态监控
            if loaded_devices:
                try:
                    from App.Services.device_status_monitor import device_status_monitor
                    device_status_monitor.start_monitoring_for_user(str(user_id))
                    logger.info(f"用户 {user_id} 登录，已加载 {len(loaded_devices)} 个设备，已启动设备状态监控")
                except Exception as e:
                    logger.warning(f"启动用户 {user_id} 设备状态监控失败: {e}")
            else:
                logger.info(f"用户 {user_id} 登录，未找到设备")
            return True
            
        except Exception as e:
            logger.error(f"用户登录设备加载失败: {e}")
            return False
    
    def on_user_logout(self, user_id: int) -> bool:
        """
        用户登出 - 保存并清理设备
        
        Args:
            user_id: 用户ID
            
        Returns:
            是否成功
        """
        try:
            # 同步所有设备状态到数据库
            user_devices = self.device_manager.get_user_devices(str(user_id))
            
            for device in user_devices:
                try:
                    # 获取设备数据库记录
                    device_db = Device.query.filter_by(
                        device_sn=device.device_sn,
                        user_id=user_id
                    ).first()
                    
                    if device_db:
                        # 更新设备状态
                        device_db.last_seen_at = datetime.now()
                        device_db.status = 1 if device.current_state.get('online', False) else 0
                        
                        db.session.commit()
                        
                except Exception as e:
                    logger.error(f"同步设备 {device.device_sn} 状态失败: {e}")
                    db.session.rollback()
            
            # 清理设备对象
            self.device_manager.cleanup_user_devices(str(user_id))
            
            # 停止用户设备状态监控
            try:
                from App.Services.device_status_monitor import device_status_monitor
                device_status_monitor.stop_monitoring_for_user(str(user_id))
                logger.info(f"用户 {user_id} 登出，设备已清理，已停止设备状态监控")
            except Exception as e:
                logger.warning(f"停止用户 {user_id} 设备状态监控失败: {e}")
            
            return True
            
        except Exception as e:
            logger.error(f"用户登出设备清理失败: {e}")
            return False
    
    def on_device_bound(self, user_id: int, device_sn: str) -> bool:
        """
        设备绑定 - 自动创建设备对象
        
        Args:
            user_id: 用户ID
            device_sn: 设备序列号
            
        Returns:
            是否成功
        """
        try:
            # 从数据库加载设备信息
            device_db = Device.query.filter_by(
                device_sn=device_sn,
                user_id=user_id
            ).first()
            
            if device_db:
                # 创建设备对象
                device_data = {
                    'device_name': device_db.device_name,
                    'device_type': getattr(device_db, 'device_type', 'light') or 'light',
                    'online': True,  # 新绑定设备默认为在线
                    'last_seen': datetime.now().isoformat()
                }
                
                device_obj = self.device_manager.add_device(
                    str(user_id), 
                    device_sn, 
                    device_data
                )
                
                # 要求设备上报全量数据
                device_obj.send_command('sync_request', {'type': 'full_sync'})
                
                # 刷新用户MQTT订阅，确保新绑定的设备主题被订阅
                try:
                    from App.Mqtt.user_mqtt_manager import user_mqtt_manager
                    user_mqtt_manager.refresh_user_subscriptions(user_id)
                    logger.info(f"设备 {device_sn} 绑定成功，已刷新用户 {user_id} 的MQTT订阅")
                except Exception as e:
                    logger.warning(f"刷新用户MQTT订阅失败: {e}")
                
                logger.info(f"设备 {device_sn} 绑定成功，已创建设备对象")
                return True
                
        except Exception as e:
            logger.error(f"设备绑定创建设备对象失败: {e}")
            
        return False
    
    def on_device_unbound(self, user_id: int, device_sn: str) -> bool:
        """
        设备解绑 - 清理设备对象
        
        Args:
            user_id: 用户ID
            device_sn: 设备序列号
            
        Returns:
            是否成功
        """
        try:
            # 同步设备最终状态到数据库
            device_obj = self.device_manager.get_device(str(user_id), device_sn)
            
            if device_obj:
                device_obj._sync_to_database()
                
                # 清理设备对象
                self.device_manager.remove_device(str(user_id), device_sn)
                
                logger.info(f"设备 {device_sn} 解绑成功，已清理设备对象")
                return True
                
        except Exception as e:
            logger.error(f"设备解绑清理设备对象失败: {e}")
            
        return False
    
    def get_device_by_id(self, user_id: int, device_id: int) -> Optional[SmartDevice]:
        """
        通过设备ID获取设备对象
        
        Args:
            user_id: 用户ID
            device_id: 设备数据库ID
            
        Returns:
            设备对象或None
        """
        try:
            device_db = Device.query.filter_by(
                id=device_id,
                user_id=user_id
            ).first()
            
            if device_db:
                return self.device_manager.get_device(str(user_id), device_db.device_sn)
                
        except Exception as e:
            logger.error(f"通过ID获取设备失败: {e}")
            
        return None
    
    def get_device_by_sn(self, user_id: int, device_sn: str) -> Optional[SmartDevice]:
        """
        通过设备SN获取设备对象
        
        Args:
            user_id: 用户ID
            device_sn: 设备序列号
            
        Returns:
            设备对象或None
        """
        return self.device_manager.get_device(str(user_id), device_sn)
    
    def get_user_device_count(self, user_id: int) -> int:
        """
        获取用户的设备数量
        
        Args:
            user_id: 用户ID
            
        Returns:
            设备数量
        """
        return len(self.device_manager.get_user_devices(str(user_id)))
    
    def is_device_online(self, user_id: int, device_sn: str) -> bool:
        """
        检查设备是否在线
        
        Args:
            user_id: 用户ID
            device_sn: 设备序列号
            
        Returns:
            是否在线
        """
        device = self.get_device_by_sn(user_id, device_sn)
        return device.current_state.get('online', False) if device else False