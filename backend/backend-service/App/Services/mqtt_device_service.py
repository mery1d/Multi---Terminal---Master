"""
MQTT设备服务
处理设备绑定/解绑时的MQTT订阅管理
"""

import logging
from App.Services.device_service import device_service
from App.Mqtt.user_mqtt_manager import user_mqtt_manager

# 创建模块专用日志器
logger = logging.getLogger(__name__)

class MqttDeviceService:
    """MQTT设备服务"""
    
    @staticmethod
    def on_device_bound(user_id, device_sn):
        """设备绑定时的处理"""
        try:
            logger.info(f"用户 {user_id} 绑定设备 {device_sn}，刷新MQTT订阅")
            return user_mqtt_manager.refresh_user_subscriptions(user_id)
        except Exception as e:
            logger.error(f"设备绑定MQTT刷新失败: {e}")
            return False
    
    @staticmethod
    def on_device_unbound(user_id, device_sn):
        """设备解绑时的处理"""
        try:
            logger.info(f"用户 {user_id} 解绑设备 {device_sn}，刷新MQTT订阅")
            return user_mqtt_manager.refresh_user_subscriptions(user_id)
        except Exception as e:
            logger.error(f"设备解绑MQTT刷新失败: {e}")
            return False
    
    @staticmethod
    def get_user_mqtt_status(user_id):
        """获取用户MQTT订阅状态"""
        try:
            topics = user_mqtt_manager.get_user_topics(user_id)
            device_count = len(device_service.get_user_devices(user_id))
            
            return {
                'user_id': user_id,
                'subscribed_topics': topics,
                'subscribed_count': len(topics),
                'device_count': device_count,
                'mqtt_connected': user_mqtt_manager.mqtt_client is not None
            }
        except Exception as e:
            logger.error(f"获取用户MQTT状态失败: {e}")
            return None

# 创建全局实例
mqtt_device_service = MqttDeviceService()