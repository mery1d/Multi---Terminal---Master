"""
用户资料API（Flask-RESTful风格）
提供用户资料查询和更新管理接口
"""
from flask_restful import Resource, reqparse
from datetime import datetime

from App.models import User
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Services.user_service import user_service

# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 用户资料更新参数解析器
profile_update_parser = reqparse.RequestParser()
profile_update_parser.add_argument('username', type=str, location='json',
                                  help='用户名（1-20个字符，字母、数字或下划线）')
profile_update_parser.add_argument('avatar', type=str, location='json',
                                  help='头像URL（可选）')


class UserProfileResource(Resource):
    """用户资料资源类（封装资料查询和更新功能）"""

    @token_required
    def get(self, current_user):
        """获取用户资料（GET请求）"""
        try:
            # 构建用户资料数据
            user_data = {
                "id": current_user.id,
                "username": current_user.username,
                "email": current_user.email,
                "avatar": current_user.avatar,
                "created_at": current_user.created_at.isoformat(),
                "updated_at": current_user.updated_at.isoformat() if current_user.updated_at else None
            }

            return response(200, "用户资料查询成功", {
                "user": user_data
            })

        except Exception as e:
            return response(500, f"获取用户资料失败：{str(e)}")

    @token_required
    def put(self, current_user):
        """更新用户资料（PUT请求）"""
        try:
            # 解析请求参数
            args = profile_update_parser.parse_args()

            # 收集可更新字段（过滤空值）
            update_data = {}
            if args['username'] is not None:
                update_data['username'] = args['username']
            if args['avatar'] is not None:
                update_data['avatar'] = args['avatar']

            # 检查是否有可更新的字段
            if not update_data:
                return response(400, "没有可更新的字段，请至少提供一个有效字段（username/avatar）")

            # 用户名唯一性校验
            if 'username' in update_data:
                # 补充用户名格式校验（1-20个字符）
                if not 1 <= len(update_data['username']) <= 20:
                    return response(400, "用户名长度必须在1-20个字符之间")

                # 检查用户名是否已被其他用户使用
                existing_user = User.query.filter_by(
                    username=update_data['username']
                ).first()
                if existing_user and existing_user.id != current_user.id:
                    return response(400, "用户名已存在，请选择其他用户名")

            # 更新用户资料（通过用户服务层）
            updated_user = user_service.update_user(current_user.id, **update_data)

            # 构建返回数据
            return response(200, "用户资料更新成功", {
                "user": {
                    "id": updated_user.id,
                    "username": updated_user.username,
                    "email": updated_user.email,
                    "avatar": updated_user.avatar,
                    "updated_at": updated_user.updated_at.isoformat()
                }
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"更新用户资料失败：{str(e)}")



