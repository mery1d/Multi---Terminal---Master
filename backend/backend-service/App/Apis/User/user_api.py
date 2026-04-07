"""
用户首页和个人中心API（Flask-RESTful风格）
提供用户专属首页数据、个人资料查询、使用统计功能
"""
from datetime import datetime, timedelta
from flask_restful import Resource
from sqlalchemy import func

from App.models import User, Device
from App.Apis.Auth.auth_api import token_required
from App.exts import db

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class UserHomepageResource(Resource):
    """用户首页资源类（聚合首页所需的设备统计、近期活动、通知等数据）"""

    @token_required
    def get(self, current_user):
        """获取用户首页数据（GET请求，返回个性化首页信息）"""
        try:
            # 1. 设备统计查询（总数、在线数、各类型设备数）
            device_stats = db.session.query(
                # 总设备数
                func.count(Device.id).label('total_devices'),
                # 在线设备数（通过case when统计）
                func.sum(
                    func.case(
                        [(Device.status == 'online', 1)],
                        else_=0
                    )
                ).label('online_devices'),
                # 灯光设备数
                func.sum(
                    func.case(
                        [(Device.device_type == 'light', 1)],
                        else_=0
                    )
                ).label('light_count'),
                # 屏幕设备数
                func.sum(
                    func.case(
                        [(Device.device_type == 'screen', 1)],
                        else_=0
                    )
                ).label('screen_count')
            ).filter(Device.user_id == current_user.id).first()

            # 2. 最近7天设备活跃度（筛选近7天有在线记录的设备）
            seven_days_ago = datetime.utcnow() - timedelta(days=7)
            recent_activity = Device.query.filter(
                Device.user_id == current_user.id,
                Device.last_online >= seven_days_ago
            ).all()

            # 3. 模拟用户最新通知（实际项目需关联通知表查询）
            notifications = [
                {
                    'id': 1,
                    'title': '设备已连接',
                    'message': f'{current_user.username}，您的智能灯已连接成功',
                    'type': 'success',
                    'timestamp': datetime.utcnow().isoformat(),
                    'read': False
                },
                {
                    'id': 2,
                    'title': '设备离线提醒',
                    'message': '您的客厅屏幕已离线，请检查网络连接',
                    'type': 'warning',
                    'timestamp': (datetime.utcnow() - timedelta(hours=2)).isoformat(),
                    'read': True
                }
            ]

            # 4. 构建首页完整数据（结构化分层，便于前端解析）
            homepage_data = {
                "user_info": {
                    "id": current_user.id,
                    "username": current_user.username,
                    "email": current_user.email,
                    "avatar": current_user.avatar_url or "/static/images/default-avatar.png",
                    "member_since": current_user.created_at.isoformat(),
                    "member_duration": f"{(datetime.utcnow() - current_user.created_at).days}天"
                },
                "dashboard_stats": {
                    "total_devices": device_stats.total_devices or 0,
                    "online_devices": device_stats.online_devices or 0,
                    "offline_devices": (device_stats.total_devices or 0) - (device_stats.online_devices or 0),
                    "light_devices": device_stats.light_count or 0,
                    "screen_devices": device_stats.screen_count or 0,
                    "online_rate": f"{round(((device_stats.online_devices or 0) / (device_stats.total_devices or 1)) * 100, 1)}%"
                },
                "recent_devices": [
                    {
                        "device_id": device.id,
                        "device_name": device.device_name,
                        "device_type": device.device_type,
                        "status": device.status,
                        "last_online": device.last_online.isoformat() if device.last_online else None,
                        "is_online": device.status == "online",
                        "icon": "lightbulb" if device.device_type == "light" else "tv"  # 前端图标映射
                    } for device in recent_activity
                ],
                "notifications": notifications,
                "quick_actions": [
                    {"action": "toggle_all_lights", "label": "一键开关灯", "icon": "lightbulb"},
                    {"action": "set_scene_mode", "label": "设置场景模式", "icon": "palette"},
                    {"action": "view_statistics", "label": "查看使用统计", "icon": "chart-bar"},
                    {"action": "add_device", "label": "添加新设备", "icon": "plus-circle"}
                ]
            }

            return response(200, "用户首页数据查询成功", homepage_data)

        except Exception as e:
            return response(500, f"获取首页数据失败：{str(e)}")


class UserProfileResourceIndex(Resource):
    """用户个人资料资源类（查询用户基础信息）"""

    @token_required
    def get(self, current_user):
        """获取用户个人资料（GET请求，返回用户完整信息）"""
        try:
            # 构建个人资料数据（包含所有用户核心字段）
            profile_data = {
                "id": current_user.id,
                "username": current_user.username,
                "email": current_user.email,
                "avatar_url": current_user.avatar_url or "/static/images/default-avatar.png",
                "phone": current_user.phone or "未绑定",
                "created_at": current_user.created_at.isoformat(),
                "updated_at": current_user.updated_at.isoformat() if current_user.updated_at else None,
                "device_count": Device.query.filter_by(user_id=current_user.id).count()
            }

            return response(200, "个人资料查询成功", profile_data)

        except Exception as e:
            return response(500, f"获取个人资料失败：{str(e)}")


class UserStatsResource(Resource):
    """用户使用统计资源类（返回用户设备使用相关统计数据）"""

    @token_required
    def get(self, current_user):
        """获取用户使用统计（GET请求，返回30天内使用趋势等数据）"""
        try:
            # 时间范围：过去30天
            thirty_days_ago = datetime.utcnow() - timedelta(days=30)

            # 1. 实际项目中需替换为数据库统计（此处保留原模拟逻辑，补充时间关联）
            # 模拟30天内使用趋势（按日期聚合）
            usage_trend = [
                {
                    "date": (thirty_days_ago + timedelta(days=i)).strftime("%Y-%m-%d"),
                    "control_commands": min(15, max(3, int(func.rand() * 10))),  # 随机3-15条指令
                    "active_duration": min(300, max(60, int(func.rand() * 240)))  # 随机60-300分钟活跃
                } for i in range(30)
            ]

            # 2. 核心统计指标（实际需从控制日志表、设备状态表聚合）
            stats_data = {
                "time_range": {
                    "start_date": thirty_days_ago.strftime("%Y-%m-%d"),
                    "end_date": datetime.utcnow().strftime("%Y-%m-%d"),
                    "days": 30
                },
                "core_metrics": {
                    "total_sessions": 42,  # 总登录会话数
                    "total_control_commands": sum([item["control_commands"] for item in usage_trend]),  # 总控制指令数
                    "avg_daily_commands": round(sum([item["control_commands"] for item in usage_trend]) / 30, 1),  # 日均指令数
                    "favorite_device": Device.query.filter_by(
                        user_id=current_user.id,
                        device_type="light"
                    ).first().device_name if Device.query.filter_by(
                        user_id=current_user.id,
                        device_type="light"
                    ).count() > 0 else "暂无",  # 常用设备（取第一个灯光设备）
                    "most_used_mode": "暖光模式",
                    "energy_saved": "12.5 kWh"
                },
                "usage_trend": usage_trend,
                "device_usage_rank": [
                    {"device_name": "卧室灯", "usage_rate": "35%"},
                    {"device_name": "客厅屏幕", "usage_rate": "28%"},
                    {"device_name": "书房灯", "usage_rate": "22%"},
                    {"device_name": "阳台灯", "usage_rate": "15%"}
                ]
            }

            return response(200, "用户使用统计查询成功", stats_data)

        except Exception as e:
            return response(500, f"获取使用统计失败：{str(e)}")


