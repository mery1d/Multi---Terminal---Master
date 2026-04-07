"""
设备数据API
提供设备实时数据和历史数据查询接口
"""
from flask_restful import Resource, reqparse
from App.models import Device
from App.Apis.Auth.auth_api import token_required
from App.Services.device_service import device_service

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 查询参数解析器
data_query_parser = reqparse.RequestParser()
data_query_parser.add_argument('data_type', type=str, location='args', 
                              help='数据类型：light, screen, sensor, heartbeat')
data_query_parser.add_argument('limit', type=int, default=50, location='args',
                              help='返回条数限制（可选，默认50条，最大200条）')


class DeviceLatestDataResource(Resource):
    """设备最新数据资源类"""

    @token_required
    def get(self, current_user):
        """获取用户绑定设备的最新数据"""
        try:
            # 1. 获取用户绑定的设备
            device = current_user.device
            if not device:
                return response(404, "用户未绑定任何设备")
            
            # 2. 获取设备最新数据
            latest_data = device_service.get_device_latest_data(device.device_sn)
            if not latest_data:
                return response(200, "设备暂无数据", {
                    'device_sn': device.device_sn,
                    'device_name': device.device_name,
                    'status': device.status,
                    'data': {}
                })
            
            # 3. 添加设备基本信息
            latest_data['device_info'] = {
                'device_sn': device.device_sn,
                'device_name': device.device_name,
                'status': device.status,
                'last_seen_at': device.last_seen_at.isoformat() if device.last_seen_at else None
            }
            
            return response(200, "设备最新数据获取成功", latest_data)
            
        except Exception as e:
            return response(500, f"获取设备最新数据失败：{str(e)}")


class DeviceHistoryDataResource(Resource):
    """设备历史数据资源类"""

    @token_required
    def get(self, current_user, device_sn):
        """获取设备历史数据"""
        try:
            # 验证设备归属
            device = Device.query.filter_by(
                device_sn=device_sn,
                user_id=current_user.id
            ).first()
            
            if not device:
                return response(404, "设备不存在或无查询权限")
            
            # 解析查询参数
            args = data_query_parser.parse_args()
            data_type = args['data_type']
            limit = min(args['limit'], 200)  # 限制最大200条
            
            # 获取历史数据
            history_data = device_service.get_device_history_data(
                device_sn, 
                data_type=data_type, 
                limit=limit
            )
            
            return response(200, "设备历史数据获取成功", {
                'device_sn': device_sn,
                'data_type': data_type,
                'limit': limit,
                'count': len(history_data),
                'history_data': history_data
            })
            
        except Exception as e:
            return response(500, f"获取设备历史数据失败：{str(e)}")


class DeviceAllDataResource(Resource):
    """设备全量数据资源类"""

    @token_required
    def get(self, current_user, device_sn):
        """获取设备全量数据（最新数据+历史数据）"""
        try:
            # 验证设备归属
            device = Device.query.filter_by(
                    device_sn=device_sn,
                    user_id=current_user.id
                ).first()
            
            if not device:
                return response(404, "设备不存在或无查询权限")
            
            # 获取最新数据
            latest_data = device_service.get_device_latest_data(device_sn)
            
            # 获取各类历史数据
            sensor_history = device_service.get_device_history_data(device_sn, 'sensor', limit=20)
            light_history = device_service.get_device_history_data(device_sn, 'light', limit=10)
            screen_history = device_service.get_device_history_data(device_sn, 'screen', limit=10)
            
            return response(200, "设备全量数据获取成功", {
                'latest_data': latest_data,
                'history_data': {
                    'sensor': sensor_history,
                    'light': light_history,
                    'screen': screen_history
                }
            })
            
        except Exception as e:
            return response(500, f"获取设备全量数据失败：{str(e)}")