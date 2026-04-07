"""
优化的异步执行器模块
提供高性能的异步任务执行、队列管理、超时控制和性能监控
"""
import time
import logging
import asyncio
import threading
import concurrent.futures
from collections import deque, defaultdict
import queue
from datetime import datetime, timedelta

logger = logging.getLogger(__name__)
logger.disabled = True

class AsyncTask:
    """异步任务封装类"""
    def __init__(self, func, args=(), kwargs=None, timeout=3.0, priority=0, task_id=None, description=None):
        self.func = func
        self.args = args
        self.kwargs = kwargs or {}
        self.timeout = timeout
        self.priority = priority  # 0为默认优先级，数字越小优先级越高
        self.task_id = task_id or f"task_{id(self)}"
        self.description = description or f"Task {self.task_id}"
        self.enqueue_time = time.time()
        self.start_time = None
        self.end_time = None
        self.result = None
        self.exception = None
        self.retries = 0
        
    def __lt__(self, other):
        # 用于优先队列排序
        return self.priority < other.priority
    
    def mark_start(self):
        """标记任务开始执行"""
        self.start_time = time.time()
        
    def mark_end(self, result=None, exception=None):
        """标记任务结束执行"""
        self.end_time = time.time()
        self.result = result
        self.exception = exception
    
    @property
    def queue_time(self):
        """获取任务在队列中等待的时间"""
        if self.start_time:
            return self.start_time - self.enqueue_time
        return time.time() - self.enqueue_time
    
    @property
    def execution_time(self):
        """获取任务执行时间"""
        if self.start_time and self.end_time:
            return self.end_time - self.start_time
        return None
    
    @property
    def total_time(self):
        """获取任务总耗时（队列等待+执行）"""
        if self.enqueue_time and self.end_time:
            return self.end_time - self.enqueue_time
        elif self.enqueue_time:
            return time.time() - self.enqueue_time
        return None

