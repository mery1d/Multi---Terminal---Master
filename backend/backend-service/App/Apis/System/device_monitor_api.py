"""
设备监控API
提供设备状态监控相关接口
"""
from flask import request, jsonify
from flask_restful import Resource, reqparse
from datetime import datetime

from App.Services.device_status_monitor import device_status_monitor
from App.Services.device_service import device_service
from App.Apis.Auth.auth_api import token_required
from App.models import Device
from App.exts import db


def response(code, message, data=None):
    """统一响应格式"""
    return {"code": code, "message": message, "data": data or {}}, code


class DeviceMonitorResource(Resource):
    """设备监控资源"""
    
    @token_required
    def get(self, current_user):
        """获取设备监控状态摘要"""
        try:
            summary = device_status_monitor.get_device_status_summary()
            return response(200, "设备状态摘要获取成功", summary)
            
        except Exception as e:
            return response(500, f"获取设备状态摘要失败: {str(e)}")


class DeviceStatusCheckResource(Resource):
    """设备状态检查资源"""
    
    @token_required
    def post(self, current_user):
        """强制检查设备状态"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('device_sn', type=str, required=True, 
                              help='设备序列号不能为空')
            args = parser.parse_args()
            
            device_sn = args['device_sn']
            
            # 检查设备是否属于当前用户
            device = Device.query.filter_by(
                device_sn=device_sn, 
                user_id=current_user.id
            ).first()
            
            if not device:
                return response(404, "设备不存在或无权限")
                
            # 强制检查设备状态
            is_offline = device_status_monitor.force_check_device(device_sn)
            
            return response(200, "设备状态检查完成", {
                'device_sn': device_sn,
                'is_offline': is_offline,
                'current_status': 'online' if device.status == 1 else 'offline',
                'last_online': device.last_online.isoformat() if device.last_online else None
            })
            
        except Exception as e:
            return response(500, f"设备状态检查失败: {str(e)}")


class DeviceMonitorControlResource(Resource):
    """设备监控控制资源"""
    
    @token_required
    def post(self, current_user):
        """控制设备监控服务"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('action', type=str, required=True,
                              choices=['start', 'stop', 'restart'],
                              help='操作必须是start/stop/restart')
            args = parser.parse_args()
            
            action = args['action']
            
            if action == 'start':
                if device_status_monitor.is_monitoring_for_user(str(current_user.id)):
                    return response(200, "用户设备监控服务已在运行")
                device_status_monitor.start_monitoring_for_user(str(current_user.id))
                return response(200, "用户设备监控服务已启动")
                
            elif action == 'stop':
                if not device_status_monitor.is_monitoring_for_user(str(current_user.id)):
                    return response(200, "用户设备监控服务未运行")
                device_status_monitor.stop_monitoring_for_user(str(current_user.id))
                return response(200, "用户设备监控服务已停止")
                
            elif action == 'restart':
                device_status_monitor.stop_monitoring_for_user(str(current_user.id))
                device_status_monitor.start_monitoring_for_user(str(current_user.id))
                return response(200, "用户设备监控服务已重启")
                
        except Exception as e:
            return response(500, f"设备监控服务控制失败: {str(e)}")


class UserDeviceStatusResource(Resource):
    """用户设备状态资源"""
    
    @token_required
    def get(self, current_user):
        """获取用户所有设备状态"""
        try:
            devices = Device.query.filter_by(user_id=current_user.id).all()
            
            device_list = []
            for device in devices:
                device_info = {
                    'device_sn': device.device_sn,
                    'device_name': device.device_name,
                    'status': 'online' if device.status == 1 else 'offline',
                    'last_online': device.last_online.isoformat() if device.last_online else None,
                    'create_time': device.create_time.isoformat() if device.create_time else None,
                    'offline_duration': 0
                }
                
                if device.last_online and device.status == 0:
                    duration = (datetime.now() - device.last_online).total_seconds()
                    device_info['offline_duration'] = int(duration)
                    
                device_list.append(device_info)
                
            return response(200, "用户设备状态获取成功", {
                'total_devices': len(device_list),
                'online_devices': len([d for d in device_list if d['status'] == 'online']),
                'offline_devices': len([d for d in device_list if d['status'] == 'offline']),
                'devices': device_list
            })
            
        except Exception as e:
            return response(500, f"获取用户设备状态失败: {str(e)}")


# 监控配置相关API
class DeviceMonitorConfigResource(Resource):
    """设备监控配置资源"""
    
    @token_required
    def get(self, current_user):
        """获取监控配置"""
        try:
            config = {
                'heartbeat_timeout': device_status_monitor.heartbeat_timeout,
                'check_interval': device_status_monitor.check_interval,
                'is_running': device_status_monitor.is_monitoring_for_user(str(current_user.id))
            }
            return response(200, "监控配置获取成功", config)
            
        except Exception as e:
            return response(500, f"获取监控配置失败: {str(e)}")
    
    @token_required
    def put(self, current_user):
        """更新监控配置"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('heartbeat_timeout', type=int, 
                              help='心跳超时时间必须为正整数')
            parser.add_argument('check_interval', type=int,
                              help='检查间隔必须为正整数')
            args = parser.parse_args()
            
            if args.get('heartbeat_timeout'):
                device_status_monitor.heartbeat_timeout = args['heartbeat_timeout']
                
            if args.get('check_interval'):
                device_status_monitor.check_interval = args['check_interval']
                
            return response(200, "监控配置更新成功", {
                'heartbeat_timeout': device_status_monitor.heartbeat_timeout,
                'check_interval': device_status_monitor.check_interval
            })
            
        except Exception as e:
            return response(500, f"更新监控配置失败: {str(e)}")