"""
用户管理接口
提供用户资料管理、偏好设置、通知配置等功能
"""

from flask_restful import Resource, reqparse
from werkzeug.security import generate_password_hash
from datetime import datetime

from App.models import User, UserPreference, NotificationSetting
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Services.device_service import DeviceService

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class NewUserProfileResource(Resource):
    """用户资料接口"""
    
    @token_required
    def get(self, current_user):
        """获取用户资料"""
        try:
            user_data = {
                'id': current_user.id,
                'username': current_user.username,
                'email': current_user.email,
                'phone': current_user.phone,
                'avatar': current_user.avatar,
                'created_at': current_user.created_at.isoformat(),
                'last_login': current_user.last_login.isoformat() if current_user.last_login else None,
                'device_count': current_user.devices.filter_by(status=1).count()
            }
            
            return response(200, "获取用户资料成功", user_data)
            
        except Exception as e:
            return response(500, f"获取用户资料失败：{str(e)}")
    
    @token_required
    def put(self, current_user):
        """更新用户资料"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('email', type=str, location='json')
            parser.add_argument('phone', type=str, location='json')
            parser.add_argument('avatar', type=str, location='json')
            parser.add_argument('current_password', type=str, location='json')
            parser.add_argument('new_password', type=str, location='json')
            
            args = parser.parse_args()
            
            # 更新基本信息
            if args.get('email'):
                # 检查邮箱是否已存在
                existing = User.query.filter_by(email=args['email']).first()
                if existing and existing.id != current_user.id:
                    return response(400, "邮箱已被其他用户使用")
                current_user.email = args['email']
            
            if args.get('phone'):
                current_user.phone = args['phone']
            
            if args.get('avatar'):
                current_user.avatar = args['avatar']
            
            # 更新密码
            if args.get('new_password'):
                if not args.get('current_password'):
                    return response(400, "修改密码需要提供当前密码")
                
                # 验证当前密码
                from App.Apis.Auth.auth_api import verify_password
                if not verify_password(args['current_password'], current_user.password_hash):
                    return response(400, "当前密码错误")
                
                current_user.password_hash = generate_password_hash(args['new_password'])
            
            current_user.updated_at = datetime.now()
            db.session.commit()
            
            return response(200, "用户资料更新成功")
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"更新用户资料失败：{str(e)}")


class UserPreferenceResource(Resource):
    """用户偏好设置接口"""
    
    @token_required
    def get(self, current_user):
        """获取用户偏好设置"""
        try:
            preference = UserPreference.query.filter_by(user_id=current_user.id).first()
            
            if not preference:
                # 创建默认偏好
                preference = UserPreference(
                    user_id=current_user.id,
                    theme='light',
                    language='zh-CN',
                    timezone='Asia/Shanghai',
                    data_refresh_interval=30,
                    notification_enabled=True,
                    email_notifications=True,
                    push_notifications=True
                )
                db.session.add(preference)
                db.session.commit()
            
            pref_data = {
                'theme': preference.theme,
                'language': preference.language,
                'timezone': preference.timezone,
                'data_refresh_interval': preference.data_refresh_interval,
                'notification_enabled': preference.notification_enabled,
                'email_notifications': preference.email_notifications,
                'push_notifications': preference.push_notifications,
                'dashboard_layout': preference.dashboard_layout or {},
                'chart_preferences': preference.chart_preferences or {}
            }
            
            return response(200, "获取偏好设置成功", pref_data)
            
        except Exception as e:
            return response(500, f"获取偏好设置失败：{str(e)}")
    
    @token_required
    def put(self, current_user):
        """更新用户偏好设置"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('theme', type=str, choices=['light', 'dark', 'auto'], location='json')
            parser.add_argument('language', type=str, location='json')
            parser.add_argument('timezone', type=str, location='json')
            parser.add_argument('data_refresh_interval', type=int, location='json')
            parser.add_argument('notification_enabled', type=bool, location='json')
            parser.add_argument('email_notifications', type=bool, location='json')
            parser.add_argument('push_notifications', type=bool, location='json')
            parser.add_argument('dashboard_layout', type=dict, location='json')
            parser.add_argument('chart_preferences', type=dict, location='json')
            
            args = parser.parse_args()
            
            preference = UserPreference.query.filter_by(user_id=current_user.id).first()
            
            if not preference:
                preference = UserPreference(user_id=current_user.id)
                db.session.add(preference)
            
            # 更新设置
            for key, value in args.items():
                if value is not None:
                    setattr(preference, key, value)
            
            preference.updated_at = datetime.now()
            db.session.commit()
            
            return response(200, "偏好设置更新成功")
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"更新偏好设置失败：{str(e)}")


