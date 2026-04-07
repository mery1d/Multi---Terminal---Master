"""
设备状态监控配置
包含所有设备状态相关的配置参数
"""

class DeviceStatusConfig:
    """设备状态监控配置类"""
    
    # MQTT心跳处理配置
    MQTT_HEARTBEAT_CONFIG = {
        'cache_timeout_hours': 2,           # 缓存超时时间（小时）
        'db_update_interval': 300,          # 数据库更新间隔（秒）
        'status_change_db_update': True,    # 状态变化时立即更新数据库
        'heartbeat_history_save': True      # 是否保存心跳历史数据
    }
    
    # 设备状态监控器配置
    MONITOR_CONFIG = {
        'heartbeat_timeout': 30,           # 心跳超时时间（秒）
        'check_interval': 15,               # 检查间隔（秒）
        'buffer_time': 10,                  # 缓冲时间（秒）
        'new_device_protection_minutes': 2, # 新设备保护期（分钟）
        'max_offline_notification': 3       # 最大离线通知次数
    }
    
    # WebSocket推送配置
    WEBSOCKET_CONFIG = {
        'enable_realtime_push': True,       # 启用实时推送
        'push_batch_size': 10,              # 批量推送大小
        'push_interval': 1,                 # 推送间隔（秒）
        'retry_times': 3                    # 重试次数
    }
    
    # 性能优化配置
    PERFORMANCE_CONFIG = {
        'cache_cleanup_interval': 60,       # 缓存清理间隔（秒）
        'max_cache_size': 1000,             # 最大缓存数量
        'memory_cleanup_hours': 24,         # 内存清理周期（小时）
        'db_connection_pool_size': 20       # 数据库连接池大小
    }
    
    # 日志配置
    LOG_CONFIG = {
        'enable_detailed_log': True,        # 启用详细日志
        'log_heartbeat_interval': 100,      # 心跳日志间隔（次）
        'log_offline_devices': True,        # 记录离线设备
        'log_performance_stats': True       # 记录性能统计
    }

# 配置实例
device_status_config = DeviceStatusConfig()