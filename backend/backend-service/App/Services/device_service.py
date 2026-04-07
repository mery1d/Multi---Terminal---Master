"""
设备服务模块
提供设备相关的业务逻辑，支持ESP8266硬件协议
"""

import json
from datetime import datetime
from flask import current_app
from App.models import Device, DeviceData, DeviceConfig
from App.exts import db
from App.models import Device, DeviceData, DeviceConfig
from App.exts import db
from datetime import datetime
import json


class DeviceService:
    """设备服务类 - 支持ESP8266硬件协议"""
    
    @staticmethod
    def get_user_devices(user_id):
        """获取用户的所有设备"""
        return Device.query.filter_by(user_id=user_id).all()
    
    @staticmethod
    def get_device_by_id(device_id, user_id):
        """根据ID获取用户设备"""
        return Device.query.filter_by(
            id=device_id,
            user_id=user_id
        ).first()
    
    @staticmethod
    def get_device_by_sn(device_sn):
        """根据SN获取设备"""
        return Device.query.filter_by(device_sn=device_sn).first()
    
    @staticmethod
    def create_device(user_id, device_sn, name=None, device_type="light"):
        """创建设备"""
        device = Device(
            device_sn=device_sn,
            user_id=user_id,
            device_name=name or f"设备_{device_sn[-4:]}",
            online_status=1,
            create_time=datetime.now()
        )
        
        db.session.add(device)
        db.session.commit()
        return device
    
    @staticmethod
    def handle_device_binding(bind_code, device_sn, mac_address):
        """处理设备绑定"""
        try:
            # 检查设备是否已存在
            existing_device = DeviceService.get_device_by_sn(device_sn)
            if existing_device:
                return False
            
            from App.Services.device_binding_service import DeviceBindingService
            # 通过绑定码获取用户ID
            user_id = DeviceBindingService.get_user_by_bind_code(bind_code)
            if not user_id:
                return False
            
            # 创建新设备
            device = Device(
                device_sn=device_sn,
                user_id=user_id,
                device_name=f"ESP8266_{device_sn[-6:]}",
                device_mac=mac_address,
                online_status=1,
                create_time=datetime.now()
            )
            
            db.session.add(device)
            db.session.commit()
            return True
            
        except Exception as e:
            db.session.rollback()
            return False
    
    @staticmethod
    def save_sensor_data(device_id, temperature, humidity, timestamp):
        """保存传感器数据"""
        try:
            # 更新设备最后传感器数据
            device = Device.query.get(device_id)
            if device:
                device.last_temperature = temperature
                device.last_humidity = humidity
                device.last_sensor_update = datetime.fromtimestamp(timestamp)
            
            # 保存历史数据
            sensor_data = DeviceData(
                device_id=device_id,
                data_type='sensor',
                data_value=json.dumps({
                    'temperature': temperature,
                    'humidity': humidity
                }),
                created_at=datetime.fromtimestamp(timestamp)
            )
            
            db.session.add(sensor_data)
            db.session.commit()
            return True
            
        except Exception as e:
            db.session.rollback()
            return False
    
    @staticmethod
    def update_device_status(device_sn, online_status, signal_strength=None):
        """更新设备状态"""
        try:
            device = Device.query.filter_by(device_sn=device_sn).first()
            if not device:
                return False
            
            device.status = online_status
            device.last_online = datetime.utcnow()
            if signal_strength is not None:
                device.signal_strength = signal_strength
            
            db.session.commit()
            return True
            
        except Exception as e:
            db.session.rollback()
            return False
    
    @staticmethod
    def update_device_settings(device_sn, settings):
        """更新设备设置"""
        try:
            device = Device.query.filter_by(device_sn=device_sn).first()
            if not device:
                return False
            
            current_settings = json.loads(device.settings or '{}')
            current_settings.update(settings)
            device.settings = json.dumps(current_settings)
            device.updated_at = datetime.utcnow()
            
            db.session.commit()
            return True
            
        except Exception as e:
            db.session.rollback()
            return False
    
    @staticmethod
    def update_device(device_id, user_id, **kwargs):
        """更新设备信息"""
        device = DeviceService.get_device_by_id(device_id, user_id)
        if not device:
            return None
        
        for key, value in kwargs.items():
            if hasattr(device, key):
                setattr(device, key, value)
        
        device.updated_at = datetime.utcnow()
        db.session.commit()
        return device
    
    @staticmethod
    def delete_device(device_id, user_id):
        """删除设备"""
        device = DeviceService.get_device_by_id(device_id, user_id)
        if not device:
            return False
        
        db.session.delete(device)
        db.session.commit()
        return True
    
    @staticmethod
    def get_device_stats(user_id):
        """获取设备统计信息"""
        devices = DeviceService.get_user_devices(user_id)
        total = len(devices)
        online = sum(1 for d in devices if d.status == 1)
        
        return {
            'total': total,
            'online': online,
            'offline': total - online
        }
    
    @staticmethod
    def get_device_latest_data(device_sn):
        """获取设备最新数据"""
        try:
            from App.models import Device, DeviceConfig, DeviceData
            from App.Mqtt.mqtt_ext import mqtt_service
            
            # 获取设备信息
            device = Device.query.filter_by(device_sn=device_sn).first()
            if not device:
                return None
            
            # 获取设备配置
            config = DeviceConfig.query.filter_by(device_sn=device_sn).first()
            
            # 如果设备在线，直接请求最新数据
            if device.status == 1:
                try:
                    mqtt_service.request_sensor_data(device_sn)
                    mqtt_service.request_light_status(device_sn)
                except Exception as e:
                    current_app.logger.warning(f"请求设备最新数据失败: {e}")
            
            # 返回最新数据
            result = {
                'device_sn': device_sn,
                'device_name': device.device_name,
                'status': device.status,
                'last_seen_at': device.last_seen_at.isoformat() if device.last_seen_at else None,
                'signal_strength': getattr(device, 'signal_strength', None),
                'light': {
                    'switch': config.light_switch if config else 0,
                    'brightness': config.light_brightness if config else 50,
                    'mode': config.light_mode if config else '阅读'
                } if config else None,
                'screen': {
                    'brightness': config.screen_brightness if config else 70,
                    'sleep_time': config.screen_sleep_time if config else 300
                } if config else None,
                'sensor': {
                    'temperature': float(config.latest_temp) if config and config.latest_temp else 0.0,
                    'humidity': float(config.latest_humidity) if config and config.latest_humidity else 0.0,
                    'update_time': config.sensor_update_time.isoformat() if config and config.sensor_update_time else None
                } if config else None
            }
            
            return result
            
        except Exception as e:
            current_app.logger.error(f"获取设备最新数据失败: {e}")
            return None
    
    @staticmethod
    def get_device_history_data(device_sn, data_type=None, limit=100):
        """获取设备历史数据"""
        try:
            from App.models import DeviceData
            
            query = DeviceData.query.filter_by(device_sn=device_sn)
            if data_type:
                query = query.filter_by(data_type=data_type)
            
            records = query.order_by(DeviceData.created_at.desc()).limit(limit).all()
            
            result = []
            for record in records:
                result.append({
                    'id': record.id,
                    'data_type': record.data_type,
                    'data_value': json.loads(record.data_value) if record.data_value else {},
                    'timestamp': record.created_at.isoformat()
                })
            
            return result
            
        except Exception as e:
            current_app.logger.error(f"获取设备历史数据失败: {e}")
            return []

# 创建全局实例
device_service = DeviceService()