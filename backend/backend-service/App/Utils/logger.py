"""
可控日志系统
提供开关控制的信息输出功能

注意：此模块现已迁移到Python标准logging模块
"""

import logging
import sys

# 配置根日志器
logging.basicConfig(
    level=logging.INFO,
    format='[%(asctime)s] [%(levelname)s] [%(name)s] %(message)s',
    datefmt='%Y-%m-%d %H:%M:%S',
    handlers=[
        logging.StreamHandler(sys.stdout)
    ]
)


class AppLogger:
    """应用日志管理器（向后兼容层）"""
    
    def __init__(self, name="LightLinkStation"):
        # 直接使用标准logging模块的logger
        self.logger = logging.getLogger(name)
        
        # 日志开关（保留向后兼容性）
        self._enabled = True
    
    def set_enabled(self, enabled: bool):
        """设置日志开关（向后兼容）"""
        self._enabled = enabled
        # 注意：在标准logging中，应该通过调整logger级别来控制日志输出
    
    def is_enabled(self) -> bool:
        """获取日志开关状态（向后兼容）"""
        return self._enabled
    
    def info(self, message: str):
        """输出信息日志"""
        if self._enabled:
            self.logger.info(message)
    
    def warning(self, message: str):
        """输出警告日志"""
        if self._enabled:
            self.logger.warning(message)
    
    def error(self, message: str):
        """输出错误日志"""
        if self._enabled:
            self.logger.error(message)
    
    def debug(self, message: str):
        """输出调试日志"""
        if self._enabled:
            self.logger.debug(message)
    
    def isEnabledFor(self, level: int):
        """检查指定日志级别是否启用"""
        if not self._enabled:
            return False
        return self.logger.isEnabledFor(level)

# 创建全局日志实例（向后兼容）
app_logger = AppLogger()

# 便捷函数
def log_info(message: str):
    app_logger.info(message)

def log_warning(message: str):
    app_logger.warning(message)

def log_error(message: str):
    app_logger.error(message)

def log_debug(message: str):
    app_logger.debug(message)

def set_log_enabled(enabled: bool):
    app_logger.set_enabled(enabled)

def is_log_enabled() -> bool:
    return app_logger.is_enabled()