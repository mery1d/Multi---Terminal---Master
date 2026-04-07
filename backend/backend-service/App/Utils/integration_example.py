"""
WebSocket延迟优化集成示例
演示如何在现有系统中使用优化组件来解决随机延迟问题
"""
import time
import logging
import asyncio
from datetime import datetime

# 配置日志
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger("WebSocketOptimization")
logger.disabled = True

# 导入我们创建的优化组件
from .db_utils import DatabaseManager, db_operation, db_transaction
from .optimized_async_executor import (
    run_async,
    run_async_fire_and_forget,
    get_async_executor_stats
)
from ..Services.device_status_cache import (
    device_status_cache,
    get_device_status,
    update_device_status,
    get_user_devices_status
)
from ..Services.optimized_websocket_service import (
    push_to_user,
    push_to_users,
    broadcast_message,
    get_websocket_service
)

class WebSocketOptimizationExample:
    """WebSocket延迟优化集成示例类"""
    
    def __init__(self, app=None):
        self.app = app
        self.is_initialized = False
    
    def initialize(self):
        """初始化优化组件"""
        if self.is_initialized:
            return
        
        logger.info("开始初始化WebSocket优化组件...")
        
        # 1. 配置数据库连接池
        if self.app:
            DatabaseManager.configure_database(self.app)
            logger.info("数据库连接池配置已应用")
        
        # 2. 设置设备状态缓存的数据库提供者
        # 使用实际的数据库服务作为提供者
        from App.Services.device_service import device_service
        device_status_cache.set_db_provider(device_service)
        logger.info("设备状态缓存数据库提供者已设置")
        
        # 3. 启动设备状态缓存服务
        device_status_cache.start()
        logger.info("设备状态缓存服务已启动")
        
        # 4. 注册设备状态变更监听器
        device_status_cache.register_status_listener(self._handle_device_status_change)
        logger.info("设备状态变更监听器已注册")
        
        # 5. 初始化异步执行器性能监控
        from .optimized_async_executor import initialize_performance_monitoring
        initialize_performance_monitoring()
        logger.info("异步执行器性能监控已初始化")
        
        self.is_initialized = True
        logger.info("WebSocket优化组件初始化完成")
    
    def shutdown(self):
        """关闭优化组件"""
        if not self.is_initialized:
            return
        
        logger.info("开始关闭WebSocket优化组件...")
        
        # 1. 停止设备状态缓存服务
        device_status_cache.stop()
        logger.info("设备状态缓存服务已停止")
        
        self.is_initialized = False
        logger.info("WebSocket优化组件已关闭")
    
    async def _handle_device_status_change(self, device_id, status_data):
        """设备状态变更处理函数"""
        try:
            # 获取设备所属的用户ID
            user_id = await self._get_device_owner(device_id)
            
            if not user_id:
                logger.warning(f"未找到设备 {device_id} 的所有者")
                return
            
            # 推送设备状态更新到用户
            push_to_user(user_id, "device_status_update", {
                "device_id": device_id,
                "status": status_data,
                "timestamp": int(time.time() * 1000)
            })
            
            logger.debug(f"已推送设备状态更新，用户: {user_id}, 设备: {device_id}")
        except Exception as e:
            logger.error(f"处理设备状态变更失败: {str(e)}")
    
    @db_operation(description="获取设备所有者")
    def _get_device_owner(self, device_id):
        """获取设备所属的用户ID"""
        # 实际应用中，这里应该查询数据库获取设备所有者
        # 这里仅作为示例返回固定值
        return "user_123"
    
    def process_device_data(self, device_id, data):
        """处理设备数据并更新状态"""
        # 1. 快速更新设备状态缓存
        update_result = update_device_status(device_id, {
            "data": data,
            "last_seen": time.time(),
            "is_online": True
        })
        
        if not update_result:
            logger.debug(f"设备 {device_id} 状态无变化，跳过更新")
            return
        
        logger.debug(f"设备 {device_id} 状态已更新")
        
        # 2. 使用异步执行器处理耗时操作
        run_async_fire_and_forget(self._process_device_data_async, device_id, data)
    
    async def _process_device_data_async(self, device_id, data):
        """异步处理设备数据"""
        try:
            # 模拟耗时操作
            # await asyncio.sleep(0.1)
            
            # 1. 获取用户ID
            user_id = await self._get_device_owner(device_id)
            
            # 2. 构建推送数据
            push_data = {
                "device_id": device_id,
                "data": data,
                "timestamp": int(time.time() * 1000),
                "processing_time": time.time() - data.get('timestamp', time.time())
            }
            
            # 3. 推送实时数据更新
            push_to_user(user_id, "device_data_update", push_data)
            
            logger.debug(f"已推送设备数据更新，用户: {user_id}, 设备: {device_id}")
        except Exception as e:
            logger.error(f"异步处理设备数据失败: {str(e)}")
    
    def handle_device_offline(self, device_id):
        """处理设备离线事件"""
        # 1. 更新设备状态
        update_device_status(device_id, {
            "is_online": False,
            "offline_time": time.time()
        })
        
        # 2. 异步处理离线逻辑和通知
        run_async_fire_and_forget(self._handle_device_offline_async, device_id)
    
    async def _handle_device_offline_async(self, device_id):
        """异步处理设备离线"""
        try:
            # 1. 获取用户ID
            user_id = await self._get_device_owner(device_id)
            
            # 2. 推送离线通知
            push_to_user(user_id, "device_offline", {
                "device_id": device_id,
                "offline_time": int(time.time() * 1000)
            })
            
            logger.info(f"已推送设备离线通知，用户: {user_id}, 设备: {device_id}")
        except Exception as e:
            logger.error(f"处理设备离线失败: {str(e)}")
    
    def get_user_device_list(self, user_id):
        """获取用户的设备列表"""
        # 优先从缓存获取
        devices_status = get_user_devices_status(user_id, refresh_if_stale=True)
        
        # 转换为前端需要的格式
        device_list = []
        for device_id, device_status in devices_status.items():
            device_list.append({
                "device_id": device_id,
                "status": device_status.is_online,
                "last_seen": device_status.last_seen,
                "data": device_status.status_data.get("data", {})
            })
        
        return device_list
    
    def monitor_system_performance(self):
        """监控系统性能"""
        # 获取异步执行器统计
        executor_stats = get_async_executor_stats()
        
        # 获取缓存统计
        cache_stats = device_status_cache.get_cache_stats()
        
        # 构建性能报告
        performance_report = {
            "timestamp": datetime.now().isoformat(),
            "async_executor": {
                "queue_size": executor_stats.get("current_queue_size", 0),
                "queue_ratio": executor_stats.get("queue_ratio", 0),
                "avg_queue_time": executor_stats.get("avg_queue_time", 0) * 1000,
                "avg_execution_time": executor_stats.get("avg_execution_time", 0) * 1000,
                "rejected_tasks": executor_stats.get("rejected_tasks", 0)
            },
            "device_cache": {
                "cache_size": cache_stats.get("cache_size", 0),
                "hit_rate": cache_stats.get("hit_rate", 0),
                "avg_query_latency": cache_stats.get("avg_query_latency_ms", 0),
                "hits": cache_stats.get("hits", 0),
                "misses": cache_stats.get("misses", 0)
            }
        }
        
        logger.info(f"系统性能报告: {json.dumps(performance_report, indent=2)}")
        
        # 检查是否有性能问题
        if executor_stats.get("queue_ratio", 0) > 0.7:
            logger.warning(f"异步执行器队列积压: {executor_stats.get('queue_ratio')*100:.1f}%")
        
        if cache_stats.get("hit_rate", 0) < 70:
            logger.warning(f"设备状态缓存命中率低: {cache_stats.get('hit_rate'):.1f}%")
        
        return performance_report

