"""
实时数据监控接口
提供设备实时数据获取、历史数据查询、统计分析等功能
"""

from flask_restful import Resource, reqparse
from datetime import datetime, timedelta
from sqlalchemy import func

from App.models import Device, DeviceData
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Services.device_service import DeviceService

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class RealtimeDataResource(Resource):
    """实时数据接口"""
    
    @token_required
    def get(self, current_user):
        """获取用户所有设备的实时数据"""
        try:
            devices = Device.query.filter_by(user_id=current_user.id, status=1).all()
            
            realtime_data = []
            for device in devices:
                latest_data = DeviceData.query.filter_by(
                    device_id=device.id
                ).order_by(DeviceData.created_at.desc()).first()
                
                if latest_data:
                    data = {
                        'device_sn': device.device_sn,
                        'device_name': device.device_name,
                        'device_type': device.device_type,
                        'data': latest_data.data,
                        'timestamp': latest_data.created_at.isoformat(),
                        'online': device.status == 1
                    }
                    realtime_data.append(data)
            
            return response(200, "实时数据获取成功", {
                'devices': realtime_data,
                'total': len(realtime_data),
                'timestamp': datetime.now().isoformat()
            })
            
        except Exception as e:
            return response(500, f"获取实时数据失败：{str(e)}")


class RealtimeHistoryDataResource(Resource):
    """设备历史数据接口"""
    
    @token_required
    def get(self, current_user):
        """获取设备历史数据"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('device_sn', type=str, required=True, location='args')
            parser.add_argument('start_time', type=str, location='args')
            parser.add_argument('end_time', type=str, location='args')
            parser.add_argument('limit', type=int, default=100, location='args')
            parser.add_argument('offset', type=int, default=0, location='args')
            
            args = parser.parse_args()
            
            # 验证设备归属
            device = Device.query.filter_by(
                device_sn=args['device_sn'],
                user_id=current_user.id
            ).first()
            
            if not device:
                return response(404, "设备不存在或无权限访问")
            
            # 构建查询
            query = DeviceData.query.filter_by(device_id=device.id)
            
            # 时间范围过滤
            if args['start_time']:
                start_dt = datetime.fromisoformat(args['start_time'].replace('Z', '+00:00'))
                query = query.filter(DeviceData.created_at >= start_dt)
            
            if args['end_time']:
                end_dt = datetime.fromisoformat(args['end_time'].replace('Z', '+00:00'))
                query = query.filter(DeviceData.created_at <= end_dt)
            
            # 分页和排序
            total = query.count()
            records = query.order_by(DeviceData.created_at.desc()).limit(
                args['limit']
            ).offset(args['offset']).all()
            
            history_data = []
            for record in records:
                history_data.append({
                    'id': record.id,
                    'data': record.data,
                    'timestamp': record.created_at.isoformat()
                })
            
            return response(200, "历史数据获取成功", {
                'device_sn': device.device_sn,
                'device_name': device.device_name,
                'total': total,
                'limit': args['limit'],
                'offset': args['offset'],
                'data': history_data
            })
            
        except Exception as e:
            return response(500, f"获取历史数据失败：{str(e)}")


class DeviceStatisticsResource(Resource):
    """设备统计接口"""
    
    @token_required
    def get(self, current_user):
        """获取设备统计数据"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('period', type=str, default='7d', location='args')  # 1d, 7d, 30d
            parser.add_argument('device_sn', type=str, location='args')
            
            args = parser.parse_args()
            
            # 计算时间范围
            end_time = datetime.now()
            if args['period'] == '1d':
                start_time = end_time - timedelta(days=1)
            elif args['period'] == '7d':
                start_time = end_time - timedelta(days=7)
            elif args['period'] == '30d':
                start_time = end_time - timedelta(days=30)
            else:
                start_time = end_time - timedelta(days=7)
            
            # 基础统计
            stats = {
                'total_devices': Device.query.filter_by(
                    user_id=current_user.id, status=1
                ).count(),
                'online_devices': Device.query.filter_by(
                    user_id=current_user.id, status=1
                ).count(),  # 简化处理，实际应该检查last_seen_at
                'total_data_points': 0,
                'period': args['period'],
                'start_time': start_time.isoformat(),
                'end_time': end_time.isoformat()
            }
            
            # 设备类型统计
            device_types = db.session.query(
                Device.device_type,
                func.count(Device.id)
            ).filter(
                Device.user_id == current_user.id,
                Device.status == 1
            ).group_by(Device.device_type).all()
            
            stats['device_types'] = [
                {'type': t[0], 'count': t[1]} for t in device_types
            ]
            
            return response(200, "统计数据获取成功", stats)
            
        except Exception as e:
            return response(500, f"获取统计数据失败：{str(e)}")


class AlertResource(Resource):
    """告警接口"""
    
    @token_required
    def get(self, current_user):
        """获取设备告警信息"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('device_sn', type=str, location='args')
            parser.add_argument('status', type=str, default='active', location='args')  # active, resolved, all
            
            args = parser.parse_args()
            
            # 这里简化处理，实际应该查询告警表
            alerts = []
            
            devices = Device.query.filter_by(
                user_id=current_user.id, status=1
            )
            
            if args['device_sn']:
                devices = devices.filter_by(device_sn=args['device_sn'])
            
            for device in devices.all():
                # 检查设备是否离线超过阈值
                if device.last_seen_at:
                    offline_duration = datetime.now() - device.last_seen_at
                    if offline_duration > timedelta(minutes=5):
                        alerts.append({
                            'device_sn': device.device_sn,
                            'device_name': device.device_name,
                            'alert_type': 'offline',
                            'message': f'设备离线超过{int(offline_duration.total_seconds()/60)}分钟',
                            'severity': 'warning',
                            'timestamp': device.last_seen_at.isoformat()
                        })
            
            return response(200, "告警信息获取成功", {
                'alerts': alerts,
                'total': len(alerts)
            })
            
        except Exception as e:
            return response(500, f"获取告警信息失败：{str(e)}")


class DeviceRealtimeStreamResource(Resource):
    """设备实时流数据接口"""
    
    @token_required
    def get(self, current_user):
        """获取实时流连接信息"""
        try:
            return response(200, "实时流连接信息", {
                'websocket_url': '/socket.io',
                'supported_events': [
                    'device_update',
                    'user_device_update',
                    'user_status_change',
                    'alert_notification'
                ],
                'authentication': {
                    'type': 'token',
                    'header': 'Authorization'
                }
            })
            
        except Exception as e:
            return response(500, f"获取流连接信息失败：{str(e)}")