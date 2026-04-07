"""
认证授权接口（Flask-RESTful 风格）
包含注册、登录、退出、注销、刷新Token、修改密码、获取邮箱验证码等核心功能
"""
from flask import Blueprint, request, jsonify, current_app, session
from flask_restful import Resource, Api, reqparse
from werkzeug.security import generate_password_hash, check_password_hash
import jwt
from datetime import datetime, timedelta
from functools import wraps
import random, string, re

import logging

# 创建模块专用日志器
logger = logging.getLogger(__name__)
from App.models import User, EmailCaptcha
from App.exts import db, mail
from flask_mail import Message




# 2. 统一返回函数（复用下方风格）
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code

# 3. JWT Token 验证装饰器（适配 Resource 类方法）
def token_required(f):
    @wraps(f)
    def decorated(self, *args, **kwargs):
        token = None
        # 从请求头获取 Token（格式：Authorization: Bearer <token>）
        if 'Authorization' in request.headers:
            auth_header = request.headers['Authorization']
            token = auth_header

        if not token:
            return response(401, 'Token is missing!')

        try:
            # 解码 Token 并获取当前用户
            data = jwt.decode(
                token,
                current_app.config['SECRET_KEY'],
                algorithms=['HS256'],
                options={"verify_exp": True}  # 强制验证过期时间
            )
            current_user = User.query.filter_by(id=data['user_id']).first()
            if not current_user:
                return response(401, 'Token is invalid (user not found)!')
        except jwt.ExpiredSignatureError:
            return response(401, 'Token has expired!')
        except jwt.InvalidTokenError:
            return response(401, 'Token is invalid!')
        except Exception as e:
            logger.error(f"Token verification error: {str(e)}")
            return response(401, 'Token verification failed!')

        # 将当前用户传入被装饰的方法
        return f(self, current_user, *args, **kwargs)
    return decorated


# -------------------------- 请求参数解析器 --------------------------
# 登录参数解析（对应原 login 接口）
login_parser = reqparse.RequestParser()
login_parser.add_argument('email', type=str, required=True, help='邮箱不能为空', location='json')
login_parser.add_argument('password', type=str, required=True, help='密码不能为空', location='json')

# 注册参数解析（复用下方 Register 逻辑，补充原 Blueprint 中的校验）
register_parser = reqparse.RequestParser()
register_parser.add_argument('username', type=str, required=True, help='用户名不能为空', location='json')
register_parser.add_argument('email', type=str, required=True, help='邮箱不能为空', location='json')
register_parser.add_argument('password', type=str, required=True, help='密码不能为空', location='json')
register_parser.add_argument('captcha', type=str, required=True, help='验证码不能为空', location='json')

# 邮箱验证码参数解析（复用下方逻辑）
email_captcha_parser = reqparse.RequestParser()
email_captcha_parser.add_argument('email', type=str, required=True, help='邮箱不能为空', location='json')

# 修改密码参数解析（新增，对应原 change_password 接口）
change_pwd_parser = reqparse.RequestParser()
change_pwd_parser.add_argument('old_password', type=str, required=True, help='旧密码不能为空', location='json')
change_pwd_parser.add_argument('new_password', type=str, required=True, help='新密码不能为空', location='json')