# 示例用法
async def run_example():
    """运行示例"""
    # 创建优化示例实例
    example = WebSocketOptimizationExample()
    
    # 初始化优化组件
    example.initialize()
    
    try:
        # 模拟设备数据更新
        logger.info("模拟设备数据更新...")
        example.process_device_data("device_001", {
            "temperature": 25.5,
            "humidity": 60.0,
            "battery": 85,
            "timestamp": time.time()
        })
        
        # 等待数据处理
        await asyncio.sleep(1)
        
        # 模拟设备离线
        logger.info("模拟设备离线...")
        example.handle_device_offline("device_002")
        
        # 等待离线处理
        await asyncio.sleep(1)
        
        # 获取用户设备列表
        logger.info("获取用户设备列表...")
        device_list = example.get_user_device_list("user_123")
        logger.info(f"用户设备列表: {json.dumps(device_list, indent=2)}")
        
        # 监控系统性能
        logger.info("监控系统性能...")
        example.monitor_system_performance()
        
    finally:
        # 关闭优化组件
        example.shutdown()

# 启动示例（如果直接运行此文件）
if __name__ == "__main__":
    import json
    try:
        asyncio.run(run_example())
    except KeyboardInterrupt:
        logger.info("示例已停止")

# 在现有代码中集成的建议位置
"""
1. 在应用初始化时（如app.py或__init__.py）:

   from App.Utils.integration_example import WebSocketOptimizationExample
   
   # 创建优化实例
   ws_optimization = WebSocketOptimizationExample(app)
   ws_optimization.initialize()
   
   # 在应用关闭时
   @app.teardown_appcontext
   def shutdown_optimization(exception):
       ws_optimization.shutdown()

2. 在MQTT服务中（mqtt_service.py）:

   from App.Utils.integration_example import WebSocketOptimizationExample
   
   # 获取优化实例
   ws_optimization = WebSocketOptimizationExample()
   
   # 替换原有的设备数据处理逻辑
   def handle_device_message(device_id, data):
       ws_optimization.process_device_data(device_id, data)
   
   # 替换原有的离线处理逻辑
   def handle_device_offline(device_id):
       ws_optimization.handle_device_offline(device_id)

3. 在设备状态监控中（device_status_monitor.py）:

   from App.Utils.integration_example import WebSocketOptimizationExample
   
   # 获取优化实例
   ws_optimization = WebSocketOptimizationExample()
   
   # 使用缓存获取设备状态
   def get_device_status_summary():
       # 使用缓存代替直接查询数据库
       online_count = 0
       offline_count = 0
       
       # 这里可以实现更高效的统计逻辑
       # ...

4. 在应用中使用优化后的WebSocket服务:

   # 直接导入和使用优化后的WebSocket服务
   from App.Services.optimized_websocket_service import (
       push_to_user,
       push_to_users,
       broadcast_message
   )
   
   # 直接调用优化的推送函数
   push_to_user(user_id, message_type, data, use_batch=False)
"""