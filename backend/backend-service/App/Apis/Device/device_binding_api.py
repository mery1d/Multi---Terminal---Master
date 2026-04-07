"""
设备绑定API（Flask-RESTful风格）
实现功能：
1. 设备绑定码生成（用户端请求后端生成）
2. 设备绑定验证（设备端通过MQTT上传绑定请求）
3. MQTT消息监听（后端监听设备绑定消息）
4. 绑定码清理（定时清理过期绑定码）
"""

from flask_restful import Resource, reqparse
from datetime import datetime, timedelta
import random
import string
import json
import time

from App.models import User, Device, BindCode
from App.exts import db
from App.Apis.Auth.auth_api import token_required
from App.Mqtt.mqtt_ext import mqtt_service


# ================== 工具函数 ==================
def response(code, message, data=None):
    """统一返回格式，便于前后端接口规范一致"""
    return {"code": code, "message": message, "data": data or {}}, code


def on_bind_message(client, userdata, message):
    """
    MQTT绑定消息回调函数
    - 当设备端向 `device/bind/{code}/up` 发布消息时触发
    - 由后端处理绑定逻辑
    """
    topic = message.topic
    payload = message.payload.decode('utf-8')
    DeviceBindingService.handle_device_bind_message(topic, payload)


# ================== 生成绑定码 ==================
class GenerateBindCodeResource(Resource):
    """生成设备绑定码（用户请求触发）"""

    @token_required  # 要求用户已登录并带有token
    def post(self, current_user):
        try:
            # 1. 校验：是否已绑定过设备
            if current_user.device:  # 修复：使用device而不是bound_device
                return response(400, "用户已绑定设备，请先解绑")

            # 2. 检查是否已有未过期绑定码（避免重复生成）
            existing_code = BindCode.query.filter_by(
                user_id=current_user.id,
                status=0
            ).filter(
                BindCode.expires_at > datetime.now()
            ).first()

            if existing_code:
                # 动态生成MQTT主题
                bind_code = existing_code.code
                mqtt_up_topic = f"device/bind/{bind_code}/up"
                mqtt_down_topic = f"device/bind/{bind_code}/down"

                return response(200, "绑定码已存在", {
                    "bind_code": existing_code.code,
                    "expires_at": existing_code.expires_at.isoformat(),
                    "mqtt_up_topic": mqtt_up_topic,
                    "mqtt_down_topic": mqtt_down_topic
                })

            # 3. 生成新的绑定码（6位大写字母+数字）
            bind_code = ''.join(random.choices(string.ascii_uppercase + string.digits, k=6))


            new_bind_code = BindCode(
                user_id=current_user.id,
                code=bind_code,
                status=0,  # 未使用
                expires_at=datetime.now() + timedelta(minutes=5)  # 有效期5分钟
            )
            db.session.add(new_bind_code)
            db.session.commit()

            # 生成MQTT主题并临时订阅
            mqtt_up_topic = f"device/bind/{bind_code}/up"  # 设备 → 后端
            mqtt_down_topic = f"device/bind/{bind_code}/down"  # 后端 → 设备

            # 临时订阅该绑定码的主题，绑定后取消订阅
            try:
                # 在生成绑定码的地方添加详细调试
                print(f"=== MQTT连接状态检查 ===")
                print(f"mqtt_service实例: {id(mqtt_service)}")
                print(f"mqtt_service.client: {mqtt_service.client}")
                print(f"mqtt_service.is_connected(): {mqtt_service.is_connected()}")
                
                # 检查MQTT服务是否已连接
                if not mqtt_service.is_connected():
                    print("MQTT服务未连接，尝试重新初始化...")
                    # 强制重新连接
                    from App import create_app
                    app = create_app()
                    mqtt_service.init_app(app)
                    time.sleep(1)
                    print(f"重新连接后状态: {mqtt_service.is_connected()}")
                    
                    if not mqtt_service.is_connected():
                        return response(500, "MQTT服务未连接")
                else:
                    print("✅ MQTT服务已连接，继续订阅...")
                
                # 使用正确的订阅方法并设置回调
                mqtt_service.subscribe_with_callback([mqtt_up_topic], current_user.id, on_bind_message)
                print(f"已订阅临时绑定主题: {mqtt_up_topic}")
            except Exception as e:
                print(f"临时MQTT订阅失败：{str(e)}")
                return response(500, f"MQTT订阅失败：{str(e)}")

            return response(200, "绑定码生成成功", {
                "bind_code": bind_code,
                "expires_at": new_bind_code.expires_at.isoformat(),
                "mqtt_up_topic": mqtt_up_topic,
                "mqtt_down_topic": mqtt_down_topic
            })

        except Exception as e:
            db.session.rollback()
            return response(500, f"生成绑定码失败：{str(e)}")


