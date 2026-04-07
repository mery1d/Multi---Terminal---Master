"""
灯光控制接口（Flask-RESTful风格）
包含开关、亮度、颜色等控制功能（复用全局api实例）
"""
import json
import time
from flask_restful import Resource, reqparse

from App.models import Device
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 灯光控制参数解析器（明确参数类型和位置）
light_control_parser = reqparse.RequestParser()
light_control_parser.add_argument('power', type=bool, location='json')  # 开关状态（true/false）
light_control_parser.add_argument('brightness', type=int, location='json')  # 亮度（0-100）
light_control_parser.add_argument('mode', type=str, location='json')  # 工作模式（normal/breathing等）
light_control_parser.add_argument('color', type=dict, location='json')  # 颜色参数（保留但不下发给硬件）


class LightControlResource(Resource):
    """灯光控制资源类（封装POST控制、GET状态查询）"""

    @token_required  # 复用认证装饰器，验证用户权限
    def post(self, current_user):
        """控制灯光接口（POST请求）- 从当前用户获取设备信息"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            print(device)
            # 2. 解析并校验请求参数
            args = light_control_parser.parse_args()
            # ESP8266协议允许空参数请求，设备会使用默认值

            # 3. 构建MQTT控制命令（ESP8266标准格式）
            command = {}

            # 4. 处理不同控制参数（带合法性校验）
            if args['power'] is not None:
                command['Light_state'] = 1 if args['power'] else 0
            if args['brightness'] is not None:
                brightness = args['brightness']
                if not 0 <= brightness <= 100:
                    return response(400, "亮度值必须在0-100之间")
                command['BrightnessPercent'] = brightness
            if args['mode'] is not None:
                mode_mapping = {
                    'normal': 1,
                    'breathing': 2,
                    'rainbow': 3,
                    'strobe': 4
                }
                if args['mode'] not in mode_mapping:
                    return response(400, f"模式需为以下之一：{list(mode_mapping.keys())}")
                command['Mode'] = mode_mapping[args['mode']]

            # 5. 检查是否至少有一个参数
            if not command:
                return response(400, "至少需传递一个控制参数（power/brightness/color/mode）")

            # 5. 发送MQTT控制命令
            from App.Mqtt.hardware_protocol import HardwareProtocol
            mqtt_topic = HardwareProtocol.get_topic('light_control', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(command)
            )

            # 6. 根据发送结果返回响应
            if send_success:
                # 发送命令后立即请求状态更新
                status_topic = HardwareProtocol.get_topic('light_update', device_sn=device.device_sn)
                mqtt_service.publish(
                    topic=status_topic,
                    payload=json.dumps({"request": "light_status"})
                )
                
                return response(200, "灯光控制命令发送成功", {
                    "device_sn": device.device_sn,
                    "command": command,
                    "status_requested": True
                })
            else:
                return response(500, "MQTT命令发送失败，请检查设备连接")

        except Exception as e:
            return response(500, f"控制灯光失败：{str(e)}")

    @token_required  # 需验证用户权限才能查询状态
    def get(self, current_user):
        """获取灯光状态接口（GET请求）- 从当前用户获取设备信息"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 2. 构建状态查询命令（ESP8266标准格式）
            status_command = {"request": "light_status"}

            # 3. 发送MQTT状态查询命令
            from App.Mqtt.hardware_protocol import HardwareProtocol
            mqtt_topic = HardwareProtocol.get_topic('light_update', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(status_command)
            )

            # 4. 返回查询结果
            if send_success:
                return response(200, "灯光状态查询请求已发送", {
                    "device_sn": device.device_sn,
                    "request": status_command
                })
            else:
                return response(500, "状态查询请求发送失败，请检查设备连接")

        except Exception as e:
            return response(500, f"获取灯光状态失败：{str(e)}")
