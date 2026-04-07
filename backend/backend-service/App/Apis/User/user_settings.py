"""
用户设置API（Flask-RESTful风格）
提供用户个性化设置的查询与更新接口（主题、语言、通知偏好等）
"""
from flask_restful import Resource, reqparse
from datetime import datetime

from App.models import User  # 实际项目中建议新增UserSettingModel存储设置
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Services.user_service import user_service

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 用户设置更新参数解析器（明确参数类型和校验规则）
settings_update_parser = reqparse.RequestParser()
# 主题：仅支持light/dark两种
settings_update_parser.add_argument('theme', type=str, choices=['light', 'dark'],
                                   location='json', help='主题仅支持light（亮色）或dark（暗色）')
# 语言：支持常见语言标识
settings_update_parser.add_argument('language', type=str, choices=['zh-CN', 'en-US', 'ja-JP'],
                                   location='json', help='语言仅支持zh-CN（中文）、en-US（英文）、ja-JP（日文）')
# 通知设置：嵌套字典参数，单独处理
settings_update_parser.add_argument('notifications', type=dict, location='json',
                                   help='通知设置（email/push/sms，布尔值）')
# 自动保存/备份：布尔值
settings_update_parser.add_argument('auto_save', type=bool, location='json',
                                   help='自动保存开关（true/false）')
settings_update_parser.add_argument('auto_backup', type=bool, location='json',
                                   help='自动备份开关（true/false）')


class UserSettingsResource(Resource):
    """用户设置资源类（封装设置查询、设置更新功能）"""

    def _get_default_settings(self):
        """获取默认设置（内部工具方法，无自定义设置时使用）"""
        return {
            "theme": "light",
            "language": "zh-CN",
            "notifications": {
                "email": True,
                "push": True,
                "sms": False
            },
            "auto_save": True,
            "auto_backup": False
        }

    def _validate_notifications(self, notifications):
        """验证通知设置格式（内部工具方法）"""
        if not isinstance(notifications, dict):
            return False, "通知设置需为字典格式"

        # 允许的通知类型及默认值
        valid_notify_types = {
            "email": True,
            "push": True,
            "sms": False
        }
        # 过滤无效字段，补充默认值
        validated = {}
        for notify_type, default_val in valid_notify_types.items():
            # 优先使用用户传递的值，无值则用默认，非布尔值则报错
            val = notifications.get(notify_type, default_val)
            if not isinstance(val, bool):
                return False, f"通知类型{notify_type}需为布尔值（true/false）"
            validated[notify_type] = val

        return True, validated

    @token_required
    def get(self, current_user):
        """获取用户设置（GET请求）"""
        try:
            # 注：实际项目中建议新增UserSettingModel关联用户ID，此处保留原简化逻辑
            # 优先从数据库获取用户自定义设置，无则返回默认设置
            # 示例查询逻辑：user_settings = UserSettingModel.query.filter_by(user_id=current_user.id).first()
            # user_settings = user_settings.to_dict() if user_settings else self._get_default_settings()

            # 暂用默认设置（替换为上述数据库查询逻辑即可）
            user_settings = self._get_default_settings()

            return response(200, "用户设置查询成功", {
                "settings": user_settings,
                "updated_at": datetime.utcnow().isoformat()  # 实际项目需从设置表获取
            })

        except Exception as e:
            return response(500, f"获取用户设置失败：{str(e)}")

    @token_required
    def put(self, current_user):
        """更新用户设置（PUT请求）"""
        try:
            # 1. 解析并校验请求参数
            args = settings_update_parser.parse_args()

            # 2. 获取当前设置（默认/数据库存储），作为更新基础
            current_settings = self._get_default_settings()  # 实际项目需替换为数据库查询
            # 示例：current_settings = UserSettingModel.query.filter_by(user_id=current_user.id).first().to_dict()

            # 3. 处理主题更新（非空则覆盖）
            if args['theme'] is not None:
                current_settings['theme'] = args['theme']

            # 4. 处理语言更新（非空则覆盖）
            if args['language'] is not None:
                current_settings['language'] = args['language']

            # 5. 处理通知设置（需单独校验格式）
            if args['notifications'] is not None:
                is_valid, notify_data = self._validate_notifications(args['notifications'])
                if not is_valid:
                    return response(400, notify_data)
                current_settings['notifications'] = notify_data

            # 6. 处理自动保存/备份更新（非空则覆盖）
            if args['auto_save'] is not None:
                current_settings['auto_save'] = args['auto_save']
            if args['auto_backup'] is not None:
                current_settings['auto_backup'] = args['auto_backup']

            # 7. 保存更新（实际项目需写入数据库）
            # 示例：user_service.update_user_settings(current_user.id, current_settings)
            # 此处保留原简化逻辑，仅返回更新结果

            return response(200, "用户设置更新成功", {
                "settings": current_settings,
                "updated_at": datetime.utcnow().isoformat()
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"更新用户设置失败：{str(e)}")


