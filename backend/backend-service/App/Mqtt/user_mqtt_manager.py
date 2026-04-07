"""
用户MQTT管理器
基于用户登录状态和绑定设备管理MQTT订阅
"""

from App.Services.device_service import device_service
import logging
import threading

# 创建模块专用日志器
logger = logging.getLogger(__name__)

class UserMqttManager:
    """用户MQTT管理器"""
    
    def __init__(self):
        self.user_subscriptions = {}  # 用户ID -> 订阅主题列表
        self.mqtt_service = None
        self.lock = threading.Lock()
    
    def set_mqtt_client(self, mqtt_service):
        """设置MQTT服务"""
        self.mqtt_service = mqtt_service
    
    def get_user_device_topics(self, user_id):
        """获取用户设备的MQTT主题"""
        try:
            devices = device_service.get_user_devices(user_id)
            if not devices:
                logger.info(f"用户 {user_id} 没有绑定任何设备")
                return []
            
            topics = []
            for device in devices:
                device_sn = device.device_sn
                # 为每个设备生成对应主题
                topics.extend([
                    f"device/{device_sn}/light/state",  # 灯状态上报
                    f"device/{device_sn}/screen/state",  # 屏幕状态上报
                    f"device/{device_sn}/sensor/data",  # 传感器数据上报
                    f"device/{device_sn}/device/heartbeat",  # 设备心跳上报
                    f"device/{device_sn}/all/data/report"  # 全量数据上报
                ])
                # 后端发布主题（硬件订阅，用于发送控制指令/请求）
                # 格式：device/{sn}/[硬件订阅的基础主题]

                # device/{sn}/light/control      # 控制灯（开关、模式、亮度）→ 对应硬件 BASE_TOPIC_LIGHT_CONTROL
                # device/{sn}/light/update       # 请求灯灯状态上报 → 对应硬件 BASE_TOPIC_LIGHT_UPDATE
                # device/{sn}/sensor/update      # 请求传感器数据上报 → 对应硬件 BASE_TOPIC_SENSOR_UPDATE
                # device/{sn}/screen/control     # 控制屏幕（开关、亮度）→ 对应硬件 BASE_TOPIC_SCREEN_CONTROL
                # device/{sn}/screen/update      # 请求屏幕状态上报 → 对应硬件 BASE_TOPIC_SCREEN_UPDATE
                # device/{sn}/all/data/update    # 请求全量数据上报 → 对应硬件 BASE_TOPIC_ALL_DATA_UPDATE
                # device/{sn}/device/unbind      # 远程解绑设备 → 对应硬件 BASE_TOPIC_DEVICE_UNBIND

            logger.info(f"用户 {user_id} 设备主题: {topics}")
            return topics
            
        except Exception as e:
            logger.error(f"获取用户设备主题失败: {e}")
            return []
    
    def subscribe_for_user(self, user_id):
        """为用户订阅设备主题（一对一专属回调）"""
        if not self.mqtt_service:
            logger.error("MQTT服务未初始化")
            return False
        
        with self.lock:
            try:
                topics = self.get_user_device_topics(user_id)
                if not topics:
                    logger.warning(f"用户 {user_id} 无设备可订阅")
                    return False
                
                # 使用专属回调订阅主题
                success = self.mqtt_service.subscribe_with_callback(topics, user_id)
                
                if success:
                    self.user_subscriptions[user_id] = topics
                    logger.info(f"用户 {user_id} 成功订阅 {len(topics)} 个主题（一对一专属回调）")
                    return True
                else:
                    logger.error(f"用户 {user_id} 订阅失败")
                    return False
                    
            except Exception as e:
                logger.error(f"用户订阅异常: {e}")
                return False
    
    def unsubscribe_for_user(self, user_id):
        """为用户取消订阅"""
        if not self.mqtt_service:
            return False
        
        with self.lock:
            try:
                if user_id not in self.user_subscriptions:
                    logger.warning(f"用户 {user_id} 无订阅记录")
                    return True
                
                topics = self.user_subscriptions[user_id]
                success = self.mqtt_service.unsubscribe_topics(topics)
                
                if success:
                    del self.user_subscriptions[user_id]
                    logger.info(f"用户 {user_id} 成功取消订阅 {len(topics)} 个主题")
                    return True
                else:
                    logger.error(f"用户 {user_id} 取消订阅失败")
                    return False
                    
            except Exception as e:
                logger.error(f"用户取消订阅异常: {e}")
                return False
    
    def refresh_user_subscriptions(self, user_id):
        """刷新用户订阅（设备变更时调用）"""
        self.unsubscribe_for_user(user_id)
        return self.subscribe_for_user(user_id)
    
    def get_subscribed_users(self):
        """获取当前已订阅的用户列表"""
        return list(self.user_subscriptions.keys())
    
    def get_user_topics(self, user_id):
        """获取用户当前订阅的主题"""
        return self.user_subscriptions.get(user_id, [])

# 创建全局实例
user_mqtt_manager = UserMqttManager()