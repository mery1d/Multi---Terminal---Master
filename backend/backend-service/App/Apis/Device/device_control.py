"""
设备控制API（Flask-RESTful风格）
使用新的设备对象系统进行设备控制
"""
import time
import logging
from flask_restful import Resource, reqparse

from App.Apis.Auth.auth_api import token_required
from App.Device.device_lifecycle import DeviceLifecycleManager

# 创建模块专用日志器
logger = logging.getLogger(__name__)

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 设备控制参数解析器
device_control_parser = reqparse.RequestParser()
device_control_parser.add_argument('action', type=str, required=True, 
                                  help='控制动作不能为空', location='json')
device_control_parser.add_argument('parameters', type=dict, required=False, 
                                  default={}, help='控制参数', location='json')


class DeviceControlResource(Resource):
    """设备控制资源类（使用设备对象系统）"""

    @token_required
    def post(self, current_user, device_id):
        """控制设备（使用设备对象发送命令）"""
        try:
            # 1. 获取设备对象
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_id(current_user.id, device_id)
            
            if not device:
                return response(404, "设备不存在或无控制权限")

            # 2. 解析请求参数
            args = device_control_parser.parse_args()
            action = args['action']
            parameters = args['parameters']

            # 3. 发送控制命令并等待响应
            command_id = device.send_command(
                action=action,
                parameters=parameters,
                callback=self._handle_command_response,
                timeout=5
            )

            # 4. 返回立即响应
            return response(200, "设备控制指令已发送", {
                "device_info": {
                    "device_id": device_id,
                    "device_sn": device.device_sn,
                    "device_name": device.current_state.get('device_name', '未知设备'),
                    "online": device.current_state.get('online', False)
                },
                "control_detail": {
                    "action": action,
                    "parameters": parameters,
                    "command_id": command_id,
                    "timestamp": int(time.time())
                }
            })

        except Exception as e:
            return response(500, f"设备控制失败：{str(e)}")

    def _handle_command_response(self, response_data):
        """处理命令响应（可以扩展为WebSocket推送等）"""
        logger.info(f"设备命令响应: {response_data}")


class DeviceStateResource(Resource):
    """设备状态查询资源类"""

    @token_required
    def get(self, current_user, device_id):
        """获取设备当前状态"""
        try:
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_id(current_user.id, device_id)
            
            if not device:
                return response(404, "设备不存在或无查询权限")

            return response(200, "设备状态查询成功", {
                "device_info": {
                    "device_id": device_id,
                    "device_sn": device.device_sn,
                    "device_name": device.current_state.get('device_name', '未知设备')
                },
                "state": device.get_state()
            })

        except Exception as e:
            return response(500, f"获取设备状态失败：{str(e)}")


class DeviceBatchControlResource(Resource):
    """批量设备控制资源类"""

    @token_required
    def post(self, current_user):
        """批量控制用户的所有设备"""
        try:
            args = device_control_parser.parse_args()
            action = args['action']
            parameters = args['parameters']

            lifecycle_manager = DeviceLifecycleManager()
            user_devices = lifecycle_manager.device_manager.get_user_devices(str(current_user.id))
            
            if not user_devices:
                return response(404, "用户暂无绑定设备")

            # 向所有设备发送命令
            command_results = []
            for device in user_devices:
                try:
                    command_id = device.send_command(action, parameters)
                    command_results.append({
                        "device_sn": device.device_sn,
                        "device_id": device.device_id,
                        "command_id": command_id,
                        "success": True
                    })
                except Exception as e:
                    command_results.append({
                        "device_sn": device.device_sn,
                        "device_id": device.device_id,
                        "success": False,
                        "error": str(e)
                    })

            return response(200, "批量控制命令已发送", {
                "total_devices": len(user_devices),
                "successful_commands": len([r for r in command_results if r['success']]),
                "failed_commands": len([r for r in command_results if not r['success']]),
                "results": command_results
            })

        except Exception as e:
            return response(500, f"批量设备控制失败：{str(e)}")


