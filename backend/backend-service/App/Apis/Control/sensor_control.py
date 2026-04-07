"""
传感器控制API（Flask-RESTful风格）
提供传感器数据获取和历史数据查询接口
"""
import time
from flask_restful import Resource, reqparse

from App.models import Device
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 传感器历史数据查询参数解析器（处理URL查询参数）
sensor_history_parser = reqparse.RequestParser()
sensor_history_parser.add_argument('start_time', type=int, location='args',
                                  help='开始时间戳（可选，未提供则默认查询1小时内数据）')
sensor_history_parser.add_argument('end_time', type=int, location='args',
                                  help='结束时间戳（可选，未提供则默认当前时间）')
sensor_history_parser.add_argument('limit', type=int, default=20, location='args',
                                  help='返回条数限制（可选，默认20条，最大100条）')


class SensorResource(Resource):
    """温湿度传感器实时数据接口"""

    @token_required
    def get(self, current_user):
        """获取当前用户的温湿度传感器实时数据"""
        try:
            # 1. 获取当前用户的第一个设备（自动识别）
            device = Device.query.filter_by(user_id=current_user.id).first()
            if not device:
                return response(404, "您还没有绑定任何设备")

            # 2. 从MQTT缓存获取温湿度数据
            cache_key = f"sensor_data_{device.device_sn}"
            sensor_data = None
            
            # 检查MQTT客户端是否有缓存机制
            if hasattr(mqtt_service, 'cached_data'):
                sensor_data = mqtt_service.cached_data.get(cache_key)
            
            # 3. 如果无缓存数据，返回模拟的温湿度数据
            if not sensor_data:
                sensor_data = {
                    "temperature": 25.6,      # 温度（摄氏度）
                    "humidity": 58.3,        # 湿度（百分比）
                    "timestamp": int(time.time())
                }

            # 4. 返回温湿度数据
            return response(200, "温湿度传感器数据获取成功", {
                "device_sn": device.device_sn,
                "device_name": device.device_name or "智能温湿度传感器",
                "sensor_type": "温湿度传感器",
                "data": sensor_data
            })

        except Exception as e:
            return response(500, f"获取温湿度数据失败：{str(e)}")


class SensorHistoryResource(Resource):
    """温湿度传感器历史数据接口"""

    @token_required
    def get(self, current_user):
        """获取当前用户的温湿度传感器历史数据"""
        try:
            # 1. 获取当前用户的设备
            device = Device.query.filter_by(user_id=current_user.id).first()
            if not device:
                return response(404, "您还没有绑定任何设备")

            # 2. 解析查询参数
            args = sensor_history_parser.parse_args()
            start_time = args['start_time'] or (int(time.time()) - 3600)
            end_time = args['end_time'] or int(time.time())
            limit = min(args['limit'], 100)

            if start_time >= end_time:
                return response(400, "开始时间戳不能大于等于结束时间戳")

            # 3. 模拟温湿度历史数据（实际应从数据库查询）
            history_data = [
                {
                    "temperature": round(24.5 + (i * 0.15), 1),  # 温度变化
                    "humidity": round(55 + (i * 0.8), 1),        # 湿度变化
                    "timestamp": end_time - (i * 300)              # 每5分钟一条
                }
                for i in range(min(limit, int((end_time - start_time) / 300)))
                if (end_time - (i * 300)) >= start_time
            ]

            # 4. 返回温湿度历史数据
            return response(200, "温湿度传感器历史数据获取成功", {
                "device_sn": device.device_sn,
                "device_name": device.device_name or "智能温湿度传感器",
                "query_range": {
                    "start_time": start_time,
                    "end_time": end_time,
                    "data_points": len(history_data),
                    "interval_seconds": 300
                },
                "history_data": history_data
            })

        except Exception as e:
            return response(500, f"获取温湿度历史数据失败：{str(e)}")