class NotificationSettingResource(Resource):
    """通知设置接口"""
    
    @token_required
    def get(self, current_user):
        """获取通知设置"""
        try:
            settings = NotificationSetting.query.filter_by(user_id=current_user.id).all()
            
            notification_settings = []
            for setting in settings:
                notification_settings.append({
                    'id': setting.id,
                    'type': setting.notification_type,
                    'enabled': setting.enabled,
                    'threshold': setting.threshold,
                    'frequency': setting.frequency,
                    'channels': setting.channels or ['push', 'email']
                })
            
            return response(200, "获取通知设置成功", {
                'settings': notification_settings,
                'total': len(notification_settings)
            })
            
        except Exception as e:
            return response(500, f"获取通知设置失败：{str(e)}")
    
    @token_required
    def post(self, current_user):
        """创建通知设置"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('type', type=str, required=True, location='json')
            parser.add_argument('enabled', type=bool, default=True, location='json')
            parser.add_argument('threshold', type=float, location='json')
            parser.add_argument('frequency', type=str, default='immediate', location='json')
            parser.add_argument('channels', type=list, location='json')
            
            args = parser.parse_args()
            
            # 检查是否已存在相同类型
            existing = NotificationSetting.query.filter_by(
                user_id=current_user.id,
                notification_type=args['type']
            ).first()
            
            if existing:
                return response(400, "该类型通知设置已存在")
            
            setting = NotificationSetting(
                user_id=current_user.id,
                notification_type=args['type'],
                enabled=args['enabled'],
                threshold=args.get('threshold'),
                frequency=args['frequency'],
                channels=args.get('channels', ['push', 'email'])
            )
            
            db.session.add(setting)
            db.session.commit()
            
            return response(201, "通知设置创建成功", {
                'id': setting.id,
                'type': setting.notification_type
            })
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"创建通知设置失败：{str(e)}")
    
    @token_required
    def put(self, current_user, setting_id):
        """更新通知设置"""
        try:
            setting = NotificationSetting.query.filter_by(
                id=setting_id,
                user_id=current_user.id
            ).first()
            
            if not setting:
                return response(404, "通知设置不存在")
            
            parser = reqparse.RequestParser()
            parser.add_argument('enabled', type=bool, location='json')
            parser.add_argument('threshold', type=float, location='json')
            parser.add_argument('frequency', type=str, location='json')
            parser.add_argument('channels', type=list, location='json')
            
            args = parser.parse_args()
            
            for key, value in args.items():
                if value is not None:
                    setattr(setting, key, value)
            
            setting.updated_at = datetime.now()
            db.session.commit()
            
            return response(200, "通知设置更新成功")
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"更新通知设置失败：{str(e)}")
    
    @token_required
    def delete(self, current_user, setting_id):
        """删除通知设置"""
        try:
            setting = NotificationSetting.query.filter_by(
                id=setting_id,
                user_id=current_user.id
            ).first()
            
            if not setting:
                return response(404, "通知设置不存在")
            
            db.session.delete(setting)
            db.session.commit()
            
            return response(200, "通知设置删除成功")
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"删除通知设置失败：{str(e)}")


class UserDashboardResource(Resource):
    """用户仪表板接口"""
    
    @token_required
    def get(self, current_user):
        """获取用户仪表板数据"""
        try:
            # 设备统计
            total_devices = current_user.devices.filter_by(status=1).count()
            online_devices = current_user.devices.filter_by(status=1).count()  # 简化处理
            
            # 今日数据量
            from datetime import datetime, timedelta
            today_start = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0)
            today_data_count = DeviceData.query.join(Device).filter(
                Device.user_id == current_user.id,
                DeviceData.created_at >= today_start
            ).count()
            
            # 告警统计
            alerts = NotificationSetting.query.filter_by(
                user_id=current_user.id,
                enabled=True
            ).count()
            
            dashboard_data = {
                'summary': {
                    'total_devices': total_devices,
                    'online_devices': online_devices,
                    'today_data_count': today_data_count,
                    'active_alerts': alerts
                },
                'recent_activities': [],  # 可以添加最近活动记录
                'device_status_distribution': {
                    'online': online_devices,
                    'offline': total_devices - online_devices
                }
            }
            
            return response(200, "仪表板数据获取成功", dashboard_data)
            
        except Exception as e:
            return response(500, f"获取仪表板数据失败：{str(e)}")