"""
设备状态更新API（Flask-RESTful风格）
提供设备各模块状态更新和全量数据更新接口
"""
import json
import time
from flask_restful import Resource, reqparse

from App.models import Device
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service
from App.Mqtt.hardware_protocol import HardwareProtocol

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class SensorUpdateResource(Resource):
    """传感器数据更新接口"""

    @token_required
    def post(self, current_user):
        """请求传感器数据上报"""
        try:
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            from App.Mqtt.hardware_protocol import HardwareProtocol
            mqtt_topic = HardwareProtocol.get_topic('sensor_update', device_sn=device.device_sn)

            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps({"request": "sensor_data"})
            )

            if send_success:
                return response(200, "传感器数据更新请求已发送", {
                    "device_sn": device.device_sn
                })
            else:
                return response(500, "MQTT命令发送失败")

        except Exception as e:
            return response(500, f"传感器数据更新失败：{str(e)}")


class ScreenUpdateResource(Resource):
    """屏幕状态更新资源类"""

    @token_required
    def post(self, current_user):
        """请求屏幕状态更新"""
        try:
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 构建屏幕状态请求命令
            update_command = {"request": "screen_status"}
            
            # 发送MQTT请求
            mqtt_topic = HardwareProtocol.get_topic('screen_update', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(update_command)
            )

            if send_success:
                return response(200, "屏幕状态更新请求已发送", {
                    "device_sn": device.device_sn,
                    "request": update_command
                })
            else:
                return response(500, "屏幕状态更新请求发送失败")

        except Exception as e:
            return response(500, f"屏幕状态更新失败：{str(e)}")


class LightUpdateResource(Resource):
    """灯光状态更新资源类"""

    @token_required
    def post(self, current_user):
        """请求灯光状态更新"""
        try:
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 构建灯光状态请求命令
            update_command = {"request": "light_status"}
            
            # 发送MQTT请求
            mqtt_topic = HardwareProtocol.get_topic('light_update', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(update_command)
            )

            if send_success:
                return response(200, "灯光状态更新请求已发送", {
                    "device_sn": device.device_sn,
                    "request": update_command
                })
            else:
                return response(500, "灯光状态更新请求发送失败")

        except Exception as e:
            return response(500, f"灯光状态更新失败：{str(e)}")


class AllDataUpdateResource(Resource):
    """全量数据更新资源类"""

    @token_required
    def post(self, current_user):
        """请求设备全量数据更新"""
        try:
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 构建全量数据请求命令
            update_command = {"request": "all_data"}
            
            # 发送MQTT请求
            mqtt_topic = HardwareProtocol.get_topic('all_data_update', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(update_command)
            )

            if send_success:
                return response(200, "设备全量数据更新请求已发送", {
                    "device_sn": device.device_sn,
                    "request": update_command
                })
            else:
                return response(500, "全量数据更新请求发送失败")

        except Exception as e:
            return response(500, f"全量数据更新失败：{str(e)}")


class DeviceUnbindRemoteResource(Resource):
    """设备远程解绑资源类"""

    @token_required
    def post(self, current_user):
        """远程解绑设备"""
        try:
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")

            # 构建解绑命令
            unbind_command = {
                "action": "unbind",
                "device_sn": device.device_sn,
                "timestamp": int(time.time())
            }
            
            # 发送MQTT解绑请求
            mqtt_topic = HardwareProtocol.get_topic('device_unbind', device_sn=device.device_sn)
            send_success = mqtt_service.publish(
                topic=mqtt_topic,
                payload=json.dumps(unbind_command)
            )

            if send_success:
                return response(200, "设备远程解绑请求已发送", {
                    "device_sn": device.device_sn,
                    "command": unbind_command
                })
            else:
                return response(500, "设备远程解绑请求发送失败")

        except Exception as e:
            return response(500, f"设备远程解绑失败：{str(e)}")