"""
优化的WebSocket服务
提供高性能、低延迟的实时通信功能，包含批量推送、性能统计和连接健康检查
"""
import time
import json
import logging
import asyncio
import threading
from collections import defaultdict, deque
from datetime import datetime, timedelta

from ..Utils.optimized_async_executor import run_async_fire_and_forget

logger = logging.getLogger(__name__)
# logger.disabled = True


class WebSocketConnection:
    """WebSocket连接封装类"""
    def __init__(self, websocket, user_id, connection_id=None):
        self.websocket = websocket
        self.user_id = user_id
        self.connection_id = connection_id or f"conn_{id(self)}"
        self.connected_at = time.time()
        self.last_activity = time.time()
        self.send_count = 0
        self.receive_count = 0
        self.last_send_time = None
        self.send_latency_history = deque(maxlen=100)  # 最近100次发送延迟
        self.is_alive = True
        self.lock = asyncio.Lock()  # 用于保护异步操作的锁
    
    async def send(self, message):
        """发送消息，带性能统计"""
        if not self.is_alive:
            return False
        
        start_time = time.time()
        try:
            async with self.lock:
                await self.websocket.send(message)
            
            # 记录发送性能
            send_time = time.time() - start_time
            self.send_latency_history.append(send_time)
            self.send_count += 1
            self.last_send_time = time.time()
            self.last_activity = time.time()
            
            # 记录性能指标
            if send_time > 0.1:  # 超过100ms的发送需要关注
                logger.warning(f"WebSocket发送延迟较高: {send_time*1000:.2f}ms, 用户: {self.user_id}")
            
            return True
        except Exception as e:
            logger.error(f"WebSocket发送失败，用户: {self.user_id}, 错误: {str(e)}")
            self.is_alive = False
            return False
    
    async def receive(self):
        """接收消息"""
        if not self.is_alive:
            return None
        
        try:
            message = await self.websocket.receive()
            self.receive_count += 1
            self.last_activity = time.time()
            return message
        except Exception as e:
            logger.error(f"WebSocket接收失败，用户: {self.user_id}, 错误: {str(e)}")
            self.is_alive = False
            return None
    
    def is_healthy(self):
        """检查连接是否健康"""
        if not self.is_alive:
            return False
        
        # 检查最后活动时间（超过60秒无活动视为不健康）
        if time.time() - self.last_activity > 60:
            return False
        
        # 检查平均发送延迟（超过200ms视为不健康）
        if self.send_latency_history and sum(self.send_latency_history) / len(self.send_latency_history) > 0.2:
            return False
        
        return True
    
    def get_stats(self):
        """获取连接统计信息"""
        stats = {
            'connection_id': self.connection_id,
            'user_id': self.user_id,
            'connected_at': datetime.fromtimestamp(self.connected_at).isoformat(),
            'last_activity': datetime.fromtimestamp(self.last_activity).isoformat(),
            'send_count': self.send_count,
            'receive_count': self.receive_count,
            'is_alive': self.is_alive,
        }
        
        # 添加延迟统计
        if self.send_latency_history:
            stats.update({
                'avg_send_latency': sum(self.send_latency_history) / len(self.send_latency_history) * 1000,
                'max_send_latency': max(self.send_latency_history) * 1000,
                'min_send_latency': min(self.send_latency_history) * 1000,
                'latency_history_count': len(self.send_latency_history),
            })
        
        return stats
    
    async def close(self):
        """关闭连接"""
        if not self.is_alive:
            return
        
        self.is_alive = False
        try:
            await self.websocket.close()
            logger.info(f"WebSocket连接已关闭，用户: {self.user_id}")
        except Exception as e:
            logger.error(f"WebSocket关闭失败，用户: {self.user_id}, 错误: {str(e)}")

