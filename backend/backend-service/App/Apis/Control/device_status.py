"""
设备状态查询API
提供获取设备最新状态的接口
"""

from flask_restful import Resource, reqparse
from App.models import Device, DeviceConfig
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service
from App.Mqtt.hardware_protocol import HardwareProtocol
import json

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class DeviceStatusResource(Resource):
    """设备状态查询资源类"""

    @token_required
    def get(self, current_user):
        """获取用户绑定设备的最新状态"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 2. 获取设备配置信息
            config = DeviceConfig.query.filter_by(device_sn=device.device_sn).first()
            
            # 3. 构建状态数据
            status_data = {
                "device_info": {
                    "device_sn": device.device_sn,
                    "device_name": device.device_name,
                    "status": device.status,
                    "last_online": device.last_online.isoformat() if device.last_online else None,
                    "bound_time": device.bound_time.isoformat() if device.bound_time else None
                },
                "light": {
                    "switch": getattr(config, 'light_switch', 0) if config else 0,
                    "brightness": getattr(config, 'light_brightness', 75) if config else 75,
                    "mode": getattr(config, 'light_mode', '1') if config else '1'
                } if config else None,
                "screen": {
                    "brightness": getattr(config, 'screen_brightness', 80) if config else 80,
                    "active": getattr(config, 'screen_active', 1) if config else 1,
                    "dim_time": getattr(config, 'screen_dim_time', 60) if config else 60,
                    "off_time": getattr(config, 'screen_off_time', 120) if config else 120
                } if config else None,
                "sensor": {
                    "temperature": getattr(config, 'latest_temp', 0.0) if config else 0.0,
                    "humidity": getattr(config, 'latest_humidity', 0.0) if config else 0.0,
                    "last_update": config.sensor_update_time.isoformat() if config and config.sensor_update_time else None
                } if config else None
            }

            return response(200, "设备状态获取成功", status_data)

        except Exception as e:
            return response(500, f"获取设备状态失败：{str(e)}")

    @token_required
    def post(self, current_user):
        """主动请求设备状态更新"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 2. 解析请求参数
            parser = reqparse.RequestParser()
            parser.add_argument('type', type=str, required=True, 
                              choices=['light', 'screen', 'sensor', 'all'],
                              help='状态类型必须为light/screen/sensor/all', 
                              location='json')
            args = parser.parse_args()
            status_type = args['type']

            # 3. 发送状态查询命令
            success = False
            if status_type == 'light' or status_type == 'all':
                topic = HardwareProtocol.get_topic('light_update', device_sn=device.device_sn)
                success = mqtt_service.publish(topic, json.dumps({"request": "light_status"}))
            
            if status_type == 'screen' or status_type == 'all':
                topic = HardwareProtocol.get_topic('screen_update', device_sn=device.device_sn)
                success = mqtt_service.publish(topic, json.dumps({"request": "screen_status"})) or success
            
            if status_type == 'sensor' or status_type == 'all':
                topic = HardwareProtocol.get_topic('sensor_update', device_sn=device.device_sn)
                success = mqtt_service.publish(topic, json.dumps({"request": "sensor_data"})) or success

            return response(200, "状态更新请求已发送", {
                "device_sn": device.device_sn,
                "type": status_type,
                "success": success
            })

        except Exception as e:
            return response(500, f"请求状态更新失败：{str(e)}")