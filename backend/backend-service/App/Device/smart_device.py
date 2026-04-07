"""
智能设备类
封装单个硬件设备的所有功能和状态管理
"""
import json
import time
import threading
import logging
from datetime import datetime
from typing import Dict, Any, Optional, Callable

from App.models import Device
from App.exts import db
from App.Mqtt.mqtt_ext import mqtt_service

# 创建模块专用日志器
logger = logging.getLogger(__name__)


class SmartDevice:
    """智能设备封装类"""
    
    def __init__(self, device_sn: str, user_id: int, device_data: Optional[Dict] = None):
        """
        初始化设备对象
        
        Args:
            device_sn: 设备序列号
            user_id: 所属用户ID
            device_data: 设备初始数据
        """
        self.device_sn = device_sn
        self.user_id = user_id
        self.device_id = None
        
        # 设备状态
        self.current_state = {
            'online': False,
            'last_seen': None,
            'light_status': 'off',
            'brightness': 100,
            'color': '#FFFFFF',
            'temperature': 3000,
            'mode': 'normal',
            'sensors': {
                'temperature': 25.0,
                'humidity': 50.0,
                'light_level': 100
            }
        }
        
        # 从数据库加载设备信息
        self._load_device_info()
        
        # 如果提供了初始数据，更新状态
        if device_data:
            self.current_state.update(device_data)
            
        # 命令队列和回调
        self.pending_commands = {}
        self.command_callbacks = {}
        self.state_listeners = []
        
        # 订阅主题
        self._setup_subscriptions()
        
        # 启动状态监控
        self._start_status_monitor()
        
    def _load_device_info(self):
        """从数据库加载设备信息"""
        try:
            from flask import current_app
            with current_app.app_context():
                device = Device.query.filter_by(
                    device_sn=self.device_sn,
                    user_id=self.user_id
                ).first()
                
                if device:
                    self.device_id = device.id
                    if device.last_seen_at:
                        self.current_state['last_seen'] = device.last_seen_at.isoformat()
                        self.current_state['online'] = True
                else:
                    logger.warning(f"设备 {self.device_sn} 不存在或用户 {self.user_id} 无权限")
        except Exception as e:
            logger.error(f"加载设备信息失败: {e}")
    
    def _setup_subscriptions(self):
        """设置MQTT订阅"""
        # 设备状态上报主题
        state_topic = f"device/{self.device_sn}/state"
        mqtt_service.subscribe(state_topic, self._on_state_message)
        
        # 设备响应主题
        response_topic = f"device/{self.device_sn}/response"
        mqtt_service.subscribe(response_topic, self._on_response_message)
        
        # 设备传感器数据主题
        sensor_topic = f"device/{self.device_sn}/sensors"
        mqtt_service.subscribe(sensor_topic, self._on_sensor_message)
        
        logger.info(f"设备 {self.device_sn} 已订阅主题: {state_topic}, {response_topic}, {sensor_topic}")
    
    def _on_state_message(self, client, userdata, message):
        """处理设备状态消息"""
        try:
            payload = json.loads(message.payload.decode())
            self.current_state.update(payload)
            self.current_state['last_seen'] = datetime.now().isoformat()
            self.current_state['online'] = True
            
            # 通知状态监听器
            for listener in self.state_listeners:
                try:
                    listener(self.current_state)
                except Exception as e:
                    logger.error(f"状态监听器错误: {e}")
            
            # 更新数据库
            self._sync_to_database()
            
        except Exception as e:
            logger.error(f"处理状态消息失败: {e}")
    
    def _on_response_message(self, client, userdata, message):
        """处理设备响应消息"""
        try:
            payload = json.loads(message.payload.decode())
            command_id = payload.get('command_id')
            
            if command_id and command_id in self.pending_commands:
                # 移除待处理命令
                del self.pending_commands[command_id]
                
                # 执行回调
                if command_id in self.command_callbacks:
                    callback = self.command_callbacks[command_id]
                    try:
                        callback(payload)
                    except Exception as e:
                        logger.error(f"命令回调执行失败: {e}")
                    finally:
                        del self.command_callbacks[command_id]
                        
        except Exception as e:
            logger.error(f"处理响应消息失败: {e}")
    
    def _on_sensor_message(self, client, userdata, message):
        """处理传感器数据消息"""
        try:
            payload = json.loads(message.payload.decode())
            self.current_state['sensors'].update(payload)
            
            # 更新数据库中的传感器数据
            self._sync_to_database()
            
        except Exception as e:
            logger.error(f"处理传感器消息失败: {e}")
    
    def _start_status_monitor(self):
        """启动状态监控线程"""
        def monitor():
            while True:
                time.sleep(30)  # 每30秒检查一次
                
                # 检查设备在线状态
                if self.current_state['last_seen']:
                    last_seen = datetime.fromisoformat(self.current_state['last_seen'])
                    if (datetime.now() - last_seen).seconds > 120:  # 2分钟超时
                        self.current_state['online'] = False
                        self._sync_to_database()
        
        monitor_thread = threading.Thread(target=monitor, daemon=True)
        monitor_thread.start()
    
    def send_command(self, action: str, parameters: Dict[str, Any] = None, 
                    callback: Optional[Callable] = None, timeout: int = 5) -> str:
        """
        发送控制命令
        
        Args:
            action: 控制动作
            parameters: 参数
            callback: 回调函数
            timeout: 超时时间
            
        Returns:
            命令ID
        """
        command_id = f"{int(time.time() * 1000)}"
        
        command = {
            'command_id': command_id,
            'action': action,
            'parameters': parameters or {},
            'timestamp': int(time.time())
        }
        
        # 添加到待处理命令
        self.pending_commands[command_id] = command
        
        if callback:
            self.command_callbacks[command_id] = callback
        
        # 发送MQTT消息
        topic = f"device/{self.device_sn}/control"
        success = mqtt_service.publish(topic, command)
        
        if not success:
            # 发送失败，清理命令
            if command_id in self.pending_commands:
                del self.pending_commands[command_id]
            if command_id in self.command_callbacks:
                del self.command_callbacks[command_id]
            raise Exception("MQTT发送失败")
        
        # 设置超时处理
        if timeout > 0:
            threading.Timer(timeout, self._handle_command_timeout, args=[command_id]).start()
        
        return command_id
    
    def _handle_command_timeout(self, command_id: str):
        """处理命令超时"""
        if command_id in self.pending_commands:
            del self.pending_commands[command_id]
            
            if command_id in self.command_callbacks:
                callback = self.command_callbacks[command_id]
                try:
                    callback({
                        'status': 'timeout',
                        'message': '命令超时',
                        'command_id': command_id
                    })
                except Exception as e:
                    logger.error(f"超时回调执行失败: {e}")
                finally:
                    del self.command_callbacks[command_id]
    
    def get_state(self) -> Dict[str, Any]:
        """获取当前设备状态"""
        return self.current_state.copy()
    
    def add_state_listener(self, listener: Callable):
        """添加状态监听器"""
        self.state_listeners.append(listener)
    
    def remove_state_listener(self, listener: Callable):
        """移除状态监听器"""
        if listener in self.state_listeners:
            self.state_listeners.remove(listener)
    
    def _sync_to_database(self):
        """同步设备状态到数据库"""
        try:
            from flask import current_app
            with current_app.app_context():
                device_db = Device.query.filter_by(
                    device_sn=self.device_sn,
                    user_id=self.user_id
                ).first()
                
                if device_db:
                    device_db.status = 1 if self.current_state.get('online', False) else 0
                    device_db.last_seen_at = datetime.now()
                    device_db.last_online = datetime.now()
                    device_db.offline_reason = None  # 设备在线时清除离线原因
                    device_db.device_name = self.device_name
                    db.session.commit()
                    
        except Exception as e:
            # app_logger.error(f"同步设备 {self.device_sn} 状态失败: {e}")
            try:
                from flask import current_app
                with current_app.app_context():
                    db.session.rollback()
            except Exception as rollback_error:
                pass
                # app_logger.error(f"回滚会话失败: {rollback_error}")
    
    def cleanup(self):
        """清理资源"""
        # 取消MQTT订阅
        topics = [
            f"device/{self.device_sn}/state",
            f"device/{self.device_sn}/response",
            f"device/{self.device_sn}/sensors"
        ]
        
        mqtt_service.unsubscribe_topics(topics)
        
        # 同步最终状态到数据库（使用已有的_sync_to_database方法）
        self._sync_to_database()
        
        logger.info(f"设备 {self.device_sn} 已清理资源")
    
    def __str__(self):
        return f"SmartDevice(device_sn={self.device_sn}, user_id={self.user_id})"
    
    def __repr__(self):
        return self.__str__()