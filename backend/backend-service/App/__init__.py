from flask import Flask
from .exts import init_exts
from .urls import *
from .config import *
from flask_cors import CORS

def create_app():
    app = Flask(__name__)

    db_uri_mysql = f'mysql+pymysql://{USERNAME}:{PASSWORD}@{HOSTNAME}:{PORT}/{DATABASE}?charset=utf8'
    app.config['SQLALCHEMY_DATABASE_URI'] = db_uri_mysql
    app.config['SQLALCHEMY_TRACK_MODIFICATIONS'] = False

    # 直接加载 config.py 里的所有配置（包括 SECRET_KEY）
    app.config.from_object(config)

    #允许跨域请求并支持 cookie/session
    CORS(app, supports_credentials=True)

    # 初始化扩展（数据库、mail、redis等）
    init_exts(app=app)

    # 配置标准日志系统
    import logging
    
    # 配置根日志记录器
    root_logger = logging.getLogger()
    root_logger.setLevel(logging.DEBUG)
    
    # 创建控制台处理器
    console_handler = logging.StreamHandler()
    console_handler.setLevel(logging.INFO)
    
    # 设置日志格式
    formatter = logging.Formatter(
        '[%(asctime)s] [%(levelname)s] %(message)s',
        datefmt='%Y-%m-%d %H:%M:%S'
    )
    console_handler.setFormatter(formatter)
    
    # 清空现有的处理器并添加新的控制台处理器
    root_logger.handlers.clear()
    root_logger.addHandler(console_handler)
    
    # 根据配置决定是否启用详细日志
    log_enabled = app.config.get('LOG_ENABLED', True)
    if not log_enabled:
        root_logger.setLevel(logging.CRITICAL + 1)  # 禁用所有日志
    
    # 设置全局日志级别
    app.logger.setLevel(logging.INFO)
    
    # 创建应用专用日志器
    app.logger.info('LightLinkStation应用日志系统已初始化')
    
    # 初始化MQTT服务（统一在init_exts中处理）
    # 从App.Mqtt.mqtt_ext导入的初始化将在init_exts中完成
    
    return app
