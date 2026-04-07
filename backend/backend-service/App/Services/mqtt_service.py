"""
MQTT服务管理器 - 支持ESP8266硬件协议
重构为支持新的硬件通信协议格式
"""
import threading
import json
import time
import asyncio
import logging
from datetime import datetime
import paho.mqtt.client as mqtt
import uuid
from App.Utils.logger import app_logger

from App.models import Device, db
from App.Services.device_service import DeviceService
from App.Services.optimized_websocket_service import push_to_user
from App.Mqtt.hardware_protocol import HardwareProtocol




class MqttService:
    """
    MQTT服务类 - 支持ESP8266硬件协议
    提供完整的硬件通信支持
    """

    def __init__(self):
        self.client = None
        self.app = None
        self.connected = False
        self.config = {}
        self.topics = {}
        self.device_service = DeviceService()
        self._start_time = time.time()
        self.topic_callbacks = {}  # 主题 -> 回调函数映射
        self.user_topic_map = {}   # 主题 -> 用户ID映射
        self._initialized = False  # 防止重复初始化

    def init_app(self, app):
        """
        初始化MQTT服务
        支持ESP8266硬件协议
        """
        if self._initialized:
            # 如果已经初始化，直接返回
            if self.app:
                with self.app.app_context():
                    app_logger.debug("MQTT服务已初始化，跳过重复初始化")
            return

        self.app = app
        self._initialized = True  # 标记为已初始化

        # 从app配置中读取MQTT配置
        self.config = {
            'host': app.config.get('MQTT_HOST', '101.37.126.152'),
            'port': app.config.get('MQTT_PORT', 1883),
            'username': app.config.get('MQTT_USERNAME', ''),
            'password': app.config.get('MQTT_PASSWORD', ''),
            'client_id': app.config.get('MQTT_CLIENT_ID', f'flask_mqtt_{uuid.uuid4().hex[:8]}'),
            'keepalive': app.config.get('MQTT_KEEPALIVE', 60),
            'clean_session': app.config.get('MQTT_CLEAN_SESSION', True)
        }

        # 主题配置 - 系统监控主题
        self.topics = {
            'backend_status': 'system/backend/status',
            'backend_health': 'system/backend/health',
        }

        # 初始化MQTT客户端
        self._init_client()

        # 启动连接
        self._start_connection()

        # 注册到app扩展中
        app.extensions = getattr(app, 'extensions', {})
        app.extensions['mqtt'] = self

    def _init_client(self):
        """初始化MQTT客户端"""
        self.client = mqtt.Client()
        self.client.on_connect = self._on_connect
        self.client.on_disconnect = self._on_disconnect
        self.client.on_message = self._on_message
        self.client.on_subscribe = self._on_subscribe
        self.client.on_unsubscribe = self._on_unsubscribe

        # 设置遗嘱消息
        self._setup_lwt()

    def _setup_lwt(self):
        """设置遗嘱消息"""
        lwt_topic = self.topics['backend_status']
        lwt_message = json.dumps({
            "status": "offline",
            "timestamp": int(datetime.now().timestamp()),
            "message": "MQTT服务离线"
        })

        self.client.will_set(
            topic=lwt_topic,
            payload=lwt_message,
            qos=1,
            retain=True
        )

    def _start_heartbeat(self):
        """启动心跳发布"""
        def send_heartbeat():
            last_heartbeat = 0
            while self.connected and self.app:
                try:
                    current_time = time.time()
                    # 避免过于频繁的心跳
                    if current_time - last_heartbeat < 25:  # 至少间隔25秒
                        time.sleep(1)
                        continue

                    heartbeat_data = {
                        "status": "healthy",
                        "timestamp": int(datetime.now().timestamp()),
                        "uptime": self._get_uptime(),
                    }

                    # 检查连接状态再发送
                    if self.client.is_connected():
                        self.publish(self.topics['backend_health'], heartbeat_data)
                        last_heartbeat = current_time
                    else:
                        app_logger.warning("心跳发送跳过 - MQTT未连接")

                    time.sleep(30)  # 每30秒发送一次心跳

                except Exception as e:
                    if self.app:
                        with self.app.app_context():
                            app_logger.error(f"心跳发布失败: {e}")
                    # 心跳异常时不break，继续尝试
                    time.sleep(5)

        heartbeat_thread = threading.Thread(target=send_heartbeat, daemon=True)
        heartbeat_thread.start()

    def _publish_status(self, status, message=""):
        """发布系统状态"""
        status_data = {
            "status": status,
            "message": message,
            "timestamp": int(datetime.now().timestamp()),
            "uptime": self._get_uptime()
        }
        self.publish(self.topics['backend_status'], status_data, retain=True)

    def _get_uptime(self):
        """获取服务运行时间"""
        return int(time.time() - getattr(self, '_start_time', time.time()))


    def _start_connection(self):
        """启动MQTT连接（异步）"""
        def connect_with_retry():
            max_retries = 5
            retry_count = 0

            while retry_count < max_retries and self.app:
                try:
                    # 如果已经连接，先断开
                    if self.client.is_connected():
                        self.client.disconnect()
                        time.sleep(1)

                    self.client.connect(
                        host=self.config['host'],
                        port=self.config['port'],
                        keepalive=self.config['keepalive']
                    )

                    # 启动网络循环
                    self.client.loop_start()

                    with self.app.app_context():
                        app_logger.info(f"MQTT服务初始化完成 - {self.config['host']}:{self.config['port']}")

                    return

                except Exception as e:
                    retry_count += 1
                    if self.app:
                        with self.app.app_context():
                            app_logger.warning(f"⚠MQTT连接失败({retry_count}/{max_retries}): {str(e)}")

                    if retry_count < max_retries:
                        # 指数退避重连
                        wait_time = min(5 * (2 ** retry_count), 30)  # 5, 10, 20, 30, 30秒
                        time.sleep(wait_time)

            if self.app and retry_count >= max_retries:
                with self.app.app_context():
                    app_logger.error("MQTT连接失败，达到最大重试次数")

        # 在新线程中启动连接
        connection_thread = threading.Thread(target=connect_with_retry, daemon=True)
        connection_thread.start()

    def _on_connect(self, client, userdata, flags, rc):
        """连接成功回调"""
        if rc == 0:
            # 避免重复连接日志
            if not self.connected:
                self.connected = True
                if self.app:
                    with self.app.app_context():
                        app_logger.info("MQTT连接成功")

                        # 启动心跳发布
                        self._start_heartbeat()

                        # 发布上线状态
                        self._publish_status("online", "Flask后端服务已启动")

                        # 初始化用户MQTT管理器
                        from App.Mqtt.user_mqtt_manager import user_mqtt_manager
                        user_mqtt_manager.set_mqtt_client(self)

                        # 设置全局消息回调
                        client.on_message = self._on_message
            else:
                # 已经连接，避免重复日志
                if self.app:
                    with self.app.app_context():
                        app_logger.debug("MQTT已连接，跳过重复处理")
        else:
            self.connected = False
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"MQTT连接失败，错误码: {rc}")

    def _on_disconnect(self, client, userdata, rc):
        """断开连接回调"""
        was_connected = self.connected
        self.connected = False
        if self.app:
            with self.app.app_context():
                if rc == 0:
                    app_logger.info("MQTT正常断开连接")
                else:
                    # 提供详细的错误码说明
                    error_desc = {
                        1: "协议版本不匹配",
                        2: "客户端标识符被拒绝",
                        3: "服务器不可用",
                        4: "用户名或密码错误",
                        5: "未授权",
                        6: "服务器不可用",
                        7: "服务器错误"
                    }
                    desc = error_desc.get(rc, "未知错误")
                    app_logger.warning(f"⚠MQTT异常断开连接，错误码: {rc} ({desc})")

                    # 只在首次断开时记录
                    if was_connected:
                        app_logger.warning("MQTT连接状态从已连接变为断开")

    def _on_message(self, client, userdata, msg):
        """收到消息回调（支持主题专属回调）"""
        try:
            payload = msg.payload.decode('utf-8')
            topic = msg.topic

            if self.app:
                with self.app.app_context():
                    # 优先使用主题专属回调
                    if topic in self.topic_callbacks:
                        callback = self.topic_callbacks[topic]
                        callback(client, userdata, msg)
                    else:
                        # 回退到通用处理（系统主题等）
                        self._handle_hardware_message(topic, payload)

        except Exception as e:
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"MQTT消息处理错误: {str(e)}")

    def _handle_hardware_message(self, topic, payload):
        """处理硬件协议消息"""
        try:
            parts = topic.split('/')

            # 处理绑定阶段消息
            if len(parts) >= 4 and parts[0] == 'device' and parts[1] == 'bind' and parts[3] == 'up':
                bind_code = parts[2]
                self._handle_bind_message(bind_code, payload)
                return

            # 处理已绑定设备消息
            if len(parts) >= 3 and parts[0] == 'device':
                device_sn = parts[1]
                message_type = '/'.join(parts[2:])
                self._handle_device_message(device_sn, message_type, payload)

        except Exception as e:
            app_logger.error(f"处理硬件消息失败: {e}")

    def _handle_bind_message(self, bind_code, payload):
        """处理设备绑定消息"""
        try:
            app_logger.info(f"🔗 收到设备绑定消息 - 绑定码: {bind_code}, payload: {payload}")

            bind_info = HardwareProtocol.parse_bind_info(payload)
            if not bind_info:
                app_logger.warning(f"解析绑定信息失败 - 绑定码: {bind_code}")
                return

            device_sn = bind_info['sn']
            mac_address = bind_info['mac']

            app_logger.info(f"🔗 解析绑定信息成功 - 绑定码: {bind_code}, 设备SN: {device_sn}, MAC: {mac_address}")

            # 处理设备绑定
            success = self.device_service.handle_device_binding(bind_code, device_sn, mac_address)

            # 发送绑定响应
            response_topic = HardwareProtocol.get_topic('bind_down', bind_code=bind_code)
            response_message = HardwareProtocol.build_bind_response(success, "绑定成功" if success else "绑定失败")

            self.publish(response_topic, response_message)

            if success:
                app_logger.info(f"✅ 设备绑定完成 - SN: {device_sn}, 绑定码: {bind_code}, 数据库更新成功")
            else:
                app_logger.warning(f"⚠️ 设备绑定失败 - SN: {device_sn}, 绑定码: {bind_code}")

        except Exception as e:
            app_logger.error(f"处理绑定消息失败: {e}")

    def _handle_device_message(self, device_sn, message_type, payload):
        """处理设备消息"""
        try:
            from flask import current_app
            with current_app.app_context():
                app_logger.info(f"📨 收到设备消息 - SN: {device_sn}, 类型: {message_type}, payload: {payload}")

                device = Device.query.filter_by(device_sn=device_sn).first()
                if not device:
                    app_logger.warning(f"设备不存在: {device_sn}")
                    return

                # 更新在线状态
                device.status = 1
                device.last_online = datetime.now()
                device.offline_reason = None  # 清除离线原因
                print(f'收到消息-设备SN: {device_sn}消息类型: {message_type}')

                # 根据消息类型处理
                if message_type == 'light/state':
                    self._update_light_state(device, payload)
                elif message_type == 'screen/state':
                    self._update_screen_state(device, payload)
                elif message_type == 'sensor/data':
                    self._update_sensor_data(device, payload)
                elif message_type == 'device/heartbeat':
                    self._heartbeat_update(device, payload)
                elif message_type == 'all/data/report':
                    self._update_all_data(device, payload)
                else:
                    app_logger.warning(f"⚠️ 未知消息类型: {message_type}")

        except Exception as e:
            app_logger.error(f"处理设备消息失败: {e}")
            try:
                from flask import current_app
                with current_app.app_context():
                    db.session.rollback()
            except Exception as rollback_error:
                pass
                # app_logger.error(f"回滚会话失败: {rollback_error}")
            # 解析心跳数据
            if isinstance(payload, str):
                heartbeat_data = json.loads(payload)
            elif isinstance(payload, dict):
                heartbeat_data = payload
            else:
                app_logger.warning(f"不支持的payload类型: {type(payload)}")
                return

            # 验证心跳时间戳格式
            device_timestamp = heartbeat_data.get('timestamp', 0)

            # 检测设备发送的是相对时间戳（设备运行时长）还是Unix时间戳
            if device_timestamp < 86400:
                app_logger.debug(f"📊 相对时间戳心跳 - 设备: {device.device_sn}, 运行时长: {device_timestamp}秒")
            else:
                # Unix时间戳 - 验证时间偏差
                current_timestamp = int(time.time())
                time_diff = abs(current_timestamp - device_timestamp)
                if time_diff > 300:  # 5分钟偏差限制
                    app_logger.warning(f"⚠️ Unix时间戳异常 - 设备: {device.device_sn}, "
                                     f"设备时间: {device_timestamp}, 当前时间: {current_timestamp}, "
                                     f"偏差: {time_diff}秒")
                    return

            # 保存历史数据
            self._save_device_data(device.device_sn, 'heartbeat', {
                'rssi': heartbeat_data.get('rssi', 0),
                'battery': heartbeat_data.get('battery', 0),
                'uptime': heartbeat_data.get('uptime', 0),
                'version': heartbeat_data.get('version', 'unknown'),
                'device_timestamp': device_timestamp,
                'timestamp_type': 'relative' if device_timestamp < 86400 else 'unix',
                'server_time': datetime.now().isoformat()
            })

            # 关键修复：统一设备状态更新逻辑
            from flask import current_app
            with current_app.app_context():
                # 记录之前的状态用于判断
                was_offline = device.status == 0

                # 更新设备状态字段
                device.status = 1  # 明确设置为在线状态
                device.last_online = datetime.now()
                device.offline_reason = None  # 清除离线原因

            # 提交数据库事务
            db.session.commit()

            # 控制台输出
            uptime_seconds = heartbeat_data.get('uptime', 0)
            uptime_str = f"{uptime_seconds//3600}h{(uptime_seconds%3600)//60}m{uptime_seconds%60}s" if uptime_seconds > 0 else "0s"

            if was_offline:
                print(f"🟢 [设备上线] 用户ID: {device.user_id} | 设备: {device.device_name} ({device.device_sn}) | 时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
                print(f"   📊 信号强度: {heartbeat_data.get('rssi', 0)}dBm | 电池电量: {heartbeat_data.get('battery', 0)}% | 运行时长: {uptime_str}")
                self._notify_device_online(device, heartbeat_data)
            else:
                print(f"💓 [心跳正常] 用户ID: {device.user_id} | 设备: {device.device_name} ({device.device_sn}) | 信号: {heartbeat_data.get('rssi', 0)}dBm | 电量: {heartbeat_data.get('battery', 0)}% | 运行: {uptime_str}")

            # WebSocket推送设备数据 - 使用优化的异步执行器
            try:
                from App.Services.optimized_websocket_service import push_to_user
                from App.Utils.optimized_async_executor import run_async_fire_and_forget
                device_data = {
                    "device_sn": device.device_sn,
                    "device_name": device.device_name,
                    "status": device.status,
                    "rssi": heartbeat_data.get('rssi', 0),
                    "battery": heartbeat_data.get('battery', 0),
                    "uptime": heartbeat_data.get('uptime', 0),
                    "last_seen": device.last_seen_at.isoformat() if device.last_seen_at else None
                }
                # 使用优化的异步执行器推送，带300ms超时
                run_async_fire_and_forget(
                    push_to_user,  # 函数引用
                    device.device_sn,  # 参数1
                    "device_heartbeat",  # 参数2
                    device_data,  # 参数3
                    timeout=0.3,
                    description=f"mqtt_heartbeat_{device.device_sn}"
                )
                app_logger.debug(f"心跳数据推送已提交队列 - SN: {device.device_sn}")
            except Exception as e:
                app_logger.error(f"WebSocket推送失败: {e}")

            app_logger.info(f"✅ 心跳信息更新完成 - SN: {device.device_sn}, 状态: {device.status}, RSSI: {heartbeat_data.get('rssi', 0)}dBm, 电池: {heartbeat_data.get('battery', 0)}%, 数据库更新成功")

        except Exception as e:
            app_logger.error(f"更新心跳信息失败: {e}")
            app_logger.error(f"错误详情 - 设备: {device.device_sn}, payload类型: {type(payload)}, payload内容: {payload}")
            try:
                from flask import current_app
                with current_app.app_context():
                    db.session.rollback()
            except Exception as rollback_error:
                pass
                # app_logger.error(f"回滚会话失败: {rollback_error}")

    def _update_all_data(self, device, payload):
        """更新所有数据"""
        try:
            app_logger.info(f"📊 收到全量数据消息 - 设备: {device.device_sn}, payload: {payload}")

            # 解析全量数据
            if isinstance(payload, str):
                all_data = json.loads(payload)
            elif isinstance(payload, dict):
                all_data = payload
            else:
                app_logger.warning(f"不支持的payload类型: {type(payload)}")
                return

            # 分别处理各个数据类型
            if 'light' in all_data:
                self._update_light_state(device, all_data['light'])
            if 'screen' in all_data:
                self._update_screen_state(device, all_data['screen'])
            if 'sensors' in all_data:
                self._update_sensor_data(device, all_data['sensors'])
            if 'heartbeat' in all_data:
                self._heartbeat_update(device, all_data['heartbeat'])

            app_logger.info(f"✅ 全量数据更新完成 - SN: {device.device_sn}, 数据库更新成功")

        except Exception as e:
            app_logger.error(f"更新全量数据失败: {e}")
            app_logger.error(f"错误详情 - 设备: {device.device_sn}, payload类型: {type(payload)}, payload内容: {payload}")
            try:
                from flask import current_app
                with current_app.app_context():
                    db.session.rollback()
            except Exception as rollback_error:
                pass
                # app_logger.error(f"回滚会话失败: {rollback_error}")

    def _save_device_data(self, device_sn, data_type, data):
        """保存设备数据到历史记录"""
        try:
            # 确保在应用上下文中保存设备数据
            if self.app:
                with self.app.app_context():
                    from App.models import DeviceData
                    from App.exts import db

                    device_data = DeviceData(
                        device_sn=device_sn,
                        data_type=data_type,
                        data_value=json.dumps(data),
                        created_at=datetime.now()
                    )

                    db.session.add(device_data)
                    db.session.commit()
            else:
                from flask import current_app
                with current_app.app_context():
                    from App.models import DeviceData
                    from App.exts import db

                    device_data = DeviceData(
                        device_sn=device_sn,
                        data_type=data_type,
                        data_value=json.dumps(data),
                        created_at=datetime.now()
                    )

                    db.session.add(device_data)
                    db.session.commit()

        except Exception as e:
            app_logger.error(f"保存设备数据失败: {e}")
            try:
                from flask import current_app
                with current_app.app_context():
                    db.session.rollback()
            except Exception as rollback_error:
                pass
                # app_logger.error(f"回滚会话失败: {rollback_error}")

    def _notify_device_online(self, device, heartbeat_data):
        """发送设备上线通知 - 通过WebSocket推送"""
        try:
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget
            device_data = {
                "device_sn": device.device_sn,
                "device_name": device.device_name,
                "status": device.status,
                "rssi": heartbeat_data.get('rssi', 0),
                "battery": heartbeat_data.get('battery', 0),
                "uptime": heartbeat_data.get('uptime', 0),
                "last_seen": device.last_seen_at.isoformat() if device.last_seen_at else None,
                "event": "device_online"
            }
            
            # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
            push_to_user(device.device_sn, "device_online", device_data, use_batch=False)
            
            app_logger.info(f"📱 设备上线通知已提交推送队列 - SN: {device.device_sn}, 用户ID: {device.user_id}")
        except Exception as e:
            app_logger.error(f"设备上线通知推送失败: {e}")

    def _heartbeat_update(self, topic, payload, time_diff=None):
        """处理心跳消息 - 超低延迟优化版"""
        try:
            import time
            start_time = time.time()
            
            # 解析设备SN
            topic_parts = topic.split("/")
            if len(topic_parts) < 3:
                return

            device_sn = topic_parts[1]  # 设备SN在第二个位置

            # 快速解析心跳数据（优化版本）
            heartbeat_data = {}
            if isinstance(payload, dict):
                heartbeat_data = payload
            elif isinstance(payload, str):
                # 优化：先快速检查是否可能是JSON
                if payload.startswith('{') and payload.endswith('}'):
                    try:
                        heartbeat_data = json.loads(payload)
                    except json.JSONDecodeError:
                        app_logger.error(f"无效的心跳JSON: {payload}")
                        return
                else:
                    # 如果不是JSON，尝试作为时间戳处理
                    try:
                        timestamp = float(payload)
                        heartbeat_data = {"timestamp": timestamp}
                    except ValueError:
                        app_logger.error(f"无效的心跳数据: {payload}")
                        return

            # 时间处理优化：减少时间转换操作
            # 直接使用当前服务器时间，避免复杂的时间偏差计算
            server_time = datetime.now()
            heartbeat_time = server_time
            
            # 快速提取关键信息，避免不必要的处理
            rssi = heartbeat_data.get('rssi', 0)
            battery = heartbeat_data.get('battery', 0)
            uptime = heartbeat_data.get('uptime', 0)

            # 使用设备状态监控器快速检查设备状态（避免数据库查询）
            from App.Services.device_status_monitor import device_status_monitor
            is_online = device_status_monitor.is_device_online(device_sn)
            
            # 状态变化检查
            status_changed = False
            if not is_online:
                # 设备从离线变为在线，需要更新数据库
                device = Device.query.filter_by(device_sn=device_sn).first()
                if device:
                    device.status = 1
                    device.last_online = heartbeat_time
                    device.last_seen_at = server_time
                    device.offline_reason = None
                    status_changed = True
                    
                    try:
                        db.session.commit()
                        app_logger.info(f"设备 {device_sn} 从离线状态恢复在线")
                        
                        # 同步到设备状态监控器
                        device_status_monitor.sync_device_status_to_cache(device_sn, True, heartbeat_time)
                        
                        # 发送上线通知（只在状态变化时）
                        self._notify_device_online(device, heartbeat_data)
                    except Exception as e:
                        db.session.rollback()
                        app_logger.error(f"更新设备状态失败: {e}")

            # 优先使用内存管理器更新时间戳，避免不必要的数据库操作
            from App.Services.device_last_seen_manager import device_last_seen_manager
            device_last_seen_manager.update_device_time(device_sn, heartbeat_time)
            
            # 更新设备状态缓存（避免频繁查询数据库）
            device_status_monitor.update_heartbeat_data(
                device_sn, 
                {"rssi": rssi, "battery": battery, "uptime": uptime}
            )

            # 批量保存心跳历史数据（采样率降低，每3次心跳保存一次）
            if int(time.time()) % 3 == 0:  # 每3秒保存一次（大约每3次心跳）
                self._save_device_data(device_sn, 'heartbeat', {
                    'timestamp': heartbeat_time.isoformat(),
                    'rssi': rssi,
                    'battery': battery,
                    'uptime': uptime,
                    'memory_update': True,
                    'status_changed': status_changed
                })

            # WebSocket推送实时更新 - 使用统一格式
            self._push_realtime_update(device_sn, {
                'type': 'heartbeat',
                'last_online': int(heartbeat_time.timestamp()),
                'status': 1,
                'source': 'memory',  # 标记来源
                'status_changed': status_changed  # 标记状态变化
            })

            # 融合两个版本的日志输出
            # status_info = "状态变化" if status_changed else "内存更新"
            # print(f"💓 心跳处理完成: 设备 {device_sn} | 时间: {heartbeat_time.strftime('%H:%M:%S')} | {status_info}")

        except Exception as e:
            db.session.rollback()
            app_logger.error(f"处理心跳消息失败: {e}")
            print(f"❌ 心跳处理失败: {e}")

    def control_light(self, device_sn, light_state, mode=None, brightness=None):
        """控制灯光"""
        try:
            topic = HardwareProtocol.get_topic('light_control', device_sn=device_sn)
            message = HardwareProtocol.build_light_control_command(light_state, mode, brightness)
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"控制灯光失败: {e}")
            return False

    def control_screen(self, device_sn, brightness=None, dim_time=None, off_time=None):
        """控制屏幕"""
        try:
            topic = HardwareProtocol.get_topic('screen_control', device_sn=device_sn)
            message = HardwareProtocol.build_screen_control_command(brightness, dim_time, off_time)
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"控制屏幕失败: {e}")
            return False

    def request_light_status(self, device_sn):
        """请求灯光状态"""
        try:
            topic = HardwareProtocol.get_topic('light_update', device_sn=device_sn)
            message = HardwareProtocol.build_simple_request('light_status')
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"请求灯光状态失败: {e}")
            return False

    def request_sensor_data(self, device_sn):
        """请求传感器数据"""
        try:
            topic = HardwareProtocol.get_topic('sensor_update', device_sn=device_sn)
            message = HardwareProtocol.build_simple_request('sensor_data')
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"请求传感器数据失败: {e}")
            return False

    def request_all_data(self, device_sn):
        """请求全量数据"""
        try:
            topic = HardwareProtocol.get_topic('all_data_update', device_sn=device_sn)
            message = HardwareProtocol.build_simple_request('all_data')
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"请求全量数据失败: {e}")
            return False

    def unbind_device(self, device_sn):
        """解绑设备"""
        try:
            topic = HardwareProtocol.get_topic('device_unbind', device_sn=device_sn)
            message = HardwareProtocol.build_unbind_command()
            return self.publish(topic, message)
        except Exception as e:
            app_logger.error(f"解绑设备失败: {e}")
            return False

    # 回调函数
    def _on_publish(self, client, userdata, mid):
        """消息发布成功回调"""
        if self.app:
            with self.app.app_context():
                app_logger.debug(f"MQTT消息发布成功 - MID: {mid}")

    def _on_subscribe(self, client, userdata, mid, granted_qos):
        """订阅成功回调"""
        if self.app:
            with self.app.app_context():
                # 修复：granted_qos可能是列表/元组，需要正确处理
                qos_display = granted_qos
                if isinstance(granted_qos, (list, tuple)):
                    qos_display = list(granted_qos)
                app_logger.debug(f"MQTT订阅成功 - MID: {mid}, QoS: {qos_display}")

    def _on_unsubscribe(self, client, userdata, mid):
        """取消订阅回调"""
        if self.app:
            with self.app.app_context():
                app_logger.debug(f"MQTT取消订阅成功 - MID: {mid}")

    # 基础功能
    def publish(self, topic, payload, qos=1, retain=False):
        """发布消息"""
        if not self.client or not self.connected:
            if self.app:
                with self.app.app_context():
                    app_logger.error("MQTT未连接，无法发布消息")
            return False

        try:
            if isinstance(payload, dict):
                payload = json.dumps(payload)

            result = self.client.publish(topic, payload, qos=qos, retain=retain)
            return result.rc == mqtt.MQTT_ERR_SUCCESS

        except Exception as e:
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"MQTT发布消息失败: {str(e)}")
            return False

    def subscribe_with_callback(self, topics, user_id, callback=None):
        """为主题订阅设置专属回调函数"""
        if not self.client or not self.connected:
            return False

        try:
            # 订阅主题
            result, mid = self.client.subscribe([(topic, 1) for topic in topics])
            if result != mqtt.MQTT_ERR_SUCCESS:
                return False

            # 为每个主题注册专属回调
            for topic in topics:
                self.topic_callbacks[topic] = callback or self._create_user_topic_callback(topic, user_id)
                self.user_topic_map[topic] = user_id

            return True

        except Exception as e:
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"主题订阅失败: {e}")
            return False

    def unsubscribe_topics(self, topics):
        """取消订阅主题"""
        if not self.client or not self.connected:
            return False

        try:
            result, mid = self.client.unsubscribe(topics)
            if result == mqtt.MQTT_ERR_SUCCESS:
                # 清理回调映射
                for topic in topics:
                    self.topic_callbacks.pop(topic, None)
                    self.user_topic_map.pop(topic, None)
                return True
            return False

        except Exception as e:
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"取消订阅失败: {e}")
            return False

    def _create_user_topic_callback(self, topic, user_id):
        """为用户主题创建专属回调函数"""
        def user_topic_callback(client, userdata, msg):
            try:
                if self.app:
                    with self.app.app_context():
                        # 验证主题归属
                        if msg.topic not in self.user_topic_map:
                            return

                        topic_user_id = self.user_topic_map[msg.topic]
                        if topic_user_id != user_id:
                            return

                        # 处理消息
                        payload = json.loads(msg.payload.decode())
                        self._handle_user_device_message(msg.topic, payload, user_id)

            except Exception as e:
                if self.app:
                    with self.app.app_context():
                        app_logger.error(f"用户主题消息处理失败: {e}")

        return user_topic_callback

    def _push_realtime_update(self, device_sn, update_data):
        """统一实时推送方法 - 超低延迟优化版"""
        try:
            import time
            start_time = time.time()
            
            from App.models import Device
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget
            
            # 快速检查设备是否在线（从缓存获取，避免数据库查询）
            from App.Services.device_status_monitor import device_status_monitor
            if not device_status_monitor.is_device_online(device_sn):
                return  # 设备不在线，跳过推送
            
            # 获取设备信息（优化版本：使用设备服务缓存）
            device = Device.query.filter_by(device_sn=device_sn).with_entities(
                Device.device_sn, Device.device_name, Device.user_id
            ).first()
            
            if device and device.user_id:
                # 优化推送数据格式：减少嵌套层级，使用简洁键名
                now_ms = int(time.time() * 1000)
                
                # 根据消息类型优化数据结构
                if update_data.get('type') == 'heartbeat':
                    # 心跳消息简化推送
                    push_data = {
                        "t": "heartbeat",  # type -> t
                        "d": {
                            "s": 1,  # status -> s
                            "ts": now_ms,
                            "o": update_data.get('status_changed', False)  # online event -> o
                        },
                        "sn": device_sn,
                        "ts": now_ms
                    }
                elif update_data.get('type') == 'light_state' or \
                     update_data.get('type') == 'screen_state' or \
                     update_data.get('type') == 'sensor_data':
                    # 数据消息优化推送
                    push_data = {
                        "t": update_data.get('type'),
                        "d": update_data.get(update_data.get('type').split('_')[0], update_data),
                        "sn": device_sn,
                        "ts": now_ms
                    }
                else:
                    # 通用消息格式
                    push_data = {
                        "t": "update",
                        "d": update_data,
                        "sn": device_sn,
                        "ts": now_ms
                    }

                # push_to_user()
                # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
                push_to_user(device.device_sn, update_data.get('type', 'update'), push_data, use_batch=False)
                
                # 快速性能记录（仅在调试模式或采样时）
                if app_logger.isEnabledFor(logging.DEBUG) or int(time.time()) % 100 == 0:
                    processing_time = (time.time() - start_time) * 1000
                    app_logger.debug(f"⚡ 推送优化 - 设备: {device_sn}, 类型: {update_data.get('type')}, 耗时: {processing_time:.2f}ms")
                
        except Exception as e:
            app_logger.error(f"实时数据推送失败: {e}")

    def _update_light_state(self, device, light_data):
        """更新灯光状态并推送"""
        try:
            # 更新数据库
            device.light_switch = 1 if light_data.get('isOn') else 0
            device.light_brightness = light_data.get('brightnessPercent', 75)
            device.light_mode = str(light_data.get('mode', 2))
            device.last_control_time = datetime.now()

            # 保存历史数据
            self._save_device_data(device.device_sn, 'light', light_data)

            # 实时推送 - 使用统一格式
            self._push_realtime_update(device.device_sn, {
                'type': 'light_state',
                'light': light_data,
                'ts': int(datetime.now().timestamp())
            })

        except Exception as e:
            app_logger.error(f"更新灯光状态失败: {e}")

    def _update_screen_state(self, device, screen_data):
        """更新屏幕状态并推送"""
        try:
            # 更新数据库
            device.screen_brightness = screen_data.get('brightness', 80)
            device.screen_active = 1 if screen_data.get('is_active') else 0
            device.screen_dim_time = screen_data.get('dim_time_s', 60)
            device.screen_off_time = screen_data.get('off_time_s', 120)
            device.last_control_time = datetime.now()

            # 保存历史数据
            self._save_device_data(device.device_sn, 'screen', screen_data)

            # 实时推送 - 使用统一格式
            self._push_realtime_update(device.device_sn, {
                'type': 'screen_state',
                'screen': screen_data,
                'ts': int(datetime.now().timestamp())
            })

        except Exception as e:
            app_logger.error(f"更新屏幕状态失败: {e}")

    def _update_sensor_data(self, device, sensor_data):
        """更新传感器数据并推送"""
        try:
            # 更新数据库
            device.latest_temp = sensor_data.get('temperature', 0.0)
            device.latest_humidity = sensor_data.get('humidity', 0.0)
            device.latest_light = sensor_data.get('light_level', 0.0)
            device.last_data_time = datetime.now()

            # 保存历史数据
            self._save_device_data(device.device_sn, 'sensor', sensor_data)

            # 实时推送 - 使用统一格式
            self._push_realtime_update(device.device_sn, {
                'type': 'sensor_data',
                'sensors': sensor_data,
                'ts': int(datetime.now().timestamp())
            })

        except Exception as e:
            app_logger.error(f"更新传感器数据失败: {e}")

    def _handle_user_device_message(self, topic, payload, user_id):
        """处理用户专属设备消息 - 修复应用上下文问题"""
        try:
            from App.models import Device
            from App.exts import db
            import json

            # 调试输出
            app_logger.info(f"收到设备消息 - 主题: {topic}, 用户ID: {user_id}, 原始数据: {payload}")

            # 解析设备SN和消息类型
            parts = topic.split('/')
            if len(parts) < 3:
                return

            device_sn = parts[1]
            message_type = '/'.join(parts[2:])

            # 验证设备是否属于该用户
            device = Device.query.filter_by(device_sn=device_sn).first()
            if not device or device.user_id != user_id:
                app_logger.warning(f"⚠️ 设备验证失败 - SN: {device_sn}, 用户ID: {user_id}, 设备用户ID: {device.user_id if device else 'None'}")
                return

            # 确保payload是字典格式
            if isinstance(payload, str):
                try:
                    payload = json.loads(payload)
                except json.JSONDecodeError:
                    app_logger.error(f"❌ 无效的消息格式: {payload}")
                    return
            elif not isinstance(payload, dict):
                app_logger.error(f"❌ 无效的消息格式: {type(payload)}")
                return

            # app_logger.info(f"✅ 处理设备消息 - 类型: {message_type}, 数据: {payload}")

            # 根据消息类型处理
            if message_type == 'light/state':
                self._update_light_state(device, payload)
            elif message_type == 'screen/state':
                self._update_screen_state(device, payload)
            elif message_type == 'sensor/data':
                self._update_sensor_data(device, payload)
            elif message_type == 'device/heartbeat':
                self._heartbeat_update(topic, payload)
            elif message_type == 'all/data/report':
                self._update_all_data(device, payload)
            else:
                app_logger.warning(f"⚠️ 未知消息类型: {message_type}")

        except Exception as e:
            app_logger.error(f"用户设备消息处理失败: {e}")
            app_logger.error(f"错误详情 - 主题: {topic}, 数据类型: {type(payload)}, 内容: {payload}")

    def subscribe(self, topics, qos=1):
        """订阅主题"""
        if not self.client or not self.connected:
            return False

        try:
            if isinstance(topics, str):
                topics = [(topics, qos)]
            elif isinstance(topics, list):
                topics = [(t, qos) if isinstance(t, str) else t for t in topics]

            result, mid = self.client.subscribe(topics)
            return result == mqtt.MQTT_ERR_SUCCESS

        except Exception as e:
            if self.app:
                with self.app.app_context():
                    app_logger.error(f"MQTT订阅失败: {str(e)}")
            return False

    def is_connected(self):
        """检查MQTT连接状态"""
        return self.client is not None and self.connected


# 创建全局实例
mqtt_service = MqttService()