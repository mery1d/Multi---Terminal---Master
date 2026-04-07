# WebSocket消息延迟优化方案

通过对代码的全面分析，我发现了几个可能导致WebSocket消息随机延迟（部分高达6422ms）的关键问题。以下是详细的优化方案：

## 一、问题根源分析

### 1. 数据库连接问题
- **远程数据库**：系统使用远程MySQL数据库（101.37.126.152），网络波动会导致随机延迟
- **连接池配置不一致**：
  - `device_status_config.py`配置连接池大小为20
  - `system_config_api.py`配置为池大小10，最大溢出20
- **频繁的数据库操作**：多处代码直接操作数据库，未充分利用缓存

### 2. 异步执行器潜在问题
- **任务队列积压**：当队列积压超过500个任务时会切换到降级执行模式
- **事件循环创建开销**：降级执行时仍可能频繁创建新的事件循环
- **超时处理机制**：某些任务超时设置可能不合理

### 3. WebSocket服务配置
- **心跳机制**：当前心跳间隔和处理逻辑可能不够优化
- **消息序列化开销**：JSON序列化可能成为性能瓶颈
- **并发推送处理**：批量推送时的并发处理可以进一步优化

## 二、优化建议

### 1. 数据库相关优化

```python
# 在App/config.py中添加完整的SQLAlchemy连接池配置
def configure_database(app):
    # 数据库连接池配置
    app.config['SQLALCHEMY_ENGINE_OPTIONS'] = {
        'pool_size': 20,  # 连接池大小
        'max_overflow': 20,  # 最大溢出连接数
        'pool_timeout': 5,  # 连接超时时间（秒）- 减少超时等待
        'pool_recycle': 1800,  # 连接回收时间（秒）
        'pool_pre_ping': True,  # 连接前检查可用性
        'connect_args': {
            'connect_timeout': 3,  # 连接超时时间
            'read_timeout': 5,  # 读取超时
            'write_timeout': 5,  # 写入超时
        }
    }

# 在主要的数据库操作处添加超时和重试机制
def execute_db_operation(query_func, retry_count=3, retry_delay=0.1):
    """执行数据库操作并添加重试机制"""
    for i in range(retry_count):
        try:
            return query_func()
        except Exception as e:
            if i == retry_count - 1:
                raise
            time.sleep(retry_delay * (2 ** i))  # 指数退避
```

### 2. 异步执行器优化

```python
# 在App/Services/async_executor.py中优化
class AsyncExecutor:
    def __init__(self):
        # ... 现有代码 ...
        self._task_queue = asyncio.Queue(maxsize=500)  # 减少队列大小，更快触发降级
        self._stats_interval = 5  # 统计报告间隔（秒）
        self._last_stats_time = time.time()
        self._inflight_tasks = 0  # 正在执行的任务数
        self._task_latencies = []  # 最近的任务延迟记录
    
    async def _process_tasks(self):
        """持续处理任务队列，增加性能监控"""
        while self._running:
            try:
                # 使用较短的超时，提高响应速度
                try:
                    coro, task_id = await asyncio.wait_for(self._task_queue.get(), timeout=0.2)
                except asyncio.TimeoutError:
                    # 定期输出性能统计
                    current_time = time.time()
                    if current_time - self._last_stats_time > self._stats_interval:
                        self._log_performance_stats()
                        self._last_stats_time = current_time
                    continue
                
                self._inflight_tasks += 1
                start_time = time.time()
                
                try:
                    await coro
                    # 记录任务延迟
                    latency = (time.time() - start_time) * 1000
                    self._task_latencies.append(latency)
                    if len(self._task_latencies) > 1000:
                        self._task_latencies.pop(0)
                except Exception as e:
                    self._failed_tasks += 1
                    logger.error(f"任务 {task_id} 执行失败: {e}")
                finally:
                    self._task_queue.task_done()
                    self._inflight_tasks -= 1
            except Exception as e:
                logger.error(f"任务处理器异常: {e}")
    
    def _log_performance_stats(self):
        """记录性能统计信息"""
        if not self._task_latencies:
            return
        
        avg_latency = sum(self._task_latencies) / len(self._task_latencies)
        max_latency = max(self._task_latencies)
        queue_size = self._task_queue.qsize()
        
        logger.info(f"异步执行器统计 - 平均延迟: {avg_latency:.2f}ms, "
                  f"最大延迟: {max_latency:.2f}ms, "
                  f"队列大小: {queue_size}, "
                  f"正在执行: {self._inflight_tasks}")
```

