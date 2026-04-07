"""
通知服务模块
提供消息通知相关功能
"""
import asyncio
from datetime import datetime

class NotificationService:
    """通知服务类"""
    
    @staticmethod
    def send_device_notification(user_id, device_id, message, notification_type="info"):
        """
        发送设备通知
        
        Args:
            user_id: 用户ID
            device_id: 设备ID
            message: 通知消息
            notification_type: 通知类型(info, warning, error)
        """
        # 在实际应用中，这里可以集成邮件、短信、推送等服务
        print(f"通知发送: 用户{user_id} 设备{device_id} - {message}")
        
        # WebSocket实时推送通知（直接推送，无延迟）
        try:
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget
            import asyncio
            
            notification_data = {
                "type": "device_notification",
                "device_id": device_id,
                "message": message,
                "notification_type": notification_type,
                "timestamp": datetime.now().isoformat()
            }
            
            # 使用优化的异步执行器避免阻塞
            try:
                from App.models import Device
                
                device = Device.query.filter_by(user_id=user_id).first()
                if device:
                    # 非阻塞异步推送
                    run_async_fire_and_forget(
                        push_to_user,  # 函数引用
                        device.device_sn,  # 参数1
                        "device_notification",  # 参数2
                        notification_data,  # 参数3
                        description=f"notification_device_{device.device_sn}",
                        timeout=0.3
                    )
                    print(f"WebSocket通知已发送 - 用户: {user_id}, 设备: {device.device_sn}")
                else:
                    print(f"未找到设备 - 用户: {user_id}")
                    
            except Exception as e:
                print(f"WebSocket通知推送失败: {e}")
                
        except Exception as e:
            print(f"WebSocket通知推送失败: {e}")
        
        return True
    
    @staticmethod
    def send_system_notification(user_id, message, notification_type="info"):
        """
        发送系统通知
        
        Args:
            user_id: 用户ID
            message: 通知消息
            notification_type: 通知类型
        """
        print(f"系统通知: 用户{user_id} - {message}")
        
        # WebSocket实时推送系统通知（直接推送，无延迟）
        try:
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget
            import asyncio
            
            notification_data = {
                "type": "system_notification",
                "message": message,
                "notification_type": notification_type,
                "timestamp": datetime.now().isoformat()
            }
            
            # 使用优化的异步执行器避免阻塞
            try:
                from App.models import Device
                
                device = Device.query.filter_by(user_id=user_id).first()
                if device:
                    # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
                    push_to_user(device.device_sn, "system_notification", notification_data, use_batch=False)
                    print(f"WebSocket系统通知已发送 - 用户: {user_id}, 设备: {device.device_sn}")
                else:
                    print(f"未找到设备 - 用户: {user_id}")
                    
            except Exception as e:
                print(f"WebSocket系统通知推送失败: {e}")
                
        except Exception as e:
            print(f"WebSocket系统通知推送失败: {e}")
        
        return True

# 创建全局实例
notification_service = NotificationService()