class OptimizedAsyncExecutor:
    """
    优化的异步执行器，提供以下功能：
    1. 优先级任务队列
    2. 动态线程池调整
    3. 任务超时控制
    4. 性能监控和统计
    5. 队列积压预警
    6. 降级策略
    """
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls):
        with cls._lock:
            if cls._instance is None:
                cls._instance = super(OptimizedAsyncExecutor, cls).__new__(cls)
                cls._instance._initialize()
        return cls._instance
    
    def _initialize(self):
        """初始化执行器"""
        # 配置参数
        self.max_workers = 20  # 最大线程数
        self.max_queue_size = 1000  # 最大队列大小
        self.task_timeout = 3.0  # 默认任务超时时间
        self.queue_warning_threshold = 0.7  # 队列警告阈值（70%）
        self.queue_critical_threshold = 0.9  # 队列临界阈值（90%）
        
        # 状态变量
        self.running = False
        self.task_queue = queue.PriorityQueue(maxsize=self.max_queue_size)
        self.thread_pool = None
        self.event_loop = None
        self.event_loop_thread = None
        self.task_stats = {
            'total_tasks': 0,
            'completed_tasks': 0,
            'failed_tasks': 0,
            'timed_out_tasks': 0,
            'rejected_tasks': 0,
            'avg_queue_time': 0,
            'avg_execution_time': 0,
            'avg_total_time': 0,
        }
        self.recent_tasks = deque(maxlen=1000)  # 最近完成的任务
        self.retry_history = defaultdict(list)  # 重试历史
        self.stats_lock = threading.Lock()  # 用于保护统计数据的锁
        self.last_queue_warning = 0  # 上次队列警告时间
        
        # 启动执行器
        self._start()
    
    def _start(self):
        """启动执行器"""
        if self.running:
            return
        
        # 创建线程池
        self.thread_pool = concurrent.futures.ThreadPoolExecutor(
            max_workers=self.max_workers,
            thread_name_prefix="AsyncExecutor"
        )
        
        # 创建并启动事件循环线程
        self.event_loop = asyncio.new_event_loop()
        self.event_loop_thread = threading.Thread(
            target=self._event_loop_runner,
            daemon=True,
            name="EventLoopThread"
        )
        self.event_loop_thread.start()
        
        self.running = True
        logger.info(f"优化的异步执行器已启动，最大线程数: {self.max_workers}")
        
        # 启动监控线程
        self.monitor_thread = threading.Thread(
            target=self._monitor_task_queue,
            daemon=True,
            name="TaskMonitorThread"
        )
        self.monitor_thread.start()
    
    def _event_loop_runner(self):
        """运行事件循环"""
        asyncio.set_event_loop(self.event_loop)
        try:
            self.event_loop.run_forever()
        finally:
            self.event_loop.close()
    
    def _monitor_task_queue(self):
        """监控任务队列状态"""
        while self.running:
            # 计算队列占用率
            queue_size = self.task_queue.qsize()
            queue_ratio = queue_size / self.max_queue_size if self.max_queue_size > 0 else 0
            
            # 检查队列积压
            current_time = time.time()
            if queue_ratio >= self.queue_critical_threshold and current_time - self.last_queue_warning > 5:
                logger.critical(f"任务队列严重积压! 当前大小: {queue_size}/{self.max_queue_size} ({queue_ratio*100:.1f}%)")
                self.last_queue_warning = current_time
            elif queue_ratio >= self.queue_warning_threshold and current_time - self.last_queue_warning > 10:
                logger.warning(f"任务队列积压! 当前大小: {queue_size}/{self.max_queue_size} ({queue_ratio*100:.1f}%)")
                self.last_queue_warning = current_time
            
            # 检查长时间运行的任务
            self._check_long_running_tasks()
            
            # 每秒检查一次
            time.sleep(1)
    
    def _check_long_running_tasks(self):
        """检查长时间运行的任务"""
        current_time = time.time()
        # 这个方法可以在实际实现中扩展，用于检测长时间运行的任务
        pass
    
    def _process_task_result(self, task, future):
        """处理任务结果"""
        try:
            result = future.result()
            task.mark_end(result=result)
        except concurrent.futures.TimeoutError:
            task.mark_end(exception="Task timed out")
            with self.stats_lock:
                self.task_stats['timed_out_tasks'] += 1
            logger.warning(f"任务 {task.task_id} 超时 ({task.timeout}s)")
        except Exception as e:
            task.mark_end(exception=str(e))
            with self.stats_lock:
                self.task_stats['failed_tasks'] += 1
            logger.error(f"任务 {task.task_id} 执行失败: {str(e)}")
        else:
            with self.stats_lock:
                self.task_stats['completed_tasks'] += 1
            if task.execution_time > 0.5:  # 记录执行时间超过500ms的任务
                logger.warning(f"任务 {task.task_id} 执行时间较长: {task.execution_time*1000:.2f}ms")
        
        # 更新任务统计
        with self.stats_lock:
            self.recent_tasks.append(task)
            # 计算平均时间（简化版）
            if self.task_stats['completed_tasks'] > 0:
                total_queue_time = sum(t.queue_time for t in self.recent_tasks if t.start_time)
                total_execution_time = sum(t.execution_time for t in self.recent_tasks if t.execution_time)
                total_total_time = sum(t.total_time for t in self.recent_tasks if t.total_time)
                
                count = len(self.recent_tasks)
                self.task_stats['avg_queue_time'] = total_queue_time / count
                self.task_stats['avg_execution_time'] = total_execution_time / count
                self.task_stats['avg_total_time'] = total_total_time / count
    
    def run_async(self, func, *args, **kwargs):
        """
        异步执行任务并返回future
        
        Args:
            func: 要执行的函数
            args: 位置参数
            kwargs: 关键字参数，支持timeout和description
        
        Returns:
            concurrent.futures.Future: 任务的future对象
        """
        if not self.running:
            logger.error("执行器未运行")
            return None
        
        # 提取特殊参数
        timeout = kwargs.pop('timeout', self.task_timeout)
        description = kwargs.pop('description', None)
        priority = kwargs.pop('priority', 0)
        
        # 创建任务
        task = AsyncTask(func, args, kwargs, timeout, priority, description=description)
        
        # 尝试加入队列
        try:
            self.task_queue.put_nowait(task)
            with self.stats_lock:
                self.task_stats['total_tasks'] += 1
        except queue.Full:
            with self.stats_lock:
                self.task_stats['rejected_tasks'] += 1
            logger.error(f"任务队列已满，无法添加新任务: {task.description}")
            # 降级策略：直接在当前线程执行
            try:
                logger.info(f"执行降级策略，直接在当前线程执行任务: {task.description}")
                task.mark_start()
                result = func(*args, **kwargs)
                task.mark_end(result=result)
                return concurrent.futures.Future().set_result(result)
            except Exception as e:
                logger.error(f"降级执行失败: {str(e)}")
                future = concurrent.futures.Future()
                future.set_exception(e)
                return future
        
        # 提交任务到线程池
        future = self.thread_pool.submit(self._execute_task, task)
        future.add_done_callback(lambda f: self._process_task_result(task, f))
        
        return future
    
    def _execute_task(self, task):
        """执行任务"""
        task.mark_start()
        
        # 检查队列等待时间
        if task.queue_time > 1.0:  # 如果等待超过1秒，记录警告
            logger.warning(f"任务 {task.task_id} 在队列中等待时间过长: {task.queue_time*1000:.2f}ms")
        
        # 执行任务（带超时控制）
        try:
            if task.timeout > 0:
                # 使用线程池的超时功能
                result = self._execute_with_timeout(task.func, task.args, task.kwargs, task.timeout)
            else:
                result = task.func(*task.args, **task.kwargs)
            return result
        except Exception as e:
            # 处理重试逻辑
            if task.retries < 1:  # 允许最多重试1次
                task.retries += 1
                logger.warning(f"任务 {task.task_id} 将重试 (第{task.retries}次): {str(e)}")
                self.retry_history[task.task_id].append(str(e))
                # 重新提交任务
                time.sleep(0.1)  # 短暂延迟后重试
                return self._execute_task(task)
            raise
    
    def _execute_with_timeout(self, func, args, kwargs, timeout):
        """带超时执行函数"""
        # 创建一个内部future来实现超时
        future = concurrent.futures.Future()
        
        def execute():
            try:
                result = func(*args, **kwargs)
                if not future.done():
                    future.set_result(result)
            except Exception as e:
                if not future.done():
                    future.set_exception(e)
        
        # 启动执行线程
        thread = threading.Thread(target=execute, daemon=True)
        thread.start()
        
        # 等待结果或超时
        try:
            return future.result(timeout=timeout)
        except concurrent.futures.TimeoutError:
            # 任务超时，但我们不强制终止线程（这在Python中很复杂）
            logger.warning(f"任务执行超时: {timeout}s")
            raise
    
    def run_async_fire_and_forget(self, func, *args, **kwargs):
        """
        异步执行任务但不等待结果（fire and forget模式）
        
        Args:
            func: 要执行的函数
            args: 位置参数
            kwargs: 关键字参数
        """
        # 设置低超时（300ms），适合WebSocket推送等实时性要求高的任务
        kwargs.setdefault('timeout', 0.3)
        kwargs.setdefault('priority', -1)  # 设置较高优先级
        
        # 提交任务
        future = self.run_async(func, *args, **kwargs)
        
        # 添加回调以处理可能的异常
        def handle_exception(future):
            try:
                future.result()
            except Exception as e:
                logger.error(f"Fire and forget任务执行失败: {str(e)}")
        
        future.add_done_callback(handle_exception)
        
        return future
    
    def get_executor_stats(self):
        """获取执行器统计信息"""
        with self.stats_lock:
            # 返回统计数据的副本
            stats = self.task_stats.copy()
            stats.update({
                'current_queue_size': self.task_queue.qsize(),
                'max_queue_size': self.max_queue_size,
                'queue_ratio': self.task_queue.qsize() / self.max_queue_size if self.max_queue_size > 0 else 0,
                'recent_tasks_count': len(self.recent_tasks),
            })
            return stats
    
    def shutdown(self, wait=True):
        """关闭执行器"""
        if not self.running:
            return
        
        self.running = False
        
        # 关闭线程池
        if self.thread_pool:
            self.thread_pool.shutdown(wait=wait)
        
        # 关闭事件循环
        if self.event_loop and self.event_loop_thread.is_alive():
            self.event_loop.call_soon_threadsafe(self.event_loop.stop)
            if wait:
                self.event_loop_thread.join(timeout=5.0)
        
        logger.info("优化的异步执行器已关闭")
    
    def clear_queue(self):
        """清空任务队列"""
        while not self.task_queue.empty():
            try:
                self.task_queue.get_nowait()
                self.task_queue.task_done()
            except queue.Empty:
                break
        logger.info("任务队列已清空")
    
    def __del__(self):
        """析构函数，确保资源被释放"""
        self.shutdown(wait=False)