### 3. WebSocket服务优化

```python
# 在App/Services/websocket_service.py中优化
class WebSocketService:
    def __init__(self):
        # ... 现有代码 ...
        # 增加批量推送缓冲区
        self._batch_push_buffer = {}
        self._batch_push_timer = None
        self._batch_push_interval = 0.05  # 50ms批量推送间隔
        # 性能监控
        self._last_perf_log_time = time.time()
        self._perf_log_interval = 10  # 10秒记录一次性能
    
    async def push_to_user(self, user_device_sn: str, data: dict) -> bool:
        """优化的推送方法，支持批量推送"""
        # 快速路径：对于测试消息等需要立即送达的消息，直接推送
        if data.get('type') == 'test_message' or data.get('priority') == 'high':
            return await self._direct_push(user_device_sn, data)
        
        # 批量推送路径：将消息加入缓冲区
        return await self._batch_push(user_device_sn, data)
    
    async def _direct_push(self, user_device_sn: str, data: dict) -> bool:
        """直接推送消息，低延迟但可能增加CPU使用率"""
        start_time = time.time()
        self.push_stats["total"] += 1
        
        if user_device_sn not in user_connections:
            self.push_stats["failed"] += 1
            return False
        
        try:
            websocket = user_connections[user_device_sn]
            now = int(time.time() * 1000)
            
            # 优化消息格式
            message = json.dumps({
                "t": "data",
                "d": data,
                "ts": now
            }, separators=(',', ':'))
            
            # 使用超时避免阻塞
            await asyncio.wait_for(websocket.send(message), timeout=0.3)
            
            # 性能统计
            latency = (time.time() - start_time) * 1000
            self.push_stats["success"] += 1
            self.push_stats["avg_latency"] = (
                self.push_stats["avg_latency"] * 0.9 + latency * 0.1
            )
            
            return True
        except Exception as e:
            self.push_stats["failed"] += 1
            logger.debug(f"推送失败: {e}")
            await self.unregister_user(user_device_sn)
            return False
    
    async def _batch_push(self, user_device_sn: str, data: dict):
        """批量推送消息，减少系统开销"""
        # 将消息加入缓冲区
        if user_device_sn not in self._batch_push_buffer:
            self._batch_push_buffer[user_device_sn] = []
        self._batch_push_buffer[user_device_sn].append(data)
        
        # 如果定时器未启动，启动一个定时器
        if self._batch_push_timer is None or self._batch_push_timer.done():
            self._batch_push_timer = asyncio.create_task(self._flush_batch_push())
            
        return True
    
    async def _flush_batch_push(self):
        """刷新批量推送缓冲区"""
        # 等待一小段时间以收集更多消息
        await asyncio.sleep(self._batch_push_interval)
        
        # 复制缓冲区并清空，避免在推送过程中被修改
        buffer = self._batch_push_buffer.copy()
        self._batch_push_buffer.clear()
        
        # 处理每个用户的批量消息
        for user_device_sn, messages in buffer.items():
            if user_device_sn not in user_connections:
                continue
            
            try:
                websocket = user_connections[user_device_sn]
                now = int(time.time() * 1000)
                
                # 合并多条消息为一个批次
                batch_message = {
                    "t": "batch",
                    "d": messages,
                    "ts": now,
                    "count": len(messages)
                }
                
                # 序列化并发送批量消息
                serialized = json.dumps(batch_message, separators=(',', ':'))
                await asyncio.wait_for(websocket.send(serialized), timeout=0.5)
                
                # 更新统计信息
                self.push_stats["total"] += len(messages)
                self.push_stats["success"] += len(messages)
            except Exception as e:
                self.push_stats["failed"] += len(messages)
                logger.debug(f"批量推送失败: {e}")
                await self.unregister_user(user_device_sn)
        
        # 定期记录性能统计
        current_time = time.time()
        if current_time - self._last_perf_log_time > self._perf_log_interval:
            success_rate = (self.push_stats["success"] / self.push_stats["total"] * 100 
                          if self.push_stats["total"] > 0 else 0)
            logger.info(f"WebSocket性能统计 - 总推送: {self.push_stats['total']}, "
                      f"成功率: {success_rate:.2f}%, "
                      f"平均延迟: {self.push_stats['avg_latency']:.2f}ms")
            self._last_perf_log_time = current_time
```

