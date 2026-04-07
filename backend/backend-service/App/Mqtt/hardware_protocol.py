"""
ESP8266硬件通信协议处理器
基于提供的V1.0标准格式实现
"""

import json
import logging
from datetime import datetime
from typing import Dict, Any, Optional
from dataclasses import dataclass

logger = logging.getLogger(__name__)

@dataclass
class LightState:
    """灯光状态数据结构"""
    is_on: bool = False
    is_on1: bool = False
    is_on2: bool = False
    brightness_percent: int = 75
    mode: int = 2
    timestamp: int = 0

@dataclass
class ScreenState:
    """屏幕状态数据结构"""
    brightness: int = 80
    is_active: bool = True
    dim_time_s: int = 60
    off_time_s: int = 120
    timestamp: int = 0

@dataclass
class SensorData:
    """传感器数据结构"""
    temperature: float = 0.0
    humidity: float = 0.0
    light_level: float = 0.0  # 光照强度，单位lux
    timestamp: int = 0

@dataclass
class HeartbeatData:
    """心跳数据结构"""
    device_sn: str = ""
    timestamp: int = 0
    mqtt_connected: bool = True
    signal_strength: int = 0

@dataclass
class AllDataReport:
    """全量数据上报结构"""
    sn: str = ""
    timestamp: int = 0
    light: Dict[str, Any] = None
    sensor: Dict[str, Any] = None
    screen: Dict[str, Any] = None

