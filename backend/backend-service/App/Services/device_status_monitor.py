"""
设备状态监控服务
实现设备离线状态自动检测和更新
"""
import threading
import time
import asyncio
import logging
from datetime import datetime, timedelta
from typing import List, Dict
import concurrent.futures

from App.models import Device
from App.exts import db
from App.Services.mqtt_service import mqtt_service
from App.Services.optimized_websocket_service import push_to_user

logger = logging.getLogger(__name__)
logger.disabled = True


class DeviceStatusMonitor:
    """设备状态监控器 - 支持按用户隔离"""

    def __init__(self):
        """优化版本：缩短离线判定时间，使用内存缓存"""
        self.heartbeat_timeout = 20  # 心跳超时时间（秒）
        self.check_interval = 10   # 检查间隔（秒）- 从20秒缩短到10秒
        self.initial_delay = 10  # 首次启动延迟（秒）- 从30秒缩短到10秒
        self.new_device_protection = 120  # 新设备保护期（秒）- 从5分钟缩短到2分钟
        self.user_monitors = {}  # {user_id: {'is_running': bool, 'thread': Thread, 'start_time': datetime}}
        self.lock = threading.Lock()
        
        # 添加设备在线状态缓存，用于快速检查
        self.device_status_cache = {}  # {device_sn: {'status': int, 'last_update': datetime}}

        # 创建线程池用于处理WebSocket推送，避免频繁创建线程
        self.executor = concurrent.futures.ThreadPoolExecutor(max_workers=4)
        # 为异步操作创建一个专用的事件循环
        self._loop = None
        self._loop_thread = None
        self._init_async_loop()
        
    def is_device_online(self, device_sn):
        """快速检查设备是否在线
        
        Args:
            device_sn: 设备序列号
            
        Returns:
            bool: 设备是否在线
        """
        try:
            from App.models import Device
            
            # 先检查缓存
            if device_sn in self.device_status_cache:
                cache_data = self.device_status_cache[device_sn]
                # 缓存有效期10秒
                if (datetime.now() - cache_data['last_update']).total_seconds() < 10:
                    return cache_data['status'] == 1
            
            # 缓存失效或不存在，查询数据库
            device = Device.query.filter_by(device_sn=device_sn).with_entities(Device.status).first()
            
            if device:
                # 更新缓存
                self.device_status_cache[device_sn] = {
                    'status': device.status,
                    'last_update': datetime.now()
                }
                return device.status == 1
            
            return False
        except Exception as e:
            logger.error(f"检查设备在线状态失败: {e}")
            return False
    
    def update_heartbeat_data(self, device_sn: str, heartbeat_data: dict):
        """更新设备心跳数据"""
        try:
            import logging
            # 确保设备状态缓存存在
            if device_sn not in self.device_status_cache:
                self.device_status_cache[device_sn] = {
                    'online': True,
                    'timestamp': datetime.now()
                }
            else:
                # 更新缓存时间戳
                self.device_status_cache[device_sn]['timestamp'] = datetime.now()
                
            # 存储心跳数据
            self.device_status_cache[device_sn]['heartbeat_data'] = {
                'rssi': heartbeat_data.get('rssi', 0),
                'battery': heartbeat_data.get('battery', 0),
                'uptime': heartbeat_data.get('uptime', 0),
                'last_updated': datetime.now().isoformat()
            }
            
            # 记录心跳更新（调试级别）
            if logger.isEnabledFor(logging.DEBUG):
                logger.debug(f"❤️ 心跳更新 - 设备: {device_sn}, RSSI: {heartbeat_data.get('rssi')}, 电池: {heartbeat_data.get('battery')}")
                
        except Exception as e:
            logger.error(f"更新设备心跳数据失败: {device_sn}, 错误: {e}")

    def _init_async_loop(self):
        """初始化异步事件循环"""
        if self._loop is None or self._loop.is_closed():
            self._loop = asyncio.new_event_loop()
            # 在守护线程中运行事件循环
            self._loop_thread = threading.Thread(
                target=self._run_async_loop,
                daemon=True
            )
            self._loop_thread.start()

    def _run_async_loop(self):
        """运行异步事件循环的线程函数"""
        asyncio.set_event_loop(self._loop)
        try:
            self._loop.run_forever()
        finally:
            if not self._loop.is_closed():
                self._loop.close()

    def _run_async_task(self, coro):
        """在共享事件循环中运行异步任务"""
        self._init_async_loop()  # 确保事件循环已初始化
        return asyncio.run_coroutine_threadsafe(coro, self._loop)


    def _check_single_user_devices(self, user_id):
        """检查单个用户的设备状态 - 优化版本"""
        try:
            current_time = datetime.now()
            offline_devices = []

            print(f"🔍 [设备状态检查] 用户ID: {user_id} | 时间: {current_time.strftime('%Y-%m-%d %H:%M:%S')}")

            # 获取应用上下文
            app = self.user_monitors.get(str(user_id), {}).get('app_context')
            if not app:
                logger.error(f"无法获取用户 {user_id} 的应用上下文")
                return

            with app.app_context():
                # 获取用户的所有设备
                devices = Device.query.filter_by(user_id=user_id).all()

                if not devices:
                    print(f"   📱 用户 {user_id} 没有设备")
                    return

                print(f"   📊 用户 {user_id} 共有 {len(devices)} 台设备")

                for device in devices:
                    if not device.last_online:
                        print(f"   ⚠️ 设备 {device.device_sn} 从未在线")
                        continue

                    # 计算离线时间
                    time_diff = (current_time - device.last_online).total_seconds()

                    # print(f"   📱 设备 {device.device_sn} - 状态: {'在线' if device.status == 1 else '离线'}, "
                    #       f"最后在线: {device.last_online.strftime('%H:%M:%S')}, "
                    #       f"离线时长: {int(time_diff)}秒")

                    # 优化：减少缓冲时间，更快检测离线
                    buffer_time = 10  # 从30秒减少到10秒缓冲
                    actual_timeout = self.heartbeat_timeout + buffer_time

                    # 新绑定设备保护期缩短到2分钟
                    if device.bound_at:
                        bind_time_diff = (current_time - device.bound_at).total_seconds()
                        if bind_time_diff < 120:  # 2分钟保护期
                            print(f"   🛡️ 设备 {device.device_sn} 处于新绑定保护期，跳过离线检测")
                            continue

                    # 检查是否需要更新状态
                    if time_diff > actual_timeout and device.status == 1:
                        # 状态需要更新为离线
                        device.status = 0
                        device.offline_reason = f"心跳超时: {int(time_diff)}秒"
                        offline_devices.append({
                            'device_sn': device.device_sn,
                            'device_name': device.device_name,
                            'last_online': device.last_online.isoformat(),
                            'offline_duration': int(time_diff),
                            'offline_reason': device.offline_reason
                        })

                        print(f"🔴 [设备下线] 用户ID: {user_id} | 设备: {device.device_name} ({device.device_sn})")
                        print(f"   ⏰ 离线时间: {current_time.strftime('%Y-%m-%d %H:%M:%S')}")
                        print(f"   📊 离线时长: {int(time_diff)}秒")

                    elif time_diff <= actual_timeout and device.status == 0:
                        # 设备应该在线，但状态未同步（由MQTT处理）
                        print(f"   ✅ 设备 {device.device_sn} 可能已重新上线，等待MQTT确认")

                # 批量提交数据库更新
                if offline_devices:
                    db.session.commit()
                    logger.info(f"用户 {user_id} 本次检查发现 {len(offline_devices)} 台设备离线")

                    # WebSocket通知已移除 - 将在重构后重新实现

        except Exception as e:
            logger.error(f"用户 {user_id} 检查设备状态失败: {e}")
            try:
                db.session.rollback()
            except:
                pass

    def start_monitoring_for_user(self, user_id: str):
        """为特定用户启动设备状态监控"""
        from flask import current_app
        import threading

        user_id_str = str(user_id)

        with self.lock:
            if user_id_str in self.user_monitors and self.user_monitors[user_id_str]['is_running']:
                logger.warning(f"用户 {user_id} 的设备状态监控已在运行中")
                return

            # 检查用户是否有设备
            from App.models import Device
            device_count = Device.query.filter_by(user_id=user_id_str).count()
            if device_count == 0:
                logger.info(f"用户 {user_id} 无设备，跳过监控启动")
                return

            self.user_monitors[user_id_str] = {
                'is_running': True,
                'thread': threading.Thread(
                    target=self._monitor_loop_for_user,
                    args=(user_id_str,),
                    daemon=True,
                    name=f"DeviceStatusMonitor-{user_id_str}"
                ),
                'app_context': current_app._get_current_object()
            }
            self.user_monitors[user_id_str]['thread'].start()
            logger.info(f"用户 {user_id} 的设备状态监控已启动，设备数: {device_count}")

    def stop_monitoring_for_user(self, user_id: str):
        """停止特定用户的设备状态监控"""
        user_id_str = str(user_id)

        with self.lock:
            if user_id_str in self.user_monitors:
                # 设置停止标志
                self.user_monitors[user_id_str]['is_running'] = False

                # 等待外部线程结束（创建内部监控线程的线程）
                if self.user_monitors[user_id_str].get('thread') and self.user_monitors[user_id_str]['thread'].is_alive():
                    self.user_monitors[user_id_str]['thread'].join(timeout=2)

                # 等待内部监控线程结束
                if self.user_monitors[user_id_str].get('monitor_thread') and self.user_monitors[user_id_str]['monitor_thread'].is_alive():
                    self.user_monitors[user_id_str]['monitor_thread'].join(timeout=2)

                # 删除监控信息
                del self.user_monitors[user_id_str]
                logger.info(f"用户 {user_id} 的设备状态监控已停止")

    def stop_all_monitoring(self):
        """停止所有用户的设备状态监控"""
        with self.lock:
            for user_id in list(self.user_monitors.keys()):
                self.stop_monitoring_for_user(user_id)
            logger.info("所有用户的设备状态监控已停止")

    # 已移除recent_updates缓存清理线程

    def get_active_users(self):
        """获取当前正在监控的所有用户ID列表"""
        with self.lock:
            return [user_id for user_id, monitor in self.user_monitors.items()
                   if monitor.get('is_running', False)]

    def get_monitoring_status(self):
        """获取所有用户的监控状态摘要"""
        with self.lock:
            status = {}
            for user_id, monitor in self.user_monitors.items():
                status[user_id] = {
                    'is_running': monitor.get('is_running', False),
                    'has_thread': monitor.get('monitor_thread') is not None,
                    'thread_alive': monitor.get('monitor_thread', {}).get('is_alive', False)
                }
            return status

    def is_monitoring_for_user(self, user_id: str) -> bool:
        """检查指定用户是否正在监控设备状态"""
        user_id_str = str(user_id)
        with self.lock:
            return self.user_monitors.get(user_id_str, {}).get('is_running', False)

    def _monitor_loop(self, user_id):
        """监控循环 - 已废弃，使用 _monitor_loop_for_user"""
        # 该方法已废弃，使用 _monitor_loop_for_user 代替
        self._monitor_loop_for_user(user_id)

    def sync_device_status_to_cache(self, device_sn, status, last_online=None):
        """同步设备状态到MQTT缓存 - 已移除缓存逻辑"""
        # 该方法已废弃，保留空实现以保持接口兼容
        pass

    def _monitor_loop_for_user(self, user_id: str):
        """针对特定用户的监控循环 - 非阻塞版本"""
        import time

        user_id_str = str(user_id)

        # 获取当前应用上下文
        monitor_info = self.user_monitors.get(user_id_str, {})
        app_context = monitor_info.get('app_context')

        if not app_context:
            logger.error(f"用户 {user_id} 无法获取应用上下文")
            return

        # 首次启动延迟 - 给设备时间发送心跳
        print(f"⏳ 用户 {user_id} 设备监控启动，等待 {self.initial_delay} 秒后开始首次检查...")

        # 使用非阻塞的方式执行监控循环
        def _non_blocking_monitor():
            # 首次启动延迟
            time.sleep(self.initial_delay)

            with app_context.app_context():
                while self.user_monitors.get(user_id_str, {}).get('is_running', False):
                    try:
                        self._check_user_device_status(user_id_str)
                        # 检查间隔
                        time.sleep(self.check_interval)
                    except Exception as e:
                        logger.error(f"用户 {user_id} 设备状态监控异常: {e}")
                        time.sleep(5)  # 异常时缩短等待时间

        # 创建单独的线程运行监控循环，避免阻塞主事件循环
        import threading
        monitor_thread = threading.Thread(target=_non_blocking_monitor, daemon=True)
        monitor_thread.start()

        # 更新监控信息，保存线程引用以便后续可以停止
        with self.lock:
            if user_id_str in self.user_monitors:
                self.user_monitors[user_id_str]['monitor_thread'] = monitor_thread

    def _check_user_device_status(self, user_id: str):
        """检查特定用户的设备在线状态 - 优化版本"""
        try:
            # 获取应用上下文
            app = self.user_monitors.get(str(user_id), {}).get('app_context')
            if not app:
                logger.error(f"用户 {user_id} 无法获取应用上下文")
                return

            with app.app_context():
                # 强制刷新所有会话缓存
                db.session.expire_all()

                # 只查询该用户的设备
                devices = Device.query.filter_by(user_id=user_id).all()
                current_time = datetime.now()
                offline_devices = []

                # print(f"🔍 检查用户 {user_id} 的设备状态 - 当前时间: {current_time.strftime('%H:%M:%S')}")

                for device in devices:
                    # 缓存逻辑已移除，不再检查recent_updates

                    # 关键修复：每次循环都重新查询设备，确保获取最新状态
                    fresh_device = Device.query.filter_by(device_sn=device.device_sn).first()
                    if not fresh_device:
                        continue

                    # 使用内存管理器获取最新的设备时间
                    from App.Services.device_last_seen_manager import device_last_seen_manager

                    # 优先使用内存中的时间，回退到数据库
                    last_online_time = device_last_seen_manager.get_device_time(fresh_device.device_sn)
                    if last_online_time is None:
                        last_online_time = fresh_device.last_online

                    if last_online_time:
                        # 计算最后在线时间与当前时间的差值
                        time_diff = (current_time - last_online_time).total_seconds()

                        # 获取内存中的状态
                        memory_status = device_last_seen_manager.get_device_status(fresh_device.device_sn)
                        current_status = memory_status if memory_status is not None else (fresh_device.status == 1)

                        # print(f"   📱 设备 {fresh_device.device_sn} - 状态: {'在线' if current_status else '离线'}, "
                        #       f"最后在线: {last_online_time.strftime('%H:%M:%S') if hasattr(last_online_time, 'strftime') else str(last_online_time)}, "
                        #       f"离线时长: {int(time_diff)}秒")

                        # 关键修复：增加缓冲时间，避免与MQTT处理冲突
                        # 只有当时间差超过超时阈值+缓冲时间才标记离线
                        buffer_time = 15  # 减少到15秒缓冲
                        actual_timeout = self.heartbeat_timeout

                        # 新增：为新绑定设备增加保护期（5分钟），避免立即标记为离线
                        if fresh_device.bound_at:
                            bind_time_diff = (current_time - fresh_device.bound_at).total_seconds()
                            if bind_time_diff < 300:  # 5分钟保护期
                                print(f"   🛡️ 设备 {fresh_device.device_sn} 处于新绑定保护期，跳过离线检测")
                                continue

                        if time_diff > actual_timeout and current_status and fresh_device.status == 1:
                            # 再次确认设备状态，避免竞态条件
                            latest_device = Device.query.filter_by(device_sn=device.device_sn).first()
                            if latest_device and latest_device.status == 1:
                                # 最终确认：检查当前时间差是否仍然超过阈值
                                final_time_diff = (current_time - last_online_time).total_seconds()
                                if final_time_diff > actual_timeout:
                                    latest_device.status = 0  # 标记为离线
                                    latest_device.last_online = last_online_time
                                    latest_device.offline_reason = f"心跳超时: {int(final_time_diff)}秒"

                                    # 同步内存状态
                                    device_last_seen_manager.set_device_offline(latest_device.device_sn)

                                    offline_devices.append({
                                        'device_sn': latest_device.device_sn,
                                        'device_name': latest_device.device_name,
                                        'last_online': last_online_time.isoformat() if hasattr(last_online_time, 'isoformat') else str(last_online_time),
                                        'offline_duration': int(final_time_diff),
                                        'offline_reason': latest_device.offline_reason
                                    })

                                    # 控制台输出详细的设备下线信息
                                    print(f"🔴 [设备下线] 用户ID: {user_id} | 设备: {latest_device.device_name} ({latest_device.device_sn})")
                                    print(f"   ⏰ 离线时间: {current_time.strftime('%Y-%m-%d %H:%M:%S')}")
                                    print(f"   📊 离线时长: {int(final_time_diff)}秒 | 最后在线: {last_online_time.strftime('%Y-%m-%d %H:%M:%S') if hasattr(last_online_time, 'strftime') else str(last_online_time)}")
                                    print(f"   📝 离线原因: {latest_device.offline_reason}")

                                    logger.warning(
                                        f"用户 {user_id} 设备离线检测: {latest_device.device_sn} "
                                        f"({latest_device.device_name}) 已离线 {int(final_time_diff)}秒"
                                    )

                                    # 通过WebSocket通知前端设备离线
                                    self._notify_device_offline(latest_device)
                        elif fresh_device.status == 0 and time_diff <= actual_timeout:
                            # 设备已重新上线，但状态未同步，由MQTT处理
                            print(f"   ✅ 设备 {fresh_device.device_sn} 可能已重新上线，等待MQTT确认")

                if offline_devices:
                    db.session.commit()
                    logger.info(f"用户 {user_id} 本次检查发现 {len(offline_devices)} 台设备离线")

                    # 批量通知WebSocket
                    self._broadcast_offline_event(offline_devices)

        except Exception as e:
            logger.error(f"用户 {user_id} 检查设备状态失败: {e}")
            # 获取应用上下文用于异常处理
            app = self.user_monitors.get(str(user_id), {}).get('app_context')
            if app:
                with app.app_context():
                    db.session.rollback()
            else:
                # 如果没有存储的app上下文，尝试使用current_app
                try:
                    from flask import current_app
                    with current_app.app_context():
                        db.session.rollback()
                except:
                    # 最后的回退方案
                    pass

    def _notify_device_offline(self, device):
        """通知前端设备离线 - WebSocket实时推送（使用高性能异步执行器）"""
        try:
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget

            offline_data = {
                "type": "device_offline",
                "device_sn": device.device_sn,
                "device_name": device.device_name,
                "last_online": device.last_online.isoformat() if device.last_online else None,
                "offline_reason": device.offline_reason,
                "timestamp": datetime.now().isoformat()
            }

            # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
            push_to_user(device.device_sn, "device_offline", offline_data, use_batch=False)
            
            logger.debug(f"设备离线通知已提交推送队列 - 设备: {device.device_sn}")

        except Exception as e:
            logger.error(f"设备离线通知推送失败: {e}")

    def sync_device_status(self, device_sn: str, status: bool, last_online: datetime = None):
        """同步设备状态到数据库 - 修复应用上下文问题"""
        try:
            # 获取应用上下文
            app = None
            for user_id, monitor in self.user_monitors.items():
                app = monitor.get('app_context')
                if app:
                    break

            if not app:
                # 如果没有监控器运行，尝试从全局获取
                from flask import current_app
                if current_app:
                    app = current_app
                else:
                    # 最坏情况下，从应用工厂获取
                    from App import create_app
                    app = create_app()

            with app.app_context():
                device = Device.query.filter_by(device_sn=device_sn).first()
                if device:
                    old_status = device.status
                    device.status = 1 if status else 0

                    if last_online:
                        device.last_online = last_online
                    elif status:  # 如果设备上线，更新最后在线时间
                        device.last_online = datetime.now()

                    # 如果设备从离线变为在线，清除离线原因
                    if old_status == 0 and status == 1:
                        device.offline_reason = None

                    try:
                        db.session.commit()

                        # 同步到内存管理器
                        from App.Services.device_last_seen_manager import device_last_seen_manager
                        if status:
                            device_last_seen_manager.set_device_online(device_sn)
                        else:
                            device_last_seen_manager.set_device_offline(device_sn)

                        # 更新时间戳
                        if last_online:
                            device_last_seen_manager.update_device_time(device_sn, last_online)

                        # WebSocket推送设备状态变更（使用高性能异步执行器）
                        try:
                            from App.Services.optimized_websocket_service import push_to_user
                            from App.Utils.optimized_async_executor import run_async_fire_and_forget

                            status_data = {
                                "type": "device_status_change",
                                "device_sn": device.device_sn,
                                "device_name": device.device_name,
                                "status": device.status,
                                "last_online": device.last_online.isoformat() if device.last_online else None,
                                "event": "device_online" if status else "device_offline",
                                "timestamp": datetime.now().isoformat()
                            }

                            # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
                            push_to_user(device.device_sn, "device_status_change", status_data, use_batch=False)
                            
                            logger.debug(f"设备状态变更通知已提交推送队列 - 设备: {device.device_sn}")

                        except Exception as e:
                            logger.error(f"设备状态变更推送失败: {e}")

                        print(f"✅ 设备状态同步成功: {device_sn} -> {'在线' if status else '离线'}")

                    except Exception as e:
                        db.session.rollback()
                        logger.error(f"同步设备 {device_sn} 状态失败: {e}")
                        raise

        except Exception as e:
            logger.error(f"同步设备 {device_sn} 状态失败: {e}")
            # 确保会话被清理
            try:
                db.session.rollback()
            except:
                pass

    def _broadcast_offline_event(self, offline_devices: List[Dict]):
        """广播设备离线事件 - WebSocket实时推送（使用高性能异步执行器）"""
        try:
            from App.Services.optimized_websocket_service import push_to_user
            from App.Utils.optimized_async_executor import run_async_fire_and_forget
            from collections import defaultdict

            # 按用户ID分组设备
            user_devices = defaultdict(list)
            for device_info in offline_devices:
                device_sn = device_info['device_sn']
                from App.models import Device
                device = Device.query.filter_by(device_sn=device_sn).first()
                if device:
                    user_devices[device.user_id].append(device_info)

            # 使用高性能异步执行器批量推送
            total_users = len(user_devices)
            if total_users > 0:
                logger.info(f"开始批量推送离线事件 - 用户数: {total_users}, 离线设备数: {len(offline_devices)}")
                
                for device_sn, devices in user_devices.items():
                    offline_event = {
                        "type": "batch_device_offline",
                        "offline_devices": devices,
                        "total_count": len(devices),
                        "timestamp": datetime.now().isoformat()
                    }

                    # 直接调用推送函数，不使用额外的异步包装，强制不使用批量推送
                    push_to_user(device_sn, "batch_device_offline", offline_event, use_batch=False)

        except Exception as e:
            logger.error(f"批量离线事件推送失败: {e}")

    def __del__(self):
        """清理资源，确保线程池和事件循环正确关闭"""
        # 关闭线程池
        if hasattr(self, 'executor'):
            self.executor.shutdown(wait=False)

        # 关闭事件循环
        if hasattr(self, '_loop') and self._loop and not self._loop.is_closed():
            # 在事件循环所在的线程中停止它
            def stop_loop():
                if not self._loop.is_closed():
                    self._loop.call_soon_threadsafe(self._loop.stop)
                    self._loop.close()

            if self._loop_thread and self._loop_thread.is_alive():
                # 如果事件循环线程还在运行，通过主线程提交停止任务
                if threading.current_thread() != self._loop_thread:
                    self._loop.call_soon_threadsafe(self._loop.stop)
                    # 等待事件循环结束
                    self._loop_thread.join(timeout=1.0)

    def get_device_status_summary(self) -> Dict:
        """获取设备状态摘要"""
        try:
            total_devices = Device.query.count()
            online_devices = Device.query.filter_by(status=1).count()
            offline_devices = total_devices - online_devices

            # 获取最近离线的设备
            recent_offline = Device.query.filter(
                Device.status == 0,
                Device.last_online > datetime.now() - timedelta(hours=1)
            ).all()

            return {
                'total_devices': total_devices,
                'online_devices': online_devices,
                'offline_devices': offline_devices,
                'online_rate': round((online_devices / max(total_devices, 1)) * 100, 2),
                'recent_offline_count': len(recent_offline),
                'recent_offline_devices': [
                    {
                        'device_sn': d.device_sn,
                        'device_name': d.device_name,
                        'last_online': d.last_online.isoformat() if d.last_online else None,
                        'offline_duration': int((datetime.now() - d.last_online).total_seconds()) if d.last_online else 0
                    }
                    for d in recent_offline
                ]
            }

        except Exception as e:
            logger.error(f"获取设备状态摘要失败: {e}")
            return {}

    def force_check_device(self, device_sn: str) -> bool:
        """强制检查单个设备状态"""
        try:
            device = Device.query.filter_by(device_sn=device_sn).first()
            if not device:
                return False

            current_time = datetime.now()
            if device.last_online:
                time_diff = (current_time - device.last_online).total_seconds()

                if time_diff > self.heartbeat_timeout and device.status == 1:
                    device.status = 0
                    device.offline_reason = f"手动检查离线: {int(time_diff)}秒"
                    db.session.commit()

                    logger.info(f"手动检查设备 {device_sn} 已离线 {int(time_diff)}秒")
                    self._notify_device_offline(device)
                    return True

            return False

        except Exception as e:
            logger.error(f"强制检查设备状态失败: {e}")
            db.session.rollback()
            return False


# 全局设备状态监控实例
device_status_monitor = DeviceStatusMonitor()