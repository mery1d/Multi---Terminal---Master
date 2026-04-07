"""
设备管理接口（Flask-RESTful风格）
包含设备绑定、解绑、列表查询、详情查询、信息更新等管理功能
"""
from flask_restful import Resource, reqparse
from datetime import datetime

from App.models import Device, BindCode, User
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 设备更新参数解析器（仅允许更新指定字段）
device_update_parser = reqparse.RequestParser()
device_update_parser.add_argument('device_name', type=str, location='json',
                                 help='设备名称（可选，支持1-50个字符）')
device_update_parser.add_argument('device_type', type=str, location='json',
                                 help='设备类型（可选，需符合系统定义的类型规范）')


class DeviceListResource(Resource):
    """设备列表资源类（封装用户设备列表查询）"""

    @token_required
    def get(self, current_user):
        """获取用户设备列表（GET请求）"""
        try:
            # 1. 使用设备管理器获取用户设备对象
            from App.Device.device_manager import DeviceManager
            device_manager = DeviceManager()
            
            # 加载用户设备
            devices = device_manager.load_user_devices(current_user.id)
            
            if not devices:
                return response(200, "设备列表查询成功", {
                    "devices": [],
                    "total": 0
                })

            # 2. 获取所有设备对象并转换为响应格式
            device_list = []
            
            for device in devices:
                state = device.current_state
                # 从数据库获取设备配置信息
                from App.models import Device, DeviceConfig
                device_db = Device.query.filter_by(device_sn=device.device_sn).first()
                device_config = device_db.config if device_db else None
                sensors = state.get('sensors', {})
                
                device_list.append({
                    'id': device.device_id,
                    'device_sn': device.device_sn,
                    'device_name': device_db.device_name if device_db else '光联小站',
                    'status': {
                        'online': state.get('online', False),
                        'last_seen': state.get('last_seen')
                    },
                    'light': {
                        'switch': state.get('light_status') == 'on',
                        'brightness': state.get('brightness', device_config.light_brightness if device_config else 50)
                    },
                    'screen': {
                        'switch': state.get('screen_status') == 'on',
                        'brightness': state.get('screen_brightness', device_config.screen_brightness if device_config else 70)
                    },
                    'sensor': {
                        'temperature': float(sensors.get('temperature', device_config.latest_temperature if device_config else 25.0)),
                        'humidity': float(sensors.get('humidity', device_config.latest_humidity if device_config else 50.0))
                    }
                })

            # 3. 返回列表数据和总数
            return response(200, "设备列表查询成功", {
                "devices": device_list,
                "total": len(device_list)
            })

        except Exception as e:
            return response(500, f"获取设备列表失败：{str(e)}")