class HardwareProtocol:
    """ESP8266硬件通信协议处理器"""
    
    # 主题模板
    TOPIC_TEMPLATES = {
        'light_state': 'device/{device_sn}/light/state',
        'screen_state': 'device/{device_sn}/screen/state',
        'sensor_data': 'device/{device_sn}/sensor/data',
        'heartbeat': 'device/{device_sn}/device/heartbeat',
        'all_data': 'device/{device_sn}/all/data/report',
        'bind_up': 'device/bind/{bind_code}/up',
        
        'light_control': 'device/{device_sn}/light/control',
        'light_update': 'device/{device_sn}/light/update',
        'sensor_update': 'device/{device_sn}/sensor/update',
        'screen_control': 'device/{device_sn}/screen/control',
        'screen_update': 'device/{device_sn}/screen/update',
        'all_data_update': 'device/{device_sn}/all/data/update',
        'device_unbind': 'device/{device_sn}/device/unbind',
        'bind_down': 'device/bind/{bind_code}/down'
    }
    
    @staticmethod
    def get_topic(template_key: str, **kwargs) -> str:
        """获取格式化的主题名称"""
        template = HardwareProtocol.TOPIC_TEMPLATES[template_key]
        return template.format(**kwargs)
    
    @staticmethod
    def parse_light_state(payload: str) -> Optional[LightState]:
        """解析灯光状态消息"""
        try:
            data = json.loads(payload)
            return LightState(
                is_on=bool(data.get('isOn', 0)),
                is_on1=bool(data.get('isOn1', 0)),
                is_on2=bool(data.get('isOn2', 0)),
                brightness_percent=int(data.get('brightnessPercent', 75)),
                mode=int(data.get('mode', 2)),
                timestamp=int(data.get('timestamp', 0))
            )
        except (json.JSONDecodeError, KeyError, ValueError) as e:
            logger.error(f"解析灯光状态失败: {e}")
            return None
    
    @staticmethod
    def parse_screen_state(payload: str) -> Optional[ScreenState]:
        """解析屏幕状态消息"""
        try:
            data = json.loads(payload)
            return ScreenState(
                brightness=int(data.get('brightness', 80)),
                is_active=bool(data.get('is_screen_active', 1)),
                dim_time_s=int(data.get('dim_time_s', 60)),
                off_time_s=int(data.get('off_time_s', 120)),
                timestamp=int(data.get('ts', 0))
            )
        except (json.JSONDecodeError, KeyError, ValueError) as e:
            logger.error(f"解析屏幕状态失败: {e}")
            return None
    
    @staticmethod
    def parse_sensor_data(payload: str) -> Optional[SensorData]:
        """解析传感器数据消息"""
        try:
            data = json.loads(payload)
            return SensorData(
                temperature=float(data.get('temp', 0.0)),
                humidity=float(data.get('humi', 0.0)),
                light_level=float(data.get('light', 0.0)),  # 解析光照数据
                timestamp=int(data.get('ts', 0))
            )
        except (json.JSONDecodeError, KeyError, ValueError) as e:
            logger.error(f"解析传感器数据失败: {e}")
            return None
    
    @staticmethod
    def parse_heartbeat(payload: str) -> Optional[HeartbeatData]:
        """解析心跳消息"""
        try:
            data = json.loads(payload)
            return HeartbeatData(
                device_sn=str(data.get('device_sn', '')),
                timestamp=int(data.get('timestamp', 0)),
                mqtt_connected=bool(data.get('mqtt_connected', 1)),
                signal_strength=int(data.get('signal_strength', 0))
            )
        except (json.JSONDecodeError, KeyError, ValueError) as e:
            logger.error(f"解析心跳数据失败: {e}")
            return None
    
    @staticmethod
    def parse_all_data_report(payload: str) -> Optional[AllDataReport]:
        """解析全量数据上报"""
        try:
            data = json.loads(payload)
            return AllDataReport(
                sn=str(data.get('sn', '')),
                timestamp=int(data.get('ts', 0)),
                light=data.get('l', {}),
                sensor=data.get('s', {}),
                screen=data.get('d', {})
            )
        except (json.JSONDecodeError, KeyError, ValueError) as e:
            logger.error(f"解析全量数据失败: {e}")
            return None
    
    @staticmethod
    def parse_bind_info(payload: str) -> Optional[Dict[str, str]]:
        """解析绑定信息"""
        try:
            data = json.loads(payload)
            return {
                'sn': str(data.get('sn', '')),
                'mac': str(data.get('mac', ''))
            }
        except (json.JSONDecodeError, KeyError) as e:
            logger.error(f"解析绑定信息失败: {e}")
            return None
    
    # 消息构建方法
    @staticmethod
    def build_light_control_command(light_state: int, mode: int = None, brightness: int = None) -> str:
        """构建灯光控制命令"""
        cmd = {"Light_state": light_state}
        if mode is not None:
            cmd["Mode"] = mode
        if brightness is not None:
            cmd["BrightnessPercent"] = brightness
        return json.dumps(cmd)
    
    @staticmethod
    def build_screen_control_command(brightness: int = None, dim_time: int = None, off_time: int = None) -> str:
        """构建屏幕控制命令"""
        cmd = {}
        if brightness is not None:
            cmd["brightness"] = brightness
        if dim_time is not None:
            cmd["dim_time_s"] = dim_time
        if off_time is not None:
            cmd["off_time_s"] = off_time
        return json.dumps(cmd)
    
    @staticmethod
    def build_simple_request(request_type: str) -> str:
        """构建简单请求消息"""
        return json.dumps({"request": request_type})
    
    @staticmethod
    def build_bind_response(success: bool, message: str = "") -> str:
        """构建绑定响应"""
        if success:
            return json.dumps("success")
        else:
            return json.dumps({"result": "failed", "message": message})
    
    @staticmethod
    def build_unbind_command() -> str:
        """构建解绑命令"""
        return json.dumps({"cmd": "unbind"})
    
    # 验证方法
    @staticmethod
    def validate_temperature(temp: float) -> bool:
        """验证温度范围 0-50℃"""
        return 0 <= temp <= 50
    
    @staticmethod
    def validate_humidity(humi: float) -> bool:
        """验证湿度范围 20-90% RH"""
        return 20 <= humi <= 90
    
    @staticmethod
    def validate_brightness(brightness: int) -> bool:
        """验证亮度范围 0-100"""
        return 0 <= brightness <= 100