# ================== 检查绑定状态 ==================
class CheckBindStatusResource(Resource):
    """检查用户绑定状态"""

    @token_required
    def get(self, current_user):
        try:
            # 1. 已绑定设备
            if current_user.device:  # 修复：使用device而不是bound_device
                device = current_user.device  # 修复：使用device而不是bound_device
                return response(200, "用户已绑定设备", {
                    "status": "bound",
                    "device": {
                        "id": device.id,
                        "device_sn": device.device_sn,
                        "device_mac": device.device_mac,
                        "device_name": device.device_name,
                        "online_status": device.status,  # 注意：这里应该是status而不是online_status
                        "bound_time": device.bound_at.isoformat() if device.bound_at else None
                    }
                })

            # 2. 未绑定，但有未过期的绑定码
            active_code = BindCode.query.filter_by(
                user_id=current_user.id,
                status=0
            ).filter(
                BindCode.expires_at > datetime.now()  # 修复：使用expires_at而不是expire_time
            ).first()

            if active_code:
                return response(200, "有未使用的绑定码", {
                    "status": "binding",
                    "bind_code": active_code.code,
                    "expires_at": active_code.expires_at.isoformat()
                })

            # 3. 未绑定，也没有绑定码
            return response(200, "未绑定设备", {"status": "unbound"})

        except Exception as e:
            return response(500, f"检查绑定状态失败：{str(e)}")


