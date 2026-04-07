"""
数据库工具模块
提供数据库连接池配置、优化的数据库操作方法和重试机制
"""
import time
import logging
from functools import wraps
from datetime import datetime, timedelta

logger = logging.getLogger(__name__)
logger.disabled = True

class DatabaseConfig:
    """数据库配置类，统一管理数据库连接池设置"""
    # 基础配置
    POOL_SIZE = 20  # 连接池大小
    MAX_OVERFLOW = 20  # 最大溢出连接数
    POOL_TIMEOUT = 5  # 连接超时时间（秒）
    POOL_RECYCLE = 1800  # 连接回收时间（秒）
    POOL_PRE_PING = True  # 连接前检查可用性
    
    # 连接参数
    CONNECT_TIMEOUT = 3  # 连接超时时间
    READ_TIMEOUT = 5  # 读取超时
    WRITE_TIMEOUT = 5  # 写入超时
    
    @staticmethod
    def get_engine_options():
        """获取SQLAlchemy引擎选项配置"""
        return {
            'pool_size': DatabaseConfig.POOL_SIZE,
            'max_overflow': DatabaseConfig.MAX_OVERFLOW,
            'pool_timeout': DatabaseConfig.POOL_TIMEOUT,
            'pool_recycle': DatabaseConfig.POOL_RECYCLE,
            'pool_pre_ping': DatabaseConfig.POOL_PRE_PING,
            'connect_args': {
                'connect_timeout': DatabaseConfig.CONNECT_TIMEOUT,
                'read_timeout': DatabaseConfig.READ_TIMEOUT,
                'write_timeout': DatabaseConfig.WRITE_TIMEOUT,
            }
        }

class DBOperationResult:
    """数据库操作结果封装"""
    def __init__(self, success=False, data=None, error=None, retries=0):
        self.success = success
        self.data = data
        self.error = error
        self.retries = retries
        self.execution_time = None

class DatabaseManager:
    """数据库管理器，提供优化的数据库操作方法"""
    
    # 操作缓存，用于减少重复查询
    _query_cache = {}
    _cache_ttl = 2  # 缓存默认有效期（秒）
    _cache_lock = {}  # 用于缓存的锁
    
    @classmethod
    def configure_database(cls, app):
        """配置Flask应用的数据库连接"""
        # 应用数据库连接池配置
        app.config['SQLALCHEMY_ENGINE_OPTIONS'] = DatabaseConfig.get_engine_options()
        
        # 禁用跟踪修改（提高性能）
        app.config['SQLALCHEMY_TRACK_MODIFICATIONS'] = False
        
        logger.info("数据库连接池配置已应用")
        logger.info(f"连接池大小: {DatabaseConfig.POOL_SIZE}, 最大溢出: {DatabaseConfig.MAX_OVERFLOW}")
        logger.info(f"连接超时: {DatabaseConfig.POOL_TIMEOUT}s, 回收时间: {DatabaseConfig.POOL_RECYCLE}s")
    
    @classmethod
    def execute_with_retry(cls, query_func, retry_count=3, retry_delay=0.1, description="数据库操作"):
        """
        执行数据库操作并添加重试机制
        
        Args:
            query_func: 执行数据库查询的函数
            retry_count: 重试次数
            retry_delay: 初始重试延迟（秒）
            description: 操作描述（用于日志）
        
        Returns:
            DBOperationResult: 操作结果
        """
        result = DBOperationResult()
        start_time = time.time()
        
        for i in range(retry_count):
            try:
                data = query_func()
                result.success = True
                result.data = data
                result.retries = i
                break
            except Exception as e:
                is_last_attempt = (i == retry_count - 1)
                if is_last_attempt:
                    result.error = str(e)
                    logger.error(f"{description}失败（已重试{i+1}次）: {str(e)}")
                else:
                    # 指数退避延迟
                    wait_time = retry_delay * (2 ** i)
                    logger.warning(f"{description}失败，将在{wait_time:.2f}秒后重试（第{i+1}/{retry_count}次）: {str(e)}")
                    time.sleep(wait_time)
        
        # 记录执行时间
        result.execution_time = time.time() - start_time
        
        # 记录性能日志
        if result.execution_time > 0.5:  # 超过500ms的查询需要特别关注
            logger.warning(f"{description}执行时间较长: {result.execution_time*1000:.2f}ms, 重试次数: {result.retries}")
        
        return result
    
    @classmethod
    def cached_query(cls, cache_key, query_func, ttl=None):
        """
        执行缓存查询，避免重复访问数据库
        
        Args:
            cache_key: 缓存键
            query_func: 执行查询的函数
            ttl: 缓存有效期（秒），默认使用类配置
        
        Returns:
            查询结果
        """
        current_time = time.time()
        effective_ttl = ttl if ttl is not None else cls._cache_ttl
        
        # 检查缓存是否有效
        if cache_key in cls._query_cache:
            cached_data, cache_time = cls._query_cache[cache_key]
            if current_time - cache_time < effective_ttl:
                return cached_data
        
        # 缓存失效，执行查询
        result = cls.execute_with_retry(query_func)
        
        # 更新缓存（如果查询成功）
        if result.success:
            cls._query_cache[cache_key] = (result.data, current_time)
        
        return result.data if result.success else None
    
    @classmethod
    def invalidate_cache(cls, cache_key_pattern=None):
        """
        使缓存失效
        
        Args:
            cache_key_pattern: 缓存键模式（字符串或None），如果为None则清除所有缓存
        """
        if cache_key_pattern is None:
            cls._query_cache.clear()
            logger.info("所有数据库查询缓存已清除")
        else:
            # 清除匹配模式的缓存
            keys_to_remove = [key for key in cls._query_cache if cache_key_pattern in key]
            for key in keys_to_remove:
                cls._query_cache.pop(key, None)
            logger.info(f"已清除匹配'{cache_key_pattern}'的{len(keys_to_remove)}个缓存项")
    
    @classmethod
    def get_cache_stats(cls):
        """获取缓存统计信息"""
        return {
            'cache_size': len(cls._query_cache),
            'cache_ttl': cls._cache_ttl
        }