class DeviceDetailResource(Resource):
    """设备详情资源类（封装单设备查询、更新、删除、解绑）"""

    @token_required
    def get(self, current_user, device_id):
        """获取单个设备详情（GET请求）"""
        try:
            # 1. 使用设备生命周期管理器获取设备对象
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_id(current_user.id, int(device_id))
            
            if not device:
                return response(404, "设备不存在或无查询权限")

            # 3. 获取设备详情数据（简化格式）
            from App.models import Device, DeviceConfig
            device_db = Device.query.filter_by(device_sn=device.device_sn).first()
            device_config = None
            if device_db:
                device_config = DeviceConfig.query.filter_by(device_sn=device.device_sn).first()
            
            device_detail = {
                'id': device.device_id,
                'device_sn': device.device_sn,
                'device_name': device_db.device_name if device_db else '未知设备',
                'status': 'online' if device.current_state.get('online', False) else 'offline',
                'last_seen': device.current_state.get('last_seen'),
                'light': {
                    'switch': device.current_state.get('light_status') == 'on',
                    'brightness': device.current_state.get('brightness', device_config.light_brightness if device_config else 50),
                    'mode': device.current_state.get('mode', device_config.light_mode if device_config else 'reading')
                },
                'screen': {
                    'switch': device.current_state.get('screen_status') == 'on',
                    'brightness': device.current_state.get('screen_brightness', device_config.screen_brightness if device_config else 70)
                },
                'sensor': {
                    'temperature': float(device.current_state.get('sensors', {}).get('temperature', device_config.latest_temperature if device_config else 25.0)),
                    'humidity': float(device.current_state.get('sensors', {}).get('humidity', device_config.latest_humidity if device_config else 50.0))
                }
            }

            return response(200, "设备详情查询成功", {
                "device": device_detail
            })

        except Exception as e:
            return response(500, f"获取设备详情失败：{str(e)}")

    @token_required
    def put(self, current_user, device_id):
        """更新设备信息（PUT请求，仅允许更新设备名称、设备类型）"""
        try:
            # 1. 验证设备归属
            device = Device.query.filter_by(
                id=device_id,
                user_id=current_user.id
            ).first()
            if not device:
                return response(404, "设备不存在或无更新权限")

            # 2. 解析并校验更新参数
            args = device_update_parser.parse_args()
            # 检查是否传递了可更新的参数
            if all(value is None for value in args.values()):
                return response(400, "至少需传递一个可更新字段（device_name/device_type）")

            # 3. 更新设备字段（仅更新传递的非空参数）
            if args['device_name'] is not None:
                # 补充设备名称长度校验（1-50字符）
                if not 1 <= len(args['device_name']) <= 50:
                    return response(400, "设备名称长度需在1-50字符之间")
                device.device_name = args['device_name']

            if args['device_type'] is not None:
                # 可补充设备类型合法性校验（如匹配系统支持的类型列表）
                device.device_type = args['device_type']

            # 4. 提交数据库更新
            db.session.commit()

            return response(200, "设备信息更新成功", {
                "device": {
                    "id": device.id,
                    "device_name": device.device_name,
                    "device_type": device.device_type
                }
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"更新设备信息失败：{str(e)}")

    @token_required
    def delete(self, current_user, device_id):
        """删除设备（DELETE请求，完全移除设备记录）"""
        try:
            # 1. 验证设备归属
            device = Device.query.filter_by(
                id=device_id,
                user_id=current_user.id
            ).first()
            if not device:
                return response(404, "设备不存在或无删除权限")

            # 2. 删除设备记录
            db.session.delete(device)
            db.session.commit()

            return response(200, "设备删除成功")

        except Exception as e:
            db.session.rollback()
            return response(500, f"删除设备失败：{str(e)}")


class DeviceUnbindResource(Resource):
    """设备解绑资源类（单独封装解绑功能，与删除区分）"""

    @token_required
    def delete(self, current_user, device_id):
        """设备解绑（DELETE请求，清除用户关联，保留设备记录）"""
        try:
            # 1. 使用设备生命周期管理器查找设备
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_id(current_user.id, int(device_id))
            
            if not device:
                return response(404, "设备不存在或无解绑权限")

            # 3. 设备生命周期管理 - 清理设备对象
            try:
                # 使用设备管理器清理设备
                from App.Device.device_manager import DeviceManager
                device_manager = DeviceManager()
                device_manager.remove_device(str(current_user.id), device.device_sn)
                lifecycle_manager.on_device_unbound(current_user.id, device.device_sn)
                
                # 4. 更新数据库状态
                device_db = Device.query.filter_by(
                    device_sn=device.device_sn
                ).first()
                if device_db:
                    device_db.user_id = None
                    device_db.status = 'unbound'
                    device_db.mqtt_up_topic = None
                    device_db.mqtt_down_topic = None
                    db.session.commit()

                return response(200, "设备解绑成功")
                
            except Exception as e:
                db.session.rollback()
                return response(500, f"设备解绑失败：{str(e)}")

        except Exception as e:
            return response(500, f"设备解绑失败：{str(e)}")



"""
设备管理接口 - 兼容API文档版本
支持基于device_sn的设备管理操作
"""
from flask_restful import Resource, reqparse
from datetime import datetime

from App.models import Device
from App.exts import db
from App.Apis.Auth.auth_api import token_required

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 设备更新参数解析器（兼容API文档）
device_update_parser = reqparse.RequestParser()
device_update_parser.add_argument('device_sn', type=str, required=True, location='json',
                                 help='设备SN号（必填）')
device_update_parser.add_argument('device_name', type=str, location='json',
                                 help='设备名称')

# 设备查询参数解析器 - 支持JSON和查询参数
device_query_parser = reqparse.RequestParser()
device_query_parser.add_argument('device_sn', type=str, required=True, location=['json', 'args'],
                                help='设备SN号（必填）')


class DeviceQueryResource(Resource):
    """设备查询资源类（基于device_sn）"""

    @token_required
    def post(self, current_user):
        """获取单个设备详情（基于device_sn参数）"""
        try:
            # 支持从JSON或查询参数获取device_sn
            from flask import request
            if request.is_json:
                data = request.get_json()
                print(data)
                device_sn = data.get('device_sn')
            else:
                args = device_query_parser.parse_args()
                device_sn = args['device_sn']
            
            if not device_sn:
                return response(400, "缺少必需参数: device_sn")
            
            # 使用设备生命周期管理器获取设备对象
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_sn(current_user.id, device_sn)
            
            if not device:
                return response(404, "设备不存在或无查询权限")

            # 获取完整的设备详情，包括配置和状态
            from App.models import Device
            device_db = Device.query.filter_by(device_sn=device.device_sn).first()
            device_config = device_db.config if device_db else None
            sensors = device.current_state.get('sensors', {})
            
            device_detail = {
                'id': device.device_id,
                'device_sn': device.device_sn,
                'device_name': device_db.device_name if device_db else '光联小站',
                'status': {
                    'online': device.current_state.get('online', False),
                    'last_seen': device.current_state.get('last_seen')
                },
                'light': {
                    'switch': device.current_state.get('light_status') == 'on',
                    'brightness': device.current_state.get('brightness', device_config.light_brightness if device_config else 50),
                    'mode': device.current_state.get('mode', device_config.light_mode if device_config else 'reading')
                },
                'screen': {
                    'switch': device.current_state.get('screen_status') == 'on',
                    'brightness': device.current_state.get('screen_brightness', device_config.screen_brightness if device_config else 70),
                    'dim_time': device_config.screen_dim_time if device_config else 60,
                    'off_time': device_config.screen_off_time if device_config else 300
                },
                'sensor': {
                    'temperature': float(sensors.get('temperature', device_config.latest_temperature if device_config else 25.0)),
                    'humidity': float(sensors.get('humidity', device_config.latest_humidity if device_config else 50.0))
                }
            }

            return response(200, "设备详情获取成功", device_detail)

        except Exception as e:
            return response(500, f"获取设备详情失败：{str(e)}")

    @token_required
    def put(self, current_user):
        """更新设备信息（基于device_sn）"""
        try:
            args = device_update_parser.parse_args()
            device_sn = args['device_sn']
            device_name = args.get('device_name')

            if not device_name:
                return response(400, "设备名称不能为空")

            # 使用设备生命周期管理器获取设备对象
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_sn(current_user.id, device_sn)
            
            if not device:
                return response(404, "设备不存在或无更新权限")

            # 更新设备名称（同时更新设备对象和数据库）
            device.current_state['device_name'] = device_name
            device._sync_to_database()
            
            # 更新数据库中的设备名称
            from App.models import Device
            device_db = Device.query.filter_by(device_sn=device.device_sn).first()
            if device_db:
                device_db.device_name = device_name
                db.session.commit()

            return response(200, "设备信息更新成功", {
                'device_sn': device.device_sn,
                'device_name': device_name,
                'device_type': device.current_state.get('device_type', 'light'),
                'status': 'online' if device.current_state.get('online', False) else 'offline'
            })

        except Exception as e:
            return response(500, f"更新设备信息失败：{str(e)}")

    @token_required
    def delete(self, current_user):
        """删除设备（基于device_sn）"""
        try:
            # 支持从JSON或查询参数获取device_sn
            from flask import request
            if request.is_json:
                data = request.get_json()
                device_sn = data.get('device_sn')
            else:
                args = device_query_parser.parse_args()
                device_sn = args['device_sn']
            
            if not device_sn:
                return response(400, "缺少必需参数: device_sn")

            # 使用设备生命周期管理器获取设备对象
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            device = lifecycle_manager.get_device_by_sn(current_user.id, device_sn)
            
            if not device:
                return response(404, "设备不存在或无删除权限")

            # 使用设备生命周期管理器清理设备
            lifecycle_manager.on_device_unbound(current_user.id, device_sn)
            
            # 从数据库中删除设备
            device_db = Device.query.filter_by(
                device_sn=device_sn,
                user_id=current_user.id
            ).first()
            
            if device_db:
                db.session.delete(device_db)
                db.session.commit()

            return response(200, "设备删除成功", {
                'device_sn': device_sn,
                'deleted_at': datetime.now().strftime('%Y-%m-%d %H:%M:%S')
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"删除设备失败：{str(e)}")