# ================== 设备绑定服务 ==================
class DeviceBindingService:
    """设备绑定逻辑：处理设备端上报的绑定请求"""

    @staticmethod
    def handle_device_bind_message(topic, payload):
        """
        处理设备绑定消息
        典型流程：
        1. 设备发起绑定请求（包含 sn + mac）
        2. 校验绑定码是否有效
        3. 校验设备是否已存在
        4. 绑定成功 → 入库 → 通知设备
        """
        from App import create_app
        app = create_app()

        with app.app_context():
            try:
                # 1. 解析消息
                message = json.loads(payload)
                device_mac = message.get("mac")
                device_sn = message.get("sn")

                if not device_mac or not device_sn:
                    print(f"设备绑定消息格式错误: {message}")
                    return

                # 2. 从 topic 提取绑定码
                topic_parts = topic.split("/")
                if len(topic_parts) < 3:
                    print(f"无效的主题格式: {topic}")
                    return
                bind_code = topic_parts[2]

                # 3. 校验绑定码有效性
                bind_record = BindCode.query.filter_by(
                    code=bind_code,
                    status=0
                ).filter(
                    BindCode.expires_at > datetime.now()  # 修复：使用expires_at
                ).first()

                if not bind_record:
                    # 绑定码无效或过期
                    fail_msg = {
                        "status": "fail",
                        "result": "fail",
                        "reason": "绑定码无效或已过期",
                        "timestamp": datetime.now().isoformat()
                    }
                    mqtt_service.publish(f"device/bind/{bind_code}/down", json.dumps(fail_msg))
                    return

                # 4. 检查设备是否已存在
                existing_device = Device.query.filter(
                    (Device.device_sn == device_sn) |
                    (Device.device_mac == device_mac)
                ).first()

                if existing_device:
                    fail_msg = {
                        "status": "fail",
                        "result": "fail",
                        "reason": "设备已存在",
                        "timestamp": datetime.now().isoformat()
                    }
                    mqtt_service.publish(f"device/bind/{bind_code}/down", json.dumps(fail_msg))
                    return

                # 5. 创建设设备记录
                new_device = Device(
                    device_sn=device_sn,
                    device_mac=device_mac,
                    device_name="光联小站",  # 默认设备名称
                    user_id=bind_record.user_id,
                    status=1,  # 新绑定设备默认为在线状态
                    bound_at=datetime.now(),
                    last_seen_at=datetime.now(),
                    last_online=datetime.now()  # 设置最后在线时间为当前时间，避免被立即标记为离线
                )
                db.session.add(new_device)

                # 6. 更新绑定码状态（已使用）
                bind_record.status = 1
                bind_record.device_mac = device_mac
                bind_record.device_sn = device_sn
                db.session.commit()

                # 发送成功消息给设备
                response_topic = f"device/bind/{bind_code}/down"
                response_message = {
                    "status": "success",      # 给后端/APP使用
                    "result": "success",      # 给设备端使用
                    "message": "设备绑定成功",
                    "device_id": new_device.id,
                    "timestamp": datetime.now().isoformat()
                }
                mqtt_service.publish(response_topic, json.dumps(response_message))

                # 8. 设备生命周期管理 - 创建设备对象
                try:
                    from App.Device.device_lifecycle import DeviceLifecycleManager
                    lifecycle_manager = DeviceLifecycleManager()
                    lifecycle_manager.on_device_bound(bind_record.user_id, device_sn)

                    print(f"设备绑定成功: 用户ID={bind_record.user_id}, 设备SN={device_sn}")
                except Exception as e:
                    print(f"设备绑定后创建设备对象失败: {e}")

                # 9. 绑定完成后取消订阅临时主题
                mqtt_up_topic = f"device/bind/{bind_code}/up"
                try:
                    mqtt_service.unsubscribe_topics([mqtt_up_topic])
                    print(f"绑定完成，取消订阅临时主题: {mqtt_up_topic}")
                except Exception as e:
                    print(f"取消订阅失败：{str(e)}")

            except Exception as e:
                # 异常处理
                db.session.rollback()
                fail_msg = {
                    "status": "fail",
                    "result": "fail",
                    "reason": "服务器异常",
                    "timestamp": datetime.now().isoformat()
                }
                mqtt_service.publish(topic.replace("/up", "/down"), json.dumps(fail_msg))
                print(f"处理设备绑定消息失败: {str(e)}")


# ================== 绑定码清理服务 ==================
class BindCodeCleanupService:
    """绑定码清理服务"""

    @staticmethod
    def cleanup_expired_codes():
        """清理过期的绑定码"""
        try:
            # 查询所有过期的绑定码
            expired_codes = BindCode.query.filter(
                BindCode.expires_at < datetime.now(),
                BindCode.status == 0
            ).all()

            if not expired_codes:
                return

            # 清理过期绑定码
            for code in expired_codes:
                code.status = 2  # 标记为已过期
                
                # 清理过期绑定码的MQTT主题
                mqtt_up_topic = f"device/bind/{code.code}/up"
                try:
                    mqtt_service.unsubscribe_topics([mqtt_up_topic])
                    print(f"清理过期绑定码，取消订阅主题: {mqtt_up_topic}")
                except Exception as e:
                    print(f"取消订阅失败：{str(e)}")
            
            db.session.commit()
            print(f"清理了 {len(expired_codes)} 个过期绑定码")

        except Exception as e:
            db.session.rollback()
            print(f"清理过期绑定码失败：{str(e)}")


