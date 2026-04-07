"""
后台任务服务 - 解决WebSocket推送延迟问题
"""
import threading
import queue
import time
import logging
from typing import Callable

logger = logging.getLogger(__name__)

# 全局任务队列
task_queue = queue.Queue(maxsize=1000)
task_worker_running = False

def _task_worker():
    """后台任务工作线程"""
    global task_worker_running
    task_worker_running = True
    
    while task_worker_running:
        try:
            # 获取任务（超时1秒，避免永久阻塞）
            task_func = task_queue.get(timeout=1)
            if task_func:
                try:
                    task_func()
                except Exception as e:
                    logger.debug(f"后台任务执行失败: {e}")
                finally:
                    task_queue.task_done()
        except queue.Empty:
            continue
        except Exception:
            pass

def enqueue_task(task_id: str, task_func: Callable) -> bool:
    """
    将任务加入后台队列
    
    Args:
        task_id: 任务ID（用于追踪）
        task_func: 要执行的任务函数
        
    Returns:
        bool: 是否成功加入队列
    """
    global task_worker_running
    
    # 启动工作线程（如果未启动）
    if not task_worker_running:
        worker_thread = threading.Thread(target=_task_worker, daemon=True)
        worker_thread.start()
    
    try:
        task_queue.put(task_func, block=False)
        return True
    except queue.Full:
        logger.warning("任务队列已满")
        return False

def stop_task_worker():
    """停止任务工作线程"""
    global task_worker_running
    task_worker_running = False