# -------------------------- Resource 类实现 --------------------------
class AuthLogin(Resource):
    """登录接口（对应原 /auth/login）"""
    def post(self):
        args = login_parser.parse_args()
        email = args['email']
        password = args['password']

        # 1. 校验用户是否存在
        user = User.query.filter_by(email=email).first()
        if not user:
            return response(400, '该邮箱未注册！')

        # 2. 校验密码
        if not check_password_hash(user.password_hash, password):
            return response(400, '密码错误！')

        # 3. 生成 JWT Token
        payload = {
            'user_id': user.id,
            'username': user.username,
            'email': user.email,
            'exp': datetime.utcnow() + timedelta(days=7)  # 有效期7天
        }
        token = jwt.encode(
            payload,
            current_app.config['SECRET_KEY'],
            algorithm='HS256'
        )

        # 4. 保存 Session（复用下方逻辑）
        session['user_id'] = user.id
        session['username'] = user.username
        session['email'] = user.email

        # 5. 设备生命周期管理 - 加载用户设备
        device_count = 0
        mqtt_subscribed = False
        try:
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            lifecycle_manager.on_user_login(user.id)
            
            from App.Device.device_manager import DeviceManager
            device_manager = DeviceManager()
            user_devices = device_manager.get_user_devices(str(user.id))
            device_count = len(user_devices)
            
            # 设置MQTT订阅
            from App.Mqtt.user_mqtt_manager import user_mqtt_manager
            if user_devices:
                subscribed = user_mqtt_manager.subscribe_for_user(user.id)
                mqtt_subscribed = subscribed
                if subscribed:
                    logger.info(f"用户 {user.id} 登录成功，已加载 {device_count} 个设备")
                else:
                    logger.warning(f"用户 {user.id} 登录成功，但MQTT订阅失败")
            else:
                logger.info(f"用户 {user.id} 登录成功，无绑定设备")
                
        except Exception as e:
            logger.error(f"用户登录设备加载异常: {str(e)}")

        # 5. 保存 Session（复用下方逻辑）
        session['user_id'] = user.id
        session['username'] = user.username
        session['email'] = user.email

        # 6. 返回结果
        return response(200, '登录成功！', {
            "user_id": user.id,
            "username": user.username,
            "email": user.email,
            "token": token,
            "mqtt_subscribed": mqtt_subscribed,
            "device_count": device_count
        })

    def get(self):
        """补充：检查登录状态（复用下方 Login 类的 get 逻辑）"""
        if session.get('user_id'):
            # 为已登录用户刷新 Token
            payload = {
                'user_id': session['user_id'],
                'username': session['username'],
                'email': session['email'],
                'exp': datetime.utcnow() + timedelta(days=7)
            }
            token = jwt.encode(
                payload,
                current_app.config['SECRET_KEY'],
                algorithm='HS256'
            )
            return response(200, "已登录", {
                "user_id": session['user_id'],
                "username": session['username'],
                "email": session['email'],
                "token": token
            })
        return response(401, "未登录")


class AuthLogout(Resource):
    """退出登录接口（对应原 /auth/logout）"""
    @token_required  # 需验证 Token
    def post(self, current_user):
        # 1. 设备生命周期管理 - 清理用户设备
        try:
            from App.Device.device_lifecycle import DeviceLifecycleManager
            lifecycle_manager = DeviceLifecycleManager()
            lifecycle_manager.on_user_logout(current_user.id)
            
            logger.info(f"用户 {current_user.id} 退出登录，设备已清理")
        except Exception as e:
            logger.error(f"用户退出登录设备清理异常: {str(e)}")

        # 2. MQTT取消订阅 - 清理用户主题订阅
        try:
            from App.Mqtt.user_mqtt_manager import user_mqtt_manager
            unsubscribed = user_mqtt_manager.unsubscribe_for_user(current_user.id)
            if unsubscribed:
                logger.info(f"用户 {current_user.id} 退出登录，MQTT主题已取消订阅")
            else:
                logger.warning(f"用户 {current_user.id} 退出登录，MQTT取消订阅失败或用户无订阅")
        except Exception as e:
            logger.error(f"用户退出登录MQTT取消订阅异常: {str(e)}")

        # 3. 清空 Session
        session.clear()

        # 4. 返回结果（实际项目可补充 Token 黑名单逻辑）
        return response(200, "退出登录成功！")


class AuthRegister(Resource):
    """注册接口（对应原 /auth/register，复用下方 Register 逻辑）"""
    def post(self):
        args = register_parser.parse_args()
        username = args['username']
        email = args['email']
        password = args['password']
        captcha = args['captcha']

        # 1. 基础参数校验
        if not (3 <= len(username) <= 20):
            return response(400, "用户名长度应在3-20位之间！")
        if not (6 <= len(password) <= 20):
            return response(400, "密码长度应在6-20位之间！")
        if not re.match(r'^[\w\.-]+@[\w\.-]+\.\w+$', email):
            return response(400, "邮箱格式不正确！")

        # 2. 验证码校验（复用下方逻辑）
        email_captcha = EmailCaptcha.query.filter_by(email=email, code=captcha).first()
        if not email_captcha:
            return response(400, "邮箱验证码错误！")

        # 3. 检查用户是否已存在（复用原 Blueprint 逻辑）
        if User.query.filter_by(email=email).first():
            return response(400, "该邮箱已被注册！")
        if User.query.filter_by(username=username).first():
            return response(400, "用户名已被占用！")

        # 4. 创建新用户
        try:
            # 删除已使用的验证码
            db.session.delete(email_captcha)
            # 新增用户（密码哈希存储）
            new_user = User(
                username=username,
                email=email,
                password_hash=generate_password_hash(password)
            )
            db.session.add(new_user)
            db.session.commit()

            # 5. 生成注册后的 Token（复用原逻辑）
            payload = {
                'user_id': new_user.id,
                'username': new_user.username,
                'email': new_user.email,
                'exp': datetime.utcnow() + timedelta(days=7)
            }
            token = jwt.encode(
                payload,
                current_app.config['SECRET_KEY'],
                algorithm='HS256'
            )

            return response(201, '注册成功！', {
                "user_id": new_user.id,
                "username": new_user.username,
                "email": new_user.email,
                "token": token
            })
        except Exception as e:
            db.session.rollback()
            logger.error(f"用户注册失败: {str(e)}")
            return response(500, f"注册失败：{str(e)}")


