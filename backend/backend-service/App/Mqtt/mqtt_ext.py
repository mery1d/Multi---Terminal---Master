"""
MQTT扩展模块
提供类似db模块的MQTT服务初始化方式
"""
from App.Services.mqtt_service import MqttService
from .user_mqtt_manager import UserMqttManager

# 创建全局实例
mqtt_service = MqttService()
user_mqtt_manager = UserMqttManager()

def init_mqtt(app):
    """
    初始化MQTT服务
    类似init_exts的方式，在应用启动时统一初始化
    """
    # 初始化MQTT服务
    mqtt_service.init_app(app)
    
    # 设置用户MQTT管理器的MQTT客户端
    user_mqtt_manager.set_mqtt_client(mqtt_service.client)
    
    # 将MQTT服务注册到app扩展中
    app.mqtt_service = mqtt_service
    app.user_mqtt_manager = user_mqtt_manager