"""
设备状态缓存服务
提供高性能的设备状态缓存、批量更新和实时同步功能，减少数据库访问
"""
import time
import logging
import threading
from collections import defaultdict, deque
from datetime import datetime, timedelta

logger = logging.getLogger(__name__)
logger.disabled = True

class DeviceStatus:
    """设备状态数据结构"""
    def __init__(self, device_id, status_data):
        self.device_id = device_id
        self.status_data = status_data  # 设备状态数据
        self.last_updated = time.time()  # 最后更新时间戳
        self.is_online = status_data.get('is_online', False)  # 在线状态
        self.last_seen = status_data.get('last_seen', self.last_updated)  # 最后活跃时间
        self.version = 1  # 版本号，用于乐观锁
        self.is_dirty = False  # 是否需要持久化
    
    def update(self, status_data):
        """更新设备状态"""
        # 检查是否有实际变化
        has_changes = False
        for key, value in status_data.items():
            if key not in self.status_data or self.status_data[key] != value:
                self.status_data[key] = value
                has_changes = True
        
        # 更新特殊字段
        if 'is_online' in status_data:
            self.is_online = status_data['is_online']
        if 'last_seen' in status_data:
            self.last_seen = status_data['last_seen']
        
        if has_changes:
            self.last_updated = time.time()
            self.version += 1
            self.is_dirty = True
        
        return has_changes
    
    def to_dict(self):
        """转换为字典格式"""
        result = self.status_data.copy()
        result.update({
            'device_id': self.device_id,
            'last_updated': self.last_updated,
            'is_online': self.is_online,
            'last_seen': self.last_seen,
            'version': self.version,
        })
        return result
    
    def is_stale(self, max_age=30):
        """检查状态是否过期"""
        return time.time() - self.last_updated > max_age