class AuthEmailCaptcha(Resource):
    """邮箱验证码接口（复用下方 EmailCaptcha 逻辑）"""
    def get(self):
        return self._send_captcha()

    def post(self):
        return self._send_captcha()

    def _send_captcha(self):
        """验证码发送核心逻辑（提取为私有方法）"""
        args = email_captcha_parser.parse_args()
        email = args['email']

        # 1. 生成4位数字验证码
        captcha = "".join(random.choices(string.digits, k=4))

        try:
            # 2. 发送邮件
            message = Message(
                subject="LightLink Station 验证码",
                recipients=[email],
                body=f"您的验证码是：{captcha}，请在 5 分钟内使用。"
            )
            mail.send(message)

            # 3. 保存验证码（删除旧验证码，避免重复）
            EmailCaptcha.query.filter_by(email=email).delete()
            db.session.add(EmailCaptcha(
                email=email, 
                code=captcha,
                type='register',
                is_used=False,
                expires_at=datetime.utcnow() + timedelta(minutes=5),
                created_at=datetime.utcnow()
            ))
            db.session.commit()

            logger.info(f"向邮箱 {email} 发送验证码成功")
            return response(200, "验证码发送成功！")
        except Exception as e:
            db.session.rollback()
            logger.error(f"向邮箱 {email} 发送验证码失败: {str(e)}")
            return response(500, f"验证码发送失败：{str(e)}")


class AuthDeleteAccount(Resource):
    """注销账号接口（对应原 /auth/delete）"""
    @token_required  # 需验证 Token
    def delete(self, current_user):
        try:
            # 删除用户（实际项目需先删除用户关联数据，如设备、订单等）
            db.session.delete(current_user)
            db.session.commit()
            # 清空 Session
            session.clear()
            logger.info(f"用户 {current_user.id} 账号注销成功")
            return response(200, "账号注销成功！")
        except Exception as e:
            db.session.rollback()
            logger.error(f"用户 {current_user.id} 账号注销失败: {str(e)}")
            return response(500, f"注销失败：{str(e)}")


class AuthRefreshToken(Resource):
    """刷新 Token 接口（对应原 /auth/refresh）"""
    @token_required  # 需验证旧 Token
    def post(self, current_user):
        # 生成新 Token（复用原逻辑）
        payload = {
            'user_id': current_user.id,
            'username': current_user.username,
            'email': current_user.email,
            'exp': datetime.utcnow() + timedelta(days=7)
        }
        new_token = jwt.encode(
            payload,
            current_app.config['SECRET_KEY'],
            algorithm='HS256'
        )
        return response(200, "Token 刷新成功！", {"token": new_token})


class AuthChangePassword(Resource):
    """修改密码接口（对应原 /auth/password）"""
    @token_required  # 需验证 Token
    def put(self, current_user):
        args = change_pwd_parser.parse_args()
        old_password = args['old_password']
        new_password = args['new_password']

        # 1. 校验新密码长度
        if not (6 <= len(new_password) <= 20):
            return response(400, "新密码长度应在6-20位之间！")

        # 2. 校验旧密码
        if not check_password_hash(current_user.password, old_password):
            return response(400, "当前密码不正确！")

        # 3. 更新密码
        try:
            current_user.password = generate_password_hash(new_password)
            db.session.commit()
            logger.info(f"用户 {current_user.id} 修改密码成功")
            return response(200, "密码修改成功！")
        except Exception as e:
            db.session.rollback()
            logger.error(f"用户 {current_user.id} 修改密码失败: {str(e)}")
            return response(500, f"密码修改失败：{str(e)}")