class BatchMessage:
    """批量消息封装类"""
    def __init__(self, message_type, data, priority=0):
        self.message_type = message_type
        self.data = data
        self.priority = priority
        self.created_at = time.time()
        self.recipients = set()
        
    def add_recipient(self, user_id):
        """添加接收者"""
        self.recipients.add(user_id)
        
    def add_recipients(self, user_ids):
        """添加多个接收者"""
        self.recipients.update(user_ids)
        
    def to_json(self):
        """转换为JSON消息"""
        # 确保时间戳是毫秒级的
        timestamp = int(time.time() * 1000)
        
        message = {
            'type': self.message_type,
            'data': self.data,
            'timestamp': timestamp,
        }
        
        # 优化JSON大小，移除空值
        message = {k: v for k, v in message.items() if v is not None}
        
        return json.dumps(message, separators=(',', ':'))  # 使用紧凑格式减少数据大小

class OptimizedWebSocketService:
    """
    优化的WebSocket服务，提供以下功能：
    1. 低延迟消息推送
    2. 批量消息处理
    3. 连接池管理
    4. 性能监控和统计
    5. 自动重连和失败处理
    """
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls):
        with cls._lock:
            if cls._instance is None:
                cls._instance = super(OptimizedWebSocketService, cls).__new__(cls)
                cls._instance._initialize()
        return cls._instance
    
    def _initialize(self):
        """初始化WebSocket服务"""
        # 用户连接映射 {user_id: [connections]}
        self.connections = defaultdict(list)
        self.connection_map = {}
        self.connections_lock = asyncio.Lock()
        
        # 批量推送配置
        self.batch_push_enabled = True
        self.batch_interval = 0.05  # 50ms批量间隔
        self.min_batch_size = 5  # 最小批量大小
        self.max_batch_size = 100  # 最大批量大小
        
        # 批量推送队列和状态
        self.batch_queue = []
        self.batch_timer = None
        self.batch_processing = False
        self.batch_lock = asyncio.Lock()
        
        # 性能统计
        self.stats = {
            'total_connections': 0,
            'active_connections': 0,
            'total_messages_sent': 0,
            'total_messages_received': 0,
            'batch_messages_processed': 0,
            'avg_push_latency': 0,
            'max_push_latency': 0,
        }
        self.stats_history = deque(maxlen=60)  # 保存最近60秒的统计数据
        self.stats_lock = threading.Lock()
        
        # 启动监控任务
        self.monitor_task = None
        self.running = False
    
    async def start(self):
        """启动WebSocket服务"""
        if self.running:
            return
        
        self.running = True
        
        # 启动连接监控任务
        self.monitor_task = asyncio.create_task(self._monitor_connections())
        
        # 启动统计收集任务
        self.stats_task = asyncio.create_task(self._collect_stats())
        
        logger.info("优化的WebSocket服务已启动")
    
    async def stop(self):
        """停止WebSocket服务"""
        if not self.running:
            return
        
        self.running = False
        
        # 取消监控任务
        if self.monitor_task:
            self.monitor_task.cancel()
            try:
                await self.monitor_task
            except asyncio.CancelledError:
                pass
        
        # 取消统计任务
        if self.stats_task:
            self.stats_task.cancel()
            try:
                await self.stats_task
            except asyncio.CancelledError:
                pass
        
        # 关闭所有连接
        await self._close_all_connections()
        
        logger.info("优化的WebSocket服务已停止")
    
    async def register_connection(self, websocket, user_id):
        """注册新的WebSocket连接"""
        # 创建连接对象
        connection = WebSocketConnection(websocket, user_id)
        
        # 添加到连接映射
        async with self.connections_lock:
            self.connections[user_id].append(connection)
            self.connection_map[connection.connection_id] = connection
            
            # 更新统计
            with self.stats_lock:
                self.stats['total_connections'] += 1
                self.stats['active_connections'] += 1
        
        logger.info(f"新的WebSocket连接已注册，用户: {user_id}, 连接ID: {connection.connection_id}")
        
        return connection.connection_id
    
    async def unregister_connection(self, connection_id):
        """注销WebSocket连接"""
        async with self.connections_lock:
            if connection_id in self.connection_map:
                connection = self.connection_map[connection_id]
                
                # 从用户连接列表中移除
                if connection.user_id in self.connections:
                    self.connections[connection.user_id] = [
                        conn for conn in self.connections[connection.user_id] 
                        if conn.connection_id != connection_id
                    ]
                    
                    # 如果用户没有连接了，清理键
                    if not self.connections[connection.user_id]:
                        del self.connections[connection.user_id]
                
                # 从连接映射中移除
                del self.connection_map[connection_id]
                
                # 更新统计
                with self.stats_lock:
                    self.stats['active_connections'] -= 1
                
                # 关闭连接
                await connection.close()
                
                logger.info(f"WebSocket连接已注销，用户: {connection.user_id}, 连接ID: {connection_id}")
    
    async def push_to_user(self, user_id, message_type, data, **kwargs):
        """
        向指定用户推送消息
        
        Args:
            user_id: 用户ID
            message_type: 消息类型
            data: 消息数据
            **kwargs: 额外参数，如priority, use_batch
        """
        # 检查是否使用批量推送
        use_batch = kwargs.get('use_batch', self.batch_push_enabled)
        priority = kwargs.get('priority', 0)
        
        # 创建消息
        message = BatchMessage(message_type, data, priority)
        message.add_recipient(user_id)
        
        if use_batch and self.batch_push_enabled:
            # 添加到批量队列
            await self._enqueue_batch_message(message)
        else:
            # 立即推送
            await self._push_message_to_user(user_id, message)
    
    async def push_to_users(self, user_ids, message_type, data, **kwargs):
        """
        向多个用户推送消息
        
        Args:
            user_ids: 用户ID列表
            message_type: 消息类型
            data: 消息数据
            **kwargs: 额外参数
        """
        use_batch = kwargs.get('use_batch', self.batch_push_enabled)
        priority = kwargs.get('priority', 0)
        
        # 创建消息
        message = BatchMessage(message_type, data, priority)
        message.add_recipients(user_ids)
        
        if use_batch and self.batch_push_enabled:
            # 添加到批量队列
            await self._enqueue_batch_message(message)
        else:
            # 立即推送
            for user_id in user_ids:
                await self._push_message_to_user(user_id, message)
    
    async def broadcast(self, message_type, data, **kwargs):
        """
        广播消息给所有连接的用户
        
        Args:
            message_type: 消息类型
            data: 消息数据
            **kwargs: 额外参数
        """
        use_batch = kwargs.get('use_batch', True)  # 广播默认使用批量推送
        priority = kwargs.get('priority', 0)
        
        # 创建消息
        message = BatchMessage(message_type, data, priority)
        
        # 获取所有用户ID
        async with self.connections_lock:
            user_ids = list(self.connections.keys())
        
        message.add_recipients(user_ids)
        
        if use_batch:
            await self._enqueue_batch_message(message)
        else:
            for user_id in user_ids:
                await self._push_message_to_user(user_id, message)
    
    async def _enqueue_batch_message(self, message):
        """将消息加入批量队列"""
        async with self.batch_lock:
            self.batch_queue.append(message)
            
            # 如果队列达到最小批量大小，立即处理
            if len(self.batch_queue) >= self.min_batch_size:
                if not self.batch_processing:
                    # 启动异步处理任务
                    asyncio.create_task(self._process_batch_queue())
            elif not self.batch_timer:
                # 设置定时器，超时后处理
                self.batch_timer = asyncio.create_task(self._batch_timer_callback())
    
    async def _batch_timer_callback(self):
        """批量处理定时器回调"""
        await asyncio.sleep(self.batch_interval)
        
        async with self.batch_lock:
            self.batch_timer = None
            
            if self.batch_queue and not self.batch_processing:
                asyncio.create_task(self._process_batch_queue())
    
    async def _process_batch_queue(self):
        """处理批量消息队列"""
        async with self.batch_lock:
            if self.batch_processing:
                return
            
            self.batch_processing = True
            
            # 取出队列中的所有消息
            batch_messages = self.batch_queue[:self.max_batch_size]  # 限制单次处理的最大数量
            self.batch_queue = self.batch_queue[self.max_batch_size:]
        
        try:
            # 按用户分组消息
            user_messages = defaultdict(list)
            for message in batch_messages:
                for user_id in message.recipients:
                    user_messages[user_id].append(message)
            
            # 为每个用户批量推送消息
            for user_id, messages in user_messages.items():
                await self._batch_push_to_user(user_id, messages)
            
            # 更新统计
            with self.stats_lock:
                self.stats['batch_messages_processed'] += len(batch_messages)
            
        except Exception as e:
            logger.error(f"批量消息处理失败: {str(e)}")
        finally:
            async with self.batch_lock:
                self.batch_processing = False
                
                # 检查是否还有消息需要处理
                if self.batch_queue:
                    asyncio.create_task(self._process_batch_queue())
    
    async def _batch_push_to_user(self, user_id, messages):
        """批量推送消息给用户"""
        # 获取用户的所有连接
        async with self.connections_lock:
            user_connections = self.connections.get(user_id, [])
            active_connections = [conn for conn in user_connections if conn.is_alive]
        
        # 如果没有活跃连接，直接返回
        if not active_connections:
            return
        
        # 合并消息（如果可能）
        # 这里可以根据实际需求实现消息合并逻辑
        
        # 向每个连接推送消息
        for message in messages:
            json_message = message.to_json()
            
            # 记录推送开始时间
            push_start_time = time.time()
            
            # 向所有活跃连接推送
            send_tasks = [conn.send(json_message) for conn in active_connections]
            results = await asyncio.gather(*send_tasks, return_exceptions=True)
            
            # 计算推送延迟
            push_latency = time.time() - push_start_time
            
            # 更新统计
            with self.stats_lock:
                self.stats['total_messages_sent'] += sum(1 for r in results if r is True)
                self.stats['max_push_latency'] = max(self.stats['max_push_latency'], push_latency)
                
                # 更新平均延迟（简化计算）
                self.stats['avg_push_latency'] = (
                    self.stats['avg_push_latency'] * 0.9 + push_latency * 0.1
                )
            
            # 检查失败的连接
            for conn, result in zip(active_connections, results):
                if isinstance(result, Exception) or result is False:
                    # 连接可能已经断开，尝试注销
                    await self.unregister_connection(conn.connection_id)
    
    async def _push_message_to_user(self, user_id, message):
        """向用户推送单条消息"""
        # 获取用户的所有连接
        async with self.connections_lock:
            user_connections = self.connections.get(user_id, [])
            active_connections = [conn for conn in user_connections if conn.is_alive]
        
        # 如果没有活跃连接，直接返回
        if not active_connections:
            return
        
        # 转换为JSON消息
        json_message = message.to_json()
        
        # 记录推送开始时间
        push_start_time = time.time()
        
        # 向所有活跃连接推送
        send_tasks = [conn.send(json_message) for conn in active_connections]
        results = await asyncio.gather(*send_tasks, return_exceptions=True)
        
        # 计算推送延迟
        push_latency = time.time() - push_start_time
        
        # 更新统计
        with self.stats_lock:
            self.stats['total_messages_sent'] += sum(1 for r in results if r is True)
            self.stats['max_push_latency'] = max(self.stats['max_push_latency'], push_latency)
            
            # 更新平均延迟（简化计算）
            self.stats['avg_push_latency'] = (
                self.stats['avg_push_latency'] * 0.9 + push_latency * 0.1
            )
        
        # 检查失败的连接
        for conn, result in zip(active_connections, results):
            if isinstance(result, Exception) or result is False:
                # 连接可能已经断开，尝试注销
                await self.unregister_connection(conn.connection_id)
    
    async def _monitor_connections(self):
        """监控WebSocket连接状态"""
        while self.running:
            try:
                # 每秒检查一次连接状态
                await asyncio.sleep(1)
                
                # 获取所有连接并检查健康状态
                async with self.connections_lock:
                    all_connections = list(self.connection_map.values())
                
                # 检查每个连接的健康状态
                for connection in all_connections:
                    if not connection.is_healthy():
                        logger.warning(f"检测到不健康的连接，用户: {connection.user_id}, 连接ID: {connection.connection_id}")
                        
                        # 超过一定时间不健康的连接将被关闭
                        if time.time() - connection.last_activity > 120:
                            await self.unregister_connection(connection.connection_id)
                
            except Exception as e:
                logger.error(f"连接监控任务异常: {str(e)}")
    
    async def _collect_stats(self):
        """收集性能统计信息"""
        while self.running:
            try:
                # 每秒收集一次统计数据
                await asyncio.sleep(5)
                
                # 记录当前统计数据
                with self.stats_lock:
                    current_stats = self.stats.copy()
                    current_stats['timestamp'] = time.time()
                    
                self.stats_history.append(current_stats)
                
                # 定期记录统计日志
                if len(self.stats_history) % 10 == 0:
                    logger.info(f"WebSocket统计: 活跃连接数={current_stats['active_connections']}, "
                               f"总发送消息数={current_stats['total_messages_sent']}, "
                               f"平均推送延迟={current_stats['avg_push_latency']*1000:.2f}ms")
                
            except Exception as e:
                logger.error(f"统计收集任务异常: {str(e)}")
    
    async def _close_all_connections(self):
        """关闭所有WebSocket连接"""
        async with self.connections_lock:
            # 获取所有连接ID
            connection_ids = list(self.connection_map.keys())
        
        # 关闭所有连接
        close_tasks = [self.unregister_connection(conn_id) for conn_id in connection_ids]
        await asyncio.gather(*close_tasks, return_exceptions=True)
        
        logger.info("所有WebSocket连接已关闭")
    
    def get_service_stats(self):
        """获取服务统计信息"""
        with self.stats_lock:
            return self.stats.copy()
    
    def get_connection_stats(self, user_id=None):
        """获取连接统计信息"""
        result = {}
        
        async def collect_stats():
            async with self.connections_lock:
                if user_id:
                    # 获取指定用户的连接统计
                    if user_id in self.connections:
                        result[user_id] = [conn.get_stats() for conn in self.connections[user_id]]
                else:
                    # 获取所有用户的连接统计
                    for uid, conns in self.connections.items():
                        result[uid] = [conn.get_stats() for conn in conns]
        
        # 运行异步收集任务
        loop = asyncio.new_event_loop()
        try:
            loop.run_until_complete(collect_stats())
        finally:
            loop.close()
        
        return result