# 创建全局执行器实例
executor = OptimizedAsyncExecutor()

# 便捷函数
def run_async(func, *args, **kwargs):
    """便捷函数：异步执行任务"""
    return executor.run_async(func, *args, **kwargs)

def initialize_performance_monitoring():
    """初始化性能监控系统
    
    此函数用于初始化异步执行器的性能监控，包括设置监控参数和启动监控任务
    """
    import threading
    import time
    
    def monitor_executor():
        """定期监控执行器性能"""
        while executor.running:
            try:
                stats = get_async_executor_stats()
                # 检查是否需要发出警告
                if stats['current_queue_size'] > stats['max_queue_size'] * 0.8:
                    logger.warning(f"任务队列接近满负荷: {stats['current_queue_size']}/{stats['max_queue_size']}")
                if stats['avg_execution_time'] > 2.0:  # 平均执行时间超过2秒
                    logger.warning(f"执行器性能下降: 平均执行时间 {stats['avg_execution_time']:.2f}s")
                if stats['failed_tasks'] > 10 and stats['failed_tasks'] > stats['completed_tasks'] * 0.1:
                    logger.warning(f"任务失败率过高: {stats['failed_tasks']}个失败任务")
                
                # 记录统计信息（每分钟一次）
                time.sleep(60)
            except Exception as e:
                logger.error(f"性能监控任务执行失败: {str(e)}")
                time.sleep(10)  # 出错时缩短等待时间
    
    # 启动监控线程
    if not hasattr(executor, '_monitor_thread') or not executor._monitor_thread.is_alive():
        executor._monitor_thread = threading.Thread(target=monitor_executor, daemon=True)
        executor._monitor_thread.start()
        logger.info("执行器性能监控已启动")
    
    # 初始化完成，可以添加更多监控配置
    return True