# 装饰器版本
def db_operation(retry_count=3, retry_delay=0.1, description=None):
    """
    数据库操作装饰器，为函数添加重试机制
    
    Usage:
        @db_operation(retry_count=3, description="获取用户信息")
        def get_user(user_id):
            # 数据库操作
    """
    def decorator(func):
        @wraps(func)
        def wrapper(*args, **kwargs):
            op_description = description or func.__name__
            result = DatabaseManager.execute_with_retry(
                lambda: func(*args, **kwargs),
                retry_count=retry_count,
                retry_delay=retry_delay,
                description=op_description
            )
            if result.success:
                return result.data
            else:
                # 可以选择抛出异常或返回默认值
                raise Exception(f"{op_description}失败: {result.error}")
        return wrapper
    return decorator

def cached_db_operation(cache_key_func=None, ttl=None):
    """
    缓存数据库操作装饰器
    
    Usage:
        @cached_db_operation(
            cache_key_func=lambda user_id: f"user_{user_id}",
            ttl=5
        )
        def get_user(user_id):
            # 数据库操作
    """
    def decorator(func):
        @wraps(func)
        def wrapper(*args, **kwargs):
            # 生成缓存键
            if cache_key_func:
                cache_key = cache_key_func(*args, **kwargs)
            else:
                # 默认使用函数名和参数作为缓存键
                cache_key = f"{func.__name__}_{str(args)}_{str(kwargs)}"
            
            # 执行缓存查询
            result = DatabaseManager.cached_query(cache_key, lambda: func(*args, **kwargs), ttl)
            return result
        return wrapper
    return decorator

# 数据库事务上下文管理器
class db_transaction:
    """
    数据库事务上下文管理器，简化事务处理
    
    Usage:
        with db_transaction(db) as transaction:
            # 执行数据库操作
            # 如果发生异常，事务会自动回滚
            # 如果正常完成，事务会自动提交
    """
    def __init__(self, db, auto_commit=True, description="数据库事务"):
        self.db = db
        self.auto_commit = auto_commit
        self.description = description
        self.start_time = None
    
    def __enter__(self):
        self.start_time = time.time()
        logger.debug(f"开始{self.description}")
        return self
    
    def __exit__(self, exc_type, exc_val, exc_tb):
        execution_time = time.time() - self.start_time
        
        if exc_type is not None:
            # 发生异常，回滚事务
            self.db.session.rollback()
            logger.error(f"{self.description}失败，已回滚: {exc_val}, 执行时间: {execution_time*1000:.2f}ms")
            return False  # 不抑制异常
        elif self.auto_commit:
            # 没有异常，提交事务
            try:
                self.db.session.commit()
                logger.debug(f"{self.description}已提交，执行时间: {execution_time*1000:.2f}ms")
            except Exception as e:
                self.db.session.rollback()
                logger.error(f"{self.description}提交失败，已回滚: {e}")
                return False
        
        return True

# 批量操作工具
class BatchOperation:
    """批量数据库操作工具"""
    def __init__(self, db, batch_size=100, flush_interval=10):
        self.db = db
        self.batch_size = batch_size
        self.flush_interval = flush_interval  # 每处理多少批刷新一次
        self.items_processed = 0
        self.batches_processed = 0
        self.start_time = time.time()
    
    def add(self, item):
        """添加项目到批量操作"""
        self.db.session.add(item)
        self.items_processed += 1
        
        # 达到批次大小，刷新会话
        if self.items_processed % self.batch_size == 0:
            self.db.session.flush()
            self.batches_processed += 1
            
            # 定期提交
            if self.batches_processed % self.flush_interval == 0:
                self.db.session.commit()
                execution_time = time.time() - self.start_time
                logger.debug(f"已处理{self.items_processed}条记录，耗时: {execution_time*1000:.2f}ms")
    
    def finish(self):
        """完成批量操作"""
        self.db.session.commit()
        execution_time = time.time() - self.start_time
        logger.info(f"批量操作完成，共处理{self.items_processed}条记录，耗时: {execution_time*1000:.2f}ms")
        return self.items_processed

# 性能监控函数
def log_slow_query(func):
    """
    记录慢查询的装饰器
    """
    @wraps(func)
    def wrapper(*args, **kwargs):
        start_time = time.time()
        result = func(*args, **kwargs)
        execution_time = time.time() - start_time
        
        # 记录超过100ms的查询
        if execution_time > 0.1:
            logger.warning(f"慢查询: {func.__name__} 耗时: {execution_time*1000:.2f}ms")
        
        return result
    return wrapper