# 创建全局服务实例
websocket_service = OptimizedWebSocketService()

# 便捷函数
async def start_websocket_service():
    """便捷函数：启动WebSocket服务"""
    await websocket_service.start()

def get_websocket_service():
    """便捷函数：获取WebSocket服务实例"""
    return websocket_service

def push_to_user(user_id, message_type, data, **kwargs):
    """便捷函数：向用户推送消息（使用异步执行器避免阻塞）"""
    # 使用fire and forget模式异步执行推送
    run_async_fire_and_forget(
        lambda: asyncio.run(websocket_service.push_to_user(user_id, message_type, data, **kwargs))
    )

def push_to_users(user_ids, message_type, data, **kwargs):
    """便捷函数：向多个用户推送消息"""
    run_async_fire_and_forget(
        lambda: asyncio.run(websocket_service.push_to_users(user_ids, message_type, data, **kwargs))
    )

def broadcast_message(message_type, data, **kwargs):
    """便捷函数：广播消息"""
    run_async_fire_and_forget(
        lambda: asyncio.run(websocket_service.broadcast(message_type, data, **kwargs))
    )

# WebSocket服务器实现
import websockets
import json
import jwt
import socket
from functools import lru_cache
from App.config import SECRET_KEY
from App.models import User, Device

class OptimizedWebSocketServer:
    """优化的WebSocket服务器"""
    def __init__(self):
        self.host = "0.0.0.0"
        self.port = 5001
        self.server = None
        self.app_context = None
        
    def _setup_app_context(self):
        """设置应用上下文"""
        # 延迟导入以避免循环依赖
        from App import create_app
        app = create_app()
        self.app_context = app.app_context()
    
    @lru_cache(maxsize=256)
    def _get_device_sn_from_token(self, token: str) -> str:
        """验证JWT token并获取设备SN"""
        try:
            # 解码JWT token
            data = jwt.decode(
                token,
                SECRET_KEY,
                algorithms=['HS256'],
                options={"verify_exp": True}
            )
            
            # 使用应用上下文查询数据库
            if not self.app_context:
                self._setup_app_context()
            
            with self.app_context:
                # 查询设备信息
                device = Device.query.filter_by(user_id=data['user_id']).first()
                if device:
                    return str(device.device_sn)
            
            return None
        except Exception as e:
            logger.error(f"Token验证失败: {e}")
            return None
    
    async def verify_jwt_token(self, token: str) -> str:
        """验证JWT token"""
        return self._get_device_sn_from_token(token)
    
    async def handle_client(self, websocket, path=None):
        """处理客户端连接"""
        user_device_sn = None
        
        try:
            # 等待认证消息
            auth_message = await websocket.recv()
            auth_data = json.loads(auth_message)
            
            token = auth_data.get('token')
            user_device_sn = await self.verify_jwt_token(token)
            logger.info(f"用户设备SN: {user_device_sn}")
            
            if not user_device_sn:
                await websocket.send(json.dumps({
                    "type": "auth_error",
                    "message": "认证失败"
                }))
                await websocket.close(1008, "认证失败")
                return
            
            # 注册连接
            connection_id = await websocket_service.register_connection(websocket, user_device_sn)
            
            # 发送认证成功消息
            await websocket.send(json.dumps({
                "type": "auth_success",
                "user_device_sn": user_device_sn,
                "message": "连接成功"
            }, separators=(',', ':')))
            
            # 保持连接并处理心跳
            while True:
                try:
                    # 减少心跳检查间隔，更快检测断开连接
                    message = await asyncio.wait_for(websocket.recv(), timeout=30)
                    try:
                        data = json.loads(message)
                        if data.get('type') == 'ping':
                            # 立即响应心跳
                            await websocket.send(json.dumps({
                                "type": "pong",
                                "timestamp": int(time.time() * 1000)
                            }, separators=(',', ':')))
                        elif data.get('type') == 'test_push':
                            # 处理测试推送消息
                            test_id = data.get('test_id')
                            if test_id:
                                now_ms = int(time.time() * 1000)
                                await websocket.send(json.dumps({
                                    "test_id": test_id,
                                    "timestamp": now_ms,
                                    "received_at": now_ms,
                                    "original_data": data
                                }, separators=(',', ':')))
                    except json.JSONDecodeError:
                        # 忽略无效的JSON消息
                        pass
                except asyncio.TimeoutError:
                    # 发送ping保持连接活跃
                    try:
                        await websocket.send(json.dumps({
                            "type": "ping",
                            "timestamp": int(time.time() * 1000)
                        }, separators=(',', ':')))
                    except Exception:
                        break
        except websockets.exceptions.ConnectionClosed:
            pass
        except Exception as e:
            logger.error(f"处理用户连接时出错: {e}")
        finally:
            if user_device_sn and connection_id:
                await websocket_service.unregister_connection(connection_id)
    
    async def start_server(self):
        """启动WebSocket服务器"""
        try:
            # 初始化优化的WebSocket服务
            await websocket_service.start()
            
            # 优化WebSocket服务器参数
            self.server = await websockets.serve(
                self.handle_client,
                self.host,
                self.port,
                ping_interval=15,
                max_size=1024*1024,
                max_queue=64,
                ping_timeout=None
            )
            
            # 获取底层socket并设置优化参数
            for sock in self.server.sockets:
                sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
                sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 65536)
                sock.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 65536)
            
            logger.info(f"优化的WebSocket服务器已启动，监听 {self.host}:{self.port}")
            
            # 保持服务器运行
            await self.server.wait_closed()
        except Exception as e:
            logger.error(f"启动优化的WebSocket服务器失败: {e}")
            raise
    
    async def stop_server(self):
        """停止WebSocket服务器"""
        if self.server:
            self.server.close()
            await self.server.wait_closed()
        await websocket_service.stop()
        logger.info("优化的WebSocket服务器已停止")

# 创建全局服务器实例
websocket_server = OptimizedWebSocketServer()

# 在独立线程中启动优化的WebSocket服务器
def start_optimized_websocket_server():
    """在独立线程中启动优化的WebSocket服务器"""
    try:
        # 启动优化的WebSocket服务器
        asyncio.run(websocket_server.start_server())
    except Exception as e:
        logger.error(f"优化的WebSocket服务器运行失败: {e}")