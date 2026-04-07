"""
设备最后在线时间管理器 - 内存优化版本
实现MQTT心跳和离线检测之间的内存时间共享
"""
import threading
from datetime import datetime
from typing import Dict, Optional

class DeviceLastSeenManager:
    """管理设备最后在线时间的内存存储"""
    
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls):
        if cls._instance is None:
            with cls._lock:
                if cls._instance is None:
                    cls._instance = super().__new__(cls)
        return cls._instance
    
    def __init__(self):
        if not hasattr(self, '_initialized'):
            self._device_last_seen: Dict[str, datetime] = {}
            self._device_status: Dict[str, bool] = {}
            self._lock = threading.RLock()
            self._initialized = True
    
    def update_device_time(self, device_sn: str, timestamp: datetime) -> None:
        """更新设备最后在线时间（内存中）"""
        with self._lock:
            self._device_last_seen[device_sn] = timestamp
            self._device_status[device_sn] = True
    
    def get_device_time(self, device_sn: str) -> Optional[datetime]:
        """获取设备最后在线时间"""
        with self._lock:
            return self._device_last_seen.get(device_sn)
    
    def get_device_status(self, device_sn: str) -> Optional[bool]:
        """获取设备当前状态"""
        with self._lock:
            return self._device_status.get(device_sn)
    
    def set_device_offline(self, device_sn: str) -> None:
        """设置设备为离线状态"""
        with self._lock:
            self._device_status[device_sn] = False
    
    def set_device_online(self, device_sn: str, timestamp: datetime = None) -> None:
        """设置设备为在线状态"""
        with self._lock:
            self._device_status[device_sn] = True
            if timestamp:
                self._device_last_seen[device_sn] = timestamp
            else:
                self._device_last_seen[device_sn] = datetime.now()
    
    def get_all_devices(self) -> Dict[str, datetime]:
        """获取所有设备的时间信息"""
        with self._lock:
            return self._device_last_seen.copy()
    
    def remove_device(self, device_sn: str) -> None:
        """移除设备信息"""
        with self._lock:
            self._device_last_seen.pop(device_sn, None)
            self._device_status.pop(device_sn, None)
    
    def is_device_exists(self, device_sn: str) -> bool:
        """检查设备是否存在"""
        with self._lock:
            return device_sn in self._device_last_seen

# 全局单例实例
device_last_seen_manager = DeviceLastSeenManager()