### 4. 设备状态管理优化

```python
# 在App/Services/device_status_monitor.py中优化设备状态检查
class DeviceStatusMonitor:
    def __init__(self):
        # ... 现有代码 ...
        self._status_cache = {}
        self._cache_ttl = 2  # 缓存有效期（秒），比检查间隔小
        self._status_check_batch_size = 10  # 批量检查大小
        self._status_check_lock = asyncio.Lock()  # 避免并发检查
    
    async def get_device_status_batch(self, device_sns):
        """批量获取设备状态，减少数据库查询"""
        results = {}
        uncached_sns = []
        
        # 检查缓存
        current_time = time.time()
        for sn in device_sns:
            if sn in self._status_cache:
                cached_status, cache_time = self._status_cache[sn]
                if current_time - cache_time < self._cache_ttl:
                    results[sn] = cached_status
                    continue
            uncached_sns.append(sn)
        
        # 批量查询未缓存的设备状态
        if uncached_sns:
            async with self._status_check_lock:
                # 再次检查缓存，避免竞态条件
                current_time = time.time()
                to_query = []
                for sn in uncached_sns:
                    if sn in self._status_cache:
                        cached_status, cache_time = self._status_cache[sn]
                        if current_time - cache_time < self._cache_ttl:
                            results[sn] = cached_status
                            continue
                    to_query.append(sn)
                
                # 批量查询数据库
                if to_query:
                    # 这里应该使用异步数据库API
                    # 为简化，使用同步查询但在单独的线程中执行
                    from App.models import Device
                    from App.exts import db
                    
                    def query_db():
                        with self.app.app_context():
                            devices = Device.query.filter(Device.device_sn.in_(to_query)).all()
                            return {d.device_sn: d.status for d in devices}
                    
                    db_results = await self._async_executor.run_async(query_db)
                    
                    # 更新缓存和结果
                    for sn, status in db_results.items():
                        self._status_cache[sn] = (status, current_time)
                        results[sn] = status
        
        return results
```

## 三、实现步骤

1. **配置优化**：
   - 更新`config.py`，添加完整的SQLAlchemy连接池配置
   - 统一数据库连接池大小为20，最大溢出20
   - 配置适当的连接超时和回收时间

2. **异步执行器升级**：
   - 应用上述`AsyncExecutor`优化代码
   - 调整任务队列大小和降级阈值
   - 添加性能监控和统计日志

3. **WebSocket服务改进**：
   - 实现批量推送机制
   - 优化心跳检测逻辑
   - 添加性能统计和监控

4. **设备状态管理优化**：
   - 增加设备状态缓存层
   - 实现批量状态查询
   - 优化离线检测逻辑

5. **数据库操作优化**：
   - 为所有数据库操作添加超时和重试机制
   - 优化查询，添加适当的索引
   - 减少不必要的数据库操作

6. **监控与日志**：
   - 添加详细的性能监控日志
   - 实现延迟跟踪机制
   - 添加报警机制，当延迟超过阈值时发出警报

## 四、预期效果

实施上述优化后，预计可以：
1. 将WebSocket消息推送延迟从随机的数秒降低到稳定的50-200ms以内
2. 显著减少极端延迟（>1秒）的发生概率
3. 提高系统的整体稳定性和响应速度
4. 更好地利用系统资源，支持更多并发连接
5. 通过性能监控更早地发现和解决问题

通过这些全面的优化措施，应该能够解决当前系统中存在的WebSocket消息随机延迟问题。