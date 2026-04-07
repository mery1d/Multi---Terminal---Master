"""
设备绑定API（Flask-RESTful风格）
提供设备绑定码生成、设备绑定功能
"""
from flask_restful import Resource, reqparse
import random
import string

from App.models import Device, User
from App.exts import db
from App.Apis.Auth.auth_api import token_required



# 统一返回函数（与其他接口保持格式一致）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 设备绑定参数解析器（处理POST请求的JSON参数）
device_bind_parser = reqparse.RequestParser()
device_bind_parser.add_argument('device_sn', type=str, required=True,
                               help='设备序列号不能为空（需符合设备SN格式）',
                               location='json')
device_bind_parser.add_argument('bind_code', type=str, required=True,
                               help='绑定码不能为空（6位数字）',
                               location='json')


class DeviceBindResource(Resource):
    """设备绑定资源类（封装绑定码生成、设备绑定功能）"""

    def generate_bind_code(self):
        """生成6位数字绑定码（内部工具方法）"""
        return ''.join(random.choices(string.digits, k=6))

    @token_required
    def get(self, current_user):
        """获取设备绑定码（GET请求）"""
        try:
            # 1. 生成6位绑定码
            bind_code = self.generate_bind_code()
            expires_in = 300  # 绑定码有效期5分钟（300秒）

            # 注：实际项目中需将绑定码+用户ID+过期时间存入缓存（如Redis），此处保留原简化逻辑
            # 示例缓存逻辑：redis_client.setex(f"bind_code:{bind_code}", expires_in, current_user.id)

            # 2. 返回绑定码信息
            return response(200, "绑定码生成成功", {
                "bind_code": bind_code,
                "expires_in": expires_in,  # 有效期（秒）
                "user_id": current_user.id,
                "tips": "绑定码有效期5分钟，请尽快完成设备绑定"
            })

        except Exception as e:
            return response(500, f"生成绑定码失败：{str(e)}")

    @token_required
    def post(self, current_user):
        """绑定设备（POST请求，需传递设备SN和绑定码）"""
        try:
            # 1. 解析并校验请求参数
            args = device_bind_parser.parse_args()
            device_sn = args['device_sn']
            bind_code = args['bind_code']

            # 补充绑定码格式校验（6位数字）
            if not (len(bind_code) == 6 and bind_code.isdigit()):
                return response(400, "绑定码格式错误，需为6位数字")

            # 注：实际项目中需校验绑定码有效性（从缓存获取并匹配当前用户）
            # 示例校验逻辑：
            # cached_user_id = redis_client.get(f"bind_code:{bind_code}")
            # if not cached_user_id or int(cached_user_id) != current_user.id:
            #     return response(400, "绑定码无效或已过期，请重新获取")

            # 2. 检查设备是否已被绑定
            existing_device = Device.query.filter_by(device_sn=device_sn).first()
            if existing_device:
                if existing_device.user_id == current_user.id:
                    return response(400, "该设备已绑定到您的账户，无需重复绑定")
                else:
                    return response(403, "该设备已被其他用户绑定，无法重复绑定")

            # 3. 创建新设备并关联当前用户
            device = Device(
                device_sn=device_sn,
                user_id=current_user.id,
                name=f"设备_{device_sn[-4:]}",  # 设备名称默认取SN后4位
                device_type="light",  # 默认设备类型（可根据实际场景调整）
                status="online"       # 默认状态为在线（可根据设备实际状态调整）
            )

            # 4. 提交数据库
            db.session.add(device)
            db.session.commit()

            # 5. 返回绑定成功后的设备信息
            return response(201, "设备绑定成功", {
                "device": {
                    "id": device.id,
                    "device_sn": device.device_sn,
                    "name": device.name,
                    "device_type": device.device_type,
                    "status": device.status,
                    "created_at": device.created_at.isoformat(),
                    "user_id": current_user.id
                },
                "tips": "设备绑定成功，可在设备列表中查看并控制"
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"绑定设备失败：{str(e)}")


