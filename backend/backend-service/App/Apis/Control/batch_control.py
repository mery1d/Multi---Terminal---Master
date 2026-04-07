"""
批量控制API（Flask-RESTful风格）
提供批量设备控制接口
"""

from flask import Blueprint, request
from flask_restful import Resource, Api, reqparse
from datetime import datetime
import time

from App.models import Device
from App.Apis.Auth.auth_api import token_required  # 复用之前的token验证装饰器
from App.Mqtt.mqtt_ext import mqtt_service

# 统一返回函数（与认证接口保持一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


# 请求参数解析器
batch_control_parser = reqparse.RequestParser()
batch_control_parser.add_argument('devices', type=int, action='append', required=True,
                                  help='设备ID列表不能为空', location='json')
batch_control_parser.add_argument('action', type=str, required=True,
                                  help='控制动作不能为空', location='json')
batch_control_parser.add_argument('parameters', type=dict, default={},
                                  help='控制参数', location='json')


class BatchControlResource(Resource):
    """
    批量控制设备接口

    Request:
        {
            "devices": [1, 2, 3],
            "action": "turn_on",
            "parameters": {...}
        }

    Returns:
        {
            "code": 200,
            "message": "批量控制指令已发送",
            "data": {
                "results": [
                    {"device_id": 1, "success": True},
                    {"device_id": 2, "success": False, "error": "设备不存在或无权限"}
                ]
            }
        }
    """

    @token_required
    def post(self, current_user):
        try:
            # 解析请求参数
            args = batch_control_parser.parse_args()
            device_ids = args['devices']
            action = args['action']
            parameters = args['parameters']

            results = []

            # 遍历设备ID列表，逐一处理
            for device_id in device_ids:
                # 验证设备是否存在且属于当前用户
                device = Device.query.filter_by(
                    id=device_id,
                    user_id=current_user.id
                ).first()

                if not device:
                    results.append({
                        "device_id": device_id,
                        "success": False,
                        "error": "设备不存在或无权限"
                    })
                    continue

                # 构建控制消息
                control_message = {
                    "device_id": device_id,
                    "device_sn": device.device_sn,
                    "action": action,
                    "parameters": parameters,
                    "timestamp": int(time.time())
                }

                # 通过MQTT发送控制指令
                topic = f"device/{device.device_sn}/control"
                success = mqtt_service.publish(topic, control_message)
                
                # 发送控制命令后立即请求状态更新
                if success:
                    status_topic = f"device/{device.device_sn}/status"
                    mqtt_service.publish(status_topic, {"request": "status"})

                results.append({
                    "device_id": device_id,
                    "success": success,
                    "error": None if success else "MQTT发送失败",
                    "status_requested": success
                })

            return response(200, "批量控制指令已发送", {
                "results": results
            })

        except Exception as e:
            return response(500, f"批量控制失败: {str(e)}")



