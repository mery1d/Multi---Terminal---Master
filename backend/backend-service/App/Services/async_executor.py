"""
异步任务执行器 - 解决事件循环阻塞问题
"""
# 异步任务执行器 - 优化版
"""
高性能异步任务执行器，专门针对WebSocket推送进行优化
"""
import asyncio
import threading
import concurrent.futures
import logging
from typing import Any, Callable, Awaitable
import time

logger = logging.getLogger(__name__)

class AsyncExecutor:
    """高性能异步任务执行器，避免事件循环阻塞"""
    
    _instance = None
    _lock = threading.Lock()
    
    # 单例模式
    def __new__(cls):
        with cls._lock:
            if cls._instance is None:
                cls._instance = super(AsyncExecutor, cls).__new__(cls)
        return cls._instance
    
    def __init__(self):
        # 确保初始化代码只执行一次
        if not hasattr(self, '_initialized'):
            self._initialized = True
            self._executor = None
            self._loop = None
            self._thread = None
            self._running = False
            self._task_queue = asyncio.Queue(maxsize=1000)  # 限制队列大小，防止内存溢出
            self._start_time = time.time()
            self._total_tasks = 0
            self._failed_tasks = 0
            self._shared_fallback_loop = None  # 共享的降级事件循环
            
    def start(self):
        """启动异步执行器"""
        if self._running:
            return
            
        self._running = True
        self._executor = concurrent.futures.ThreadPoolExecutor(max_workers=20)  # 增加线程池大小，支持更多并发任务
        
        def _run_event_loop():
            """在独立线程中运行事件循环"""
            self._loop = asyncio.new_event_loop()
            asyncio.set_event_loop(self._loop)
            
            # 启动任务处理器
            self._loop.create_task(self._process_tasks())
            
            self._loop.run_forever()
        
        self._thread = threading.Thread(target=_run_event_loop, daemon=True)
        self._thread.start()
        logger.info("高性能异步执行器已启动")
    
    def stop(self):
        """停止异步执行器"""
        if not self._running:
            return
            
        self._running = False
        if self._loop and self._loop.is_running():
            self._loop.call_soon_threadsafe(self._loop.stop)
        if self._executor:
            self._executor.shutdown(wait=False)
        logger.info(f"异步执行器已停止 - 总任务: {self._total_tasks}, 失败任务: {self._failed_tasks}")
    
    async def _process_tasks(self):
        """持续处理任务队列，避免每次推送都创建新的事件循环"""
        while self._running:
            try:
                # 使用超时，以便定期检查running状态
                try:
                    coro, task_id = await asyncio.wait_for(self._task_queue.get(), timeout=0.5)
                except asyncio.TimeoutError:
                    continue
                
                try:
                    await coro
                except Exception as e:
                    self._failed_tasks += 1
                    logger.error(f"任务 {task_id} 执行失败: {e}")
                finally:
                    self._task_queue.task_done()
            except Exception as e:
                logger.error(f"任务处理器异常: {e}")
    
    def run_async(self, coro: Awaitable[Any]) -> Any:
        """
        在独立线程中运行异步协程，避免阻塞主事件循环
        
        Args:
            coro: 要执行的异步协程
            
        Returns:
            协程执行结果
        """
        if not self._running:
            self.start()
            
        def _run_in_thread():
            """在独立线程中运行协程"""
            loop = asyncio.new_event_loop()
            asyncio.set_event_loop(loop)
            try:
                return loop.run_until_complete(coro)
            finally:
                loop.close()
        
        future = self._executor.submit(_run_in_thread)
        try:
            return future.result(timeout=3)  # 减少超时时间，避免长时间阻塞
        except concurrent.futures.TimeoutError:
            future.cancel()
            logger.error("异步任务超时")
            return None
    
    def run_async_fire_and_forget(self, coro: Awaitable[Any], task_name="unnamed", timeout=None):
        """
        异步执行协程，不等待结果（适用于推送通知）
        使用队列机制而非每次创建新线程

        Args:
            coro: 要执行的异步协程
            task_name: 任务名称，用于日志
            timeout: 可选的超时时间（秒）
        """
        if not self._running:
            self.start()
            # 移除不必要的sleep，避免阻塞主线程
            # 使用非阻塞方式初始化，避免每次启动都等待
                
        # 增加任务计数
        self._total_tasks += 1
        task_id = f"{task_name}_{self._total_tasks}"
        
        # 检查队列状态，避免队列积压
        queue_size = self._task_queue.qsize()
        if queue_size > 500:
            logger.warning(f"任务队列积压严重，当前队列大小: {queue_size}")
            # 优化：队列积压时直接使用降级执行，避免等待
            self._fallback_execute(coro, task_id, timeout)
            return
            
        # 将任务放入队列，避免每次创建新的事件循环
        try:
            # 检查_loop是否已初始化，防止竞态条件
            if self._loop is not None:
                # 为队列中的任务应用超时逻辑
                if timeout is not None:
                    # 创建带超时的包装协程
                    async def coro_with_timeout():
                        try:
                            return await asyncio.wait_for(coro, timeout=timeout)
                        except asyncio.TimeoutError:
                            self._failed_tasks += 1
                            logger.warning(f"任务 {task_id} 执行超时 ({timeout}s)")
                            return None
                    
                    # 使用call_soon_threadsafe确保线程安全
                    self._loop.call_soon_threadsafe(
                        lambda: self._task_queue.put_nowait((coro_with_timeout(), task_id))
                    )
                else:
                    # 不使用超时的普通任务
                    self._loop.call_soon_threadsafe(
                        lambda: self._task_queue.put_nowait((coro, task_id))
                    )
            else:
                # 如果_loop仍为None，使用降级方式执行
                logger.warning(f"事件循环尚未初始化，使用降级方式执行任务: {task_id}")
                self._fallback_execute(coro, task_id, timeout)
        except asyncio.QueueFull:
            # 队列满时的降级处理
            logger.warning(f"任务队列已满，使用降级方式执行任务: {task_id}")
            self._fallback_execute(coro, task_id, timeout)
        except Exception as e:
            # 捕获其他可能的异常
            logger.error(f"添加任务到队列失败: {e}")
            self._fallback_execute(coro, task_id, timeout)
    
    def _fallback_execute(self, coro: Awaitable[Any], task_id: str, timeout=None):
        """优化的降级执行策略 - 避免频繁创建事件循环"""
        def _fallback():
            # 复用现有的事件循环（如果可用），避免每次都创建新的
            if hasattr(self, '_shared_fallback_loop') and self._shared_fallback_loop is not None:
                loop = self._shared_fallback_loop
            else:
                loop = asyncio.new_event_loop()
                asyncio.set_event_loop(loop)
                # 存储共享的事件循环供后续任务使用
                self._shared_fallback_loop = loop
                
            try:
                if timeout is not None:
                    # 创建带超时的包装协程
                    async def coro_with_timeout():
                        try:
                            return await asyncio.wait_for(coro, timeout=timeout)
                        except asyncio.TimeoutError:
                            self._failed_tasks += 1
                            logger.warning(f"降级任务 {task_id} 执行超时 ({timeout}s)")
                            return None
                    loop.run_until_complete(coro_with_timeout())
                else:
                    loop.run_until_complete(coro)
            except Exception as e:
                self._failed_tasks += 1
                logger.error(f"降级任务 {task_id} 执行失败: {e}")
                # 发生异常时关闭事件循环，下次将创建新的
                if hasattr(self, '_shared_fallback_loop'):
                    try:
                        self._shared_fallback_loop.close()
                    except:
                        pass
                    self._shared_fallback_loop = None
        
        self._executor.submit(_fallback)

# 全局异步执行器实例
async_executor = AsyncExecutor()

# 便捷函数
def run_async(coro: Awaitable[Any]) -> Any:
    """运行异步协程"""
    return async_executor.run_async(coro)

def run_async_fire_and_forget(coro: Awaitable[Any], task_name="unnamed", timeout=None):
    """异步执行协程，不等待结果，增加任务名称和超时参数"""
    async_executor.run_async_fire_and_forget(coro, task_name, timeout)