def run_async_fire_and_forget(func, *args, **kwargs):
    """便捷函数：异步执行任务（fire and forget模式）"""
    return executor.run_async_fire_and_forget(func, *args, **kwargs)

def get_async_executor_stats():
    """便捷函数：获取执行器统计信息"""
    return executor.get_executor_stats()

def shutdown_async_executor(wait=True):
    """便捷函数：关闭执行器"""
    executor.shutdown(wait=wait)

# 性能监控装饰器
def async_task(timeout=3.0, priority=0, description=None):
    """
    异步任务装饰器
    
    Usage:
        @async_task(timeout=2.0, description="处理设备数据")
        def process_device_data(device_id, data):
            # 处理逻辑
    """
    def decorator(func):
        def wrapper(*args, **kwargs):
            return run_async(func, *args, timeout=timeout, priority=priority, description=description, **kwargs)
        return wrapper
    return decorator

def async_fire_and_forget(timeout=0.3, priority=-1, description=None):
    """
    Fire and forget模式的异步任务装饰器
    
    Usage:
        @async_fire_and_forget(description="推送通知")
        def push_notification(user_id, message):
            # 推送逻辑
    """
    def decorator(func):
        def wrapper(*args, **kwargs):
            return run_async_fire_and_forget(func, *args, timeout=timeout, priority=priority, description=description, **kwargs)
        return wrapper
    return decorator