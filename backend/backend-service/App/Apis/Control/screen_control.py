"""
屏幕控制API（Flask-RESTful风格）
提供屏幕控制相关接口（控制、状态查询）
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

# 屏幕控制参数解析器（适配硬件期望格式）
screen_control_parser = reqparse.RequestParser()
screen_control_parser.add_argument('brightness', type=int, location='json')  # 屏幕亮度（0-100）
screen_control_parser.add_argument('dim_time_s', type=int, location='json')   # 变暗时间（秒）
screen_control_parser.add_argument('off_time_s', type=int, location='json')  # 关闭时间（秒）


class ScreenControlResource(Resource):
    """屏幕控制资源类（封装POST控制、GET状态查询）"""

    @token_required  # 复用认证装饰器，验证用户权限
    def post(self, current_user):
        """控制屏幕接口（POST请求）- 适配硬件期望格式"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 2. 解析并校验请求参数
            args = screen_control_parser.parse_args()

            # 3. 构建硬件期望的MQTT控制消息
            control_message = {}
            
            # 4. 处理不同参数（带基础合法性校验）
            if args['brightness'] is not None:
                brightness = args['brightness']
                if not 0 <= brightness <= 100:
                    return response(400, "亮度值必须在0-100之间")
                control_message['brightness'] = brightness

            if args['dim_time_s'] is not None:
                dim_time = args['dim_time_s']
                if dim_time < 0:
                    return response(400, "变暗时间必须大于等于0")
                control_message['dim_time_s'] = dim_time

            if args['off_time_s'] is not None:
                off_time = args['off_time_s']
                if off_time < 0:
                    return response(400, "关闭时间必须大于等于0")
                control_message['off_time_s'] = off_time

            # 5. 检查是否至少有一个参数
            if not control_message:
                return response(400, "至少需传递一个控制参数（brightness/dim_time_s/off_time_s）")

            # 6. 发送MQTT控制命令
            from App.Mqtt.hardware_protocol import HardwareProtocol
            mqtt_topic = HardwareProtocol.get_topic('screen_control', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(control_message)
            )

            # 7. 根据发送结果返回响应
            if send_success:
                # 发送命令后立即请求状态更新
                status_topic = HardwareProtocol.get_topic('screen_update', device_sn=device.device_sn)
                mqtt_service.publish(
                    topic=status_topic,
                    payload=json.dumps({"request": "screen_status"})
                )
                
                return response(200, "屏幕控制命令发送成功", {
                    "device_sn": device.device_sn,
                    "command": control_message,
                    "status_requested": True
                })
            else:
                return response(500, "MQTT命令发送失败，请检查设备连接")

        except Exception as e:
            return response(500, f"屏幕控制失败：{str(e)}")

    @token_required  # 需验证用户权限才能查询状态
    def get(self, current_user):
        """获取屏幕状态接口（GET请求）- 从当前用户获取设备信息"""
        try:
            # 1. 从当前用户获取绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 2. 构建状态查询命令（ESP8266标准格式）
            status_command = {"request": "screen_status"}

            # 3. 发送MQTT状态查询命令
            from App.Mqtt.hardware_protocol import HardwareProtocol
            mqtt_topic = HardwareProtocol.get_topic('screen_update', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(status_command)
            )

            # 4. 返回查询结果
            if send_success:
                return response(200, "屏幕状态查询请求已发送", {
                    "device_sn": device.device_sn,
                    "request": status_command
                })
            else:
                return response(500, "状态查询请求发送失败，请检查设备连接")

        except Exception as e:
            return response(500, f"获取屏幕状态失败：{str(e)}")