class DeviceStatusCache:
    """
    设备状态缓存，提供以下功能：
    1. 内存优先的设备状态存储
    2. 批量更新和持久化
    3. 缓存过期和自动刷新
    4. 状态变更通知
    5. 性能统计
    """
    _instance = None
    _lock = threading.Lock()
    
    def __new__(cls):
        with cls._lock:
            if cls._instance is None:
                cls._instance = super(DeviceStatusCache, cls).__new__(cls)
                cls._instance._initialize()
        return cls._instance
    
    def _initialize(self):
        """初始化缓存"""
        # 设备状态缓存 {device_id: DeviceStatus}
        self.cache = {}
        self.cache_lock = threading.RLock()  # 可重入锁
        
        # 用户设备映射 {user_id: set(device_ids)}
        self.user_devices = defaultdict(set)
        self.user_devices_lock = threading.Lock()
        
        # 批量持久化配置
        self.persist_batch_size = 50  # 批量持久化大小
        self.persist_interval = 2  # 持久化间隔（秒）
        self.dirty_devices = set()  # 需要持久化的设备ID集合
        self.dirty_lock = threading.Lock()
        
        # 缓存过期配置
        self.cache_ttl = 3600  # 缓存过期时间（秒）
        self.stale_check_interval = 60  # 过期检查间隔（秒）
        
        # 状态变更监听器
        self.status_listeners = []
        self.listeners_lock = threading.Lock()
        
        # 性能统计
        self.stats = {
            'hits': 0,
            'misses': 0,
            'updates': 0,
            'persists': 0,
            'evictions': 0,
            'query_latency': 0,
        }
        self.stats_lock = threading.Lock()
        
        # 初始化持久化和清理线程
        self.running = False
        self.persist_thread = None
        self.cleanup_thread = None
        self.db_provider = None  # 数据库提供者，需要在启动时设置
    
    def set_db_provider(self, db_provider):
        """设置数据库提供者"""
        self.db_provider = db_provider
    
    def start(self):
        """启动缓存服务"""
        if self.running:
            return
        
        self.running = True
        
        # 启动持久化线程
        self.persist_thread = threading.Thread(
            target=self._persist_worker,
            daemon=True,
            name="DeviceStatusPersistThread"
        )
        self.persist_thread.start()
        
        # 启动清理线程
        self.cleanup_thread = threading.Thread(
            target=self._cleanup_worker,
            daemon=True,
            name="DeviceStatusCleanupThread"
        )
        self.cleanup_thread.start()
        
        logger.info("设备状态缓存服务已启动")
    
    def stop(self):
        """停止缓存服务"""
        if not self.running:
            return
        
        self.running = False
        
        # 等待线程结束
        if self.persist_thread:
            self.persist_thread.join(timeout=5.0)
        if self.cleanup_thread:
            self.cleanup_thread.join(timeout=5.0)
        
        # 最后持久化一次
        self._persist_dirty_devices()
        
        logger.info("设备状态缓存服务已停止")
    
    def get_device_status(self, device_id, refresh_if_stale=False):
        """
        获取设备状态
        
        Args:
            device_id: 设备ID
            refresh_if_stale: 如果缓存过期，是否从数据库刷新
        
        Returns:
            DeviceStatus或None: 设备状态对象或None（如果不存在）
        """
        start_time = time.time()
        
        with self.cache_lock:
            # 检查缓存是否命中
            if device_id in self.cache:
                device_status = self.cache[device_id]
                
                # 检查是否过期
                if refresh_if_stale and device_status.is_stale():
                    # 缓存过期，从数据库刷新
                    self._refresh_device_status(device_id)
                    device_status = self.cache.get(device_id)
                
                # 更新统计
                with self.stats_lock:
                    self.stats['hits'] += 1
                    self.stats['query_latency'] = (
                        self.stats['query_latency'] * 0.9 + (time.time() - start_time) * 0.1
                    )
                
                return device_status
            
            # 缓存未命中，更新统计
            with self.stats_lock:
                self.stats['misses'] += 1
                self.stats['query_latency'] = (
                    self.stats['query_latency'] * 0.9 + (time.time() - start_time) * 0.1
                )
        
        # 从数据库加载
        if refresh_if_stale:
            self._refresh_device_status(device_id)
            with self.cache_lock:
                return self.cache.get(device_id)
        
        return None
    
    def get_devices_status(self, device_ids, refresh_if_stale=False):
        """
        批量获取设备状态
        
        Args:
            device_ids: 设备ID列表
            refresh_if_stale: 如果缓存过期，是否从数据库刷新
        
        Returns:
            dict: {device_id: DeviceStatus}
        """
        result = {}
        devices_to_refresh = []
        
        start_time = time.time()
        
        # 先检查缓存
        with self.cache_lock:
            for device_id in device_ids:
                if device_id in self.cache:
                    device_status = self.cache[device_id]
                    if refresh_if_stale and device_status.is_stale():
                        devices_to_refresh.append(device_id)
                    else:
                        result[device_id] = device_status
                else:
                    devices_to_refresh.append(device_id)
        
        # 统计缓存命中情况
        hits = len(result)
        misses = len(devices_to_refresh)
        with self.stats_lock:
            self.stats['hits'] += hits
            self.stats['misses'] += misses
            self.stats['query_latency'] = (
                self.stats['query_latency'] * 0.9 + (time.time() - start_time) * 0.1
            )
        
        # 批量刷新缓存
        if devices_to_refresh:
            self._refresh_devices_status(devices_to_refresh)
            
            # 再次检查缓存
            with self.cache_lock:
                for device_id in devices_to_refresh:
                    if device_id in self.cache:
                        result[device_id] = self.cache[device_id]
        
        return result
    
    def get_user_devices_status(self, user_id, refresh_if_stale=False):
        """
        获取用户所有设备的状态
        
        Args:
            user_id: 用户ID
            refresh_if_stale: 如果缓存过期，是否从数据库刷新
        
        Returns:
            dict: {device_id: DeviceStatus}
        """
        # 获取用户的设备ID列表
        with self.user_devices_lock:
            device_ids = list(self.user_devices.get(user_id, set()))
        
        # 如果设备ID列表为空，尝试从数据库加载
        if not device_ids and self.db_provider:
            device_ids = self.db_provider.get_user_device_ids(user_id)
            
            # 更新用户设备映射
            with self.user_devices_lock:
                self.user_devices[user_id] = set(device_ids)
        
        # 批量获取设备状态
        return self.get_devices_status(device_ids, refresh_if_stale)
    
    def update_device_status(self, device_id, status_data):
        """
        更新设备状态
        
        Args:
            device_id: 设备ID
            status_data: 设备状态数据
        
        Returns:
            bool: 是否有实际更新
        """
        has_changes = False
        
        with self.cache_lock:
            if device_id in self.cache:
                # 设备已在缓存中，更新状态
                has_changes = self.cache[device_id].update(status_data)
            else:
                # 设备不在缓存中，创建新的状态对象
                self.cache[device_id] = DeviceStatus(device_id, status_data)
                has_changes = True
        
        # 如果有更新，标记为脏数据并通知监听器
        if has_changes:
            # 更新统计
            with self.stats_lock:
                self.stats['updates'] += 1
            
            # 标记为脏数据
            with self.dirty_lock:
                self.dirty_devices.add(device_id)
            
            # 通知状态变更
            self._notify_status_change(device_id, status_data)
        
        return has_changes
    
    def batch_update_device_status(self, device_status_map):
        """
        批量更新设备状态
        
        Args:
            device_status_map: {device_id: status_data}
        
        Returns:
            int: 更新的设备数量
        """
        updated_count = 0
        changed_devices = []
        
        with self.cache_lock:
            for device_id, status_data in device_status_map.items():
                if device_id in self.cache:
                    if self.cache[device_id].update(status_data):
                        updated_count += 1
                        changed_devices.append((device_id, status_data))
                else:
                    self.cache[device_id] = DeviceStatus(device_id, status_data)
                    updated_count += 1
                    changed_devices.append((device_id, status_data))
        
        # 更新统计
        if updated_count > 0:
            with self.stats_lock:
                self.stats['updates'] += updated_count
            
            # 标记为脏数据
            with self.dirty_lock:
                self.dirty_devices.update(device_id for device_id, _ in changed_devices)
            
            # 通知状态变更
            for device_id, status_data in changed_devices:
                self._notify_status_change(device_id, status_data)
        
        return updated_count
    
    def register_status_listener(self, listener_func):
        """
        注册状态变更监听器
        
        Args:
            listener_func: 监听函数，接收(device_id, status_data)参数
        """
        with self.listeners_lock:
            self.status_listeners.append(listener_func)
            logger.info(f"已注册设备状态监听器，当前监听器数量: {len(self.status_listeners)}")
    
    def unregister_status_listener(self, listener_func):
        """
        注销状态变更监听器
        
        Args:
            listener_func: 监听函数
        """
        with self.listeners_lock:
            if listener_func in self.status_listeners:
                self.status_listeners.remove(listener_func)
                logger.info(f"已注销设备状态监听器，当前监听器数量: {len(self.status_listeners)}")
    
    def _notify_status_change(self, device_id, status_data):
        """通知状态变更"""
        with self.listeners_lock:
            # 复制监听器列表，避免在迭代时修改
            listeners = self.status_listeners.copy()
        
        # 异步通知所有监听器
        for listener in listeners:
            try:
                # 注意：这里应该使用异步执行来避免阻塞
                # 为了简化，这里直接调用，但实际应用中应使用异步执行器
                listener(device_id, status_data)
            except Exception as e:
                logger.error(f"设备状态监听器执行失败: {str(e)}")
    
    def _refresh_device_status(self, device_id):
        """从数据库刷新设备状态"""
        if not self.db_provider:
            return
        
        try:
            # 从数据库加载设备状态
            status_data = self.db_provider.get_device_status(device_id)
            if status_data:
                # 更新缓存
                with self.cache_lock:
                    self.cache[device_id] = DeviceStatus(device_id, status_data)
                
                logger.debug(f"设备状态已从数据库刷新: {device_id}")
        except Exception as e:
            logger.error(f"从数据库刷新设备状态失败: {str(e)}")
    
    def _refresh_devices_status(self, device_ids):
        """批量从数据库刷新设备状态"""
        if not self.db_provider or not device_ids:
            return
        
        try:
            # 批量从数据库加载设备状态
            status_map = self.db_provider.get_devices_status(device_ids)
            
            # 更新缓存
            with self.cache_lock:
                for device_id, status_data in status_map.items():
                    self.cache[device_id] = DeviceStatus(device_id, status_data)
            
            logger.debug(f"已批量刷新设备状态: {len(status_map)}个设备")
        except Exception as e:
            logger.error(f"批量从数据库刷新设备状态失败: {str(e)}")
    
    def _persist_dirty_devices(self):
        """持久化脏数据到数据库"""
        if not self.db_provider:
            return
        
        # 获取需要持久化的设备ID
        with self.dirty_lock:
            if not self.dirty_devices:
                return
            
            # 取出一部分脏数据进行持久化
            device_ids = list(self.dirty_devices)[:self.persist_batch_size]
            # 从脏集合中移除这些设备ID
            self.dirty_devices -= set(device_ids)
        
        # 获取设备状态数据
        status_map = {}
        with self.cache_lock:
            for device_id in device_ids:
                if device_id in self.cache:
                    device_status = self.cache[device_id]
                    status_map[device_id] = device_status.to_dict()
                    # 清除脏标记
                    device_status.is_dirty = False
        
        # 批量持久化到数据库
        try:
            if status_map:
                self.db_provider.batch_update_devices_status(status_map)
                
                # 更新统计
                with self.stats_lock:
                    self.stats['persists'] += len(status_map)
                
                logger.debug(f"已持久化设备状态: {len(status_map)}个设备")
        except Exception as e:
            logger.error(f"持久化设备状态失败: {str(e)}")
            
            # 重新标记为脏数据
            with self.dirty_lock:
                self.dirty_devices.update(device_ids)
    
    def _persist_worker(self):
        """持久化工作线程"""
        while self.running:
            try:
                # 定期持久化脏数据
                self._persist_dirty_devices()
                
                # 休眠指定间隔
                time.sleep(self.persist_interval)
            except Exception as e:
                logger.error(f"持久化工作线程异常: {str(e)}")
                # 短暂休眠后继续
                time.sleep(1)
    
    def _cleanup_worker(self):
        """清理工作线程"""
        while self.running:
            try:
                # 清理过期的缓存项
                self._cleanup_stale_cache()
                
                # 休眠指定间隔
                time.sleep(self.stale_check_interval)
            except Exception as e:
                logger.error(f"清理工作线程异常: {str(e)}")
                # 短暂休眠后继续
                time.sleep(1)
    
    def _cleanup_stale_cache(self):
        """清理过期的缓存项"""
        current_time = time.time()
        evict_count = 0
        
        with self.cache_lock:
            # 找出所有过期的缓存项
            to_evict = [
                device_id for device_id, device_status in self.cache.items()
                if (current_time - device_status.last_updated > self.cache_ttl and 
                    not device_status.is_dirty)  # 不清理未持久化的脏数据
            ]
            
            # 移除过期的缓存项
            for device_id in to_evict:
                del self.cache[device_id]
                evict_count += 1
        
        # 更新统计
        if evict_count > 0:
            with self.stats_lock:
                self.stats['evictions'] += evict_count
            
            logger.debug(f"已清理过期缓存项: {evict_count}个")
    
    def get_cache_stats(self):
        """获取缓存统计信息"""
        with self.stats_lock, self.cache_lock, self.dirty_lock:
            stats = self.stats.copy()
            stats.update({
                'cache_size': len(self.cache),
                'dirty_count': len(self.dirty_devices),
                'hit_rate': stats['hits'] / (stats['hits'] + stats['misses']) * 100 if (stats['hits'] + stats['misses']) > 0 else 0,
                'avg_query_latency_ms': stats['query_latency'] * 1000,
            })
            return stats
    
    def clear_cache(self):
        """清空缓存"""
        with self.cache_lock, self.dirty_lock:
            # 先持久化所有脏数据
            self._persist_dirty_devices()
            
            # 清空缓存
            self.cache.clear()
            self.dirty_devices.clear()
        
        logger.info("设备状态缓存已清空")
    
    def warmup_cache(self, device_ids):
        """预热缓存"""
        logger.info(f"开始预热设备状态缓存，设备数量: {len(device_ids)}")
        
        # 分批加载，避免一次性加载过多
        batch_size = 200
        for i in range(0, len(device_ids), batch_size):
            batch = device_ids[i:i+batch_size]
            self._refresh_devices_status(batch)
            
            # 短暂休眠，避免过度负载
            time.sleep(0.1)
        
        logger.info("设备状态缓存预热完成")

# 创建全局缓存实例
device_status_cache = DeviceStatusCache()

# 便捷函数
def get_device_status_cache():
    """便捷函数：获取设备状态缓存实例"""
    return device_status_cache

def get_device_status(device_id, refresh_if_stale=False):
    """便捷函数：获取设备状态"""
    return device_status_cache.get_device_status(device_id, refresh_if_stale)

def update_device_status(device_id, status_data):
    """便捷函数：更新设备状态"""
    return device_status_cache.update_device_status(device_id, status_data)

def batch_update_device_status(device_status_map):
    """便捷函数：批量更新设备状态"""
    return device_status_cache.batch_update_device_status(device_status_map)

def get_user_devices_status(user_id, refresh_if_stale=False):
    """便捷函数：获取用户所有设备的状态"""
    return device_status_cache.get_user_devices_status(user_id, refresh_if_stale)

def start_device_status_cache():
    """便捷函数：启动设备状态缓存服务"""
    device_status_cache.start()

def stop_device_status_cache():
    """便捷函数：停止设备状态缓存服务"""
    device_status_cache.stop()

def get_cache_performance_stats():
    """便捷函数：获取缓存性能统计信息"""
    return device_status_cache.get_cache_stats()