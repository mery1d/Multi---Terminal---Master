from datetime import datetime
from .exts import db  # 导入初始化好的 db


# 1. 用户表（User）- 优化命名和字段设计
class User(db.Model):
    __tablename__ = "users"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    username = db.Column(db.String(50), nullable=False, unique=True, index=True)
    password_hash = db.Column(db.String(255), nullable=False)
    email = db.Column(db.String(100), nullable=False, unique=True, index=True)
    is_active = db.Column(db.Boolean, default=True)
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)
    last_login_at = db.Column(db.DateTime)

    # 关联
    device = db.relationship('Device', backref='owner', uselist=False, cascade='all, delete-orphan')
    bind_codes = db.relationship('BindCode', backref='user', lazy='dynamic', cascade='all, delete-orphan')

    def __repr__(self):
        return f'<User {self.username}>'


# 2. 邮箱验证码表（EmailCaptcha）- 优化字段和索引
class EmailCaptcha(db.Model):
    __tablename__ = "email_captchas"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    email = db.Column(db.String(100), nullable=False, index=True)
    code = db.Column(db.String(6), nullable=False)  # 6位验证码
    type = db.Column(db.String(20), nullable=False, default='register')  # register/reset_password
    is_used = db.Column(db.Boolean, default=False)
    expires_at = db.Column(db.DateTime, nullable=False)
    created_at = db.Column(db.DateTime, default=datetime.utcnow)

    # 索引优化
    __table_args__ = (
        db.Index('idx_email_type', 'email', 'type'),
        db.Index('idx_expires_at', 'expires_at'),
    )

    def is_expired(self):
        return datetime.utcnow() > self.expires_at


# 3. 绑定码表（BindCode）- 优化字段和状态管理
class BindCode(db.Model):
    __tablename__ = "bind_codes"
    
    STATUS_PENDING = 0
    STATUS_USED = 1
    STATUS_EXPIRED = 2
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='CASCADE'),
        nullable=False
    )
    code = db.Column(db.String(8), nullable=False, unique=True, index=True)
    status = db.Column(db.Integer, default=STATUS_PENDING)
    expires_at = db.Column(db.DateTime, nullable=False)
    device_mac = db.Column(db.String(17), unique=True)  # MAC地址格式验证
    device_sn = db.Column(db.String(50), unique=True)   # 设备序列号
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    used_at = db.Column(db.DateTime)

    # 索引优化
    __table_args__ = (
        db.Index('idx_code_status', 'code', 'status'),
        db.Index('idx_user_status', 'user_id', 'status'),
        db.Index('idx_expires', 'expires_at'),
    )

    def is_expired(self):
        return datetime.utcnow() > self.expires_at

    def mark_as_used(self):
        self.status = self.STATUS_USED
        self.used_at = datetime.utcnow()


# 4. 设备表（Device）- 优化字段和关系
class Device(db.Model):
    __tablename__ = "devices"
    
    STATUS_OFFLINE = 0
    STATUS_ONLINE = 1
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    device_sn = db.Column(db.String(50), unique=True, nullable=False, index=True)
    device_mac = db.Column(db.String(17), unique=True, nullable=False, index=True)
    device_name = db.Column(db.String(100), default="光联小站")
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='SET NULL'),
        unique=True
    )
    status = db.Column(db.Integer, default=STATUS_OFFLINE)
    offline_reason = db.Column(db.String(255))  # 离线原因
    firmware_version = db.Column(db.String(20))
    ip_address = db.Column(db.String(45))  # IPv4/IPv6支持
    bound_at = db.Column(db.DateTime)
    last_seen_at = db.Column(db.DateTime)
    last_online = db.Column(db.DateTime)  # 最后在线时间
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)

    # 关联
    config = db.relationship('DeviceConfig', backref='device', uselist=False, cascade='all, delete-orphan')
    data_history = db.relationship('DeviceData', backref='device', lazy='dynamic', cascade='all, delete-orphan')

    def __repr__(self):
        return f'<Device {self.device_sn}>'

    @property
    def is_online(self):
        return self.status == self.STATUS_ONLINE


# 5. 设备配置表（DeviceConfig）- 优化字段分组和验证
class DeviceConfig(db.Model):
    __tablename__ = "device_configs"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    device_sn = db.Column(
        db.String(50),
        db.ForeignKey('devices.device_sn', ondelete='CASCADE'),
        nullable=False,
        unique=True
    )

    # 灯光配置
    light_enabled = db.Column(db.Boolean, default=True)
    light_brightness = db.Column(db.Integer, default=50)  # 0-100
    light_mode = db.Column(db.String(20), default="reading")  # reading/movie/sleep
    light_color_temp = db.Column(db.Integer, default=4000)  # 2700-6500K

    # 屏幕配置
    screen_enabled = db.Column(db.Boolean, default=True)
    screen_brightness = db.Column(db.Integer, default=70)  # 0-100
    screen_dim_time = db.Column(db.Integer, default=60)   # 秒
    screen_off_time = db.Column(db.Integer, default=300)  # 秒

    # 传感器配置
    temp_offset = db.Column(db.Numeric(3, 1), default=0)    # 温度校准
    humidity_offset = db.Column(db.Numeric(3, 1), default=0)  # 湿度校准

    # 最新传感器数据
    latest_temperature = db.Column(db.Numeric(5, 2))
    latest_humidity = db.Column(db.Numeric(5, 2))
    sensor_updated_at = db.Column(db.DateTime)

    # 配置更新时间
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)

    # 约束
    __table_args__ = (
        db.CheckConstraint('light_brightness >= 0 AND light_brightness <= 100', name='ck_light_brightness'),
        db.CheckConstraint('screen_brightness >= 0 AND screen_brightness <= 100', name='ck_screen_brightness'),
        db.CheckConstraint('light_color_temp >= 2700 AND light_color_temp <= 6500', name='ck_color_temp'),
    )


# 6. 设备数据表（DeviceData）- 优化数据存储和索引
class DeviceData(db.Model):
    __tablename__ = "device_data"
    
    # 数据类型定义
    TYPE_SENSOR = 'sensor'
    TYPE_LIGHT = 'light'
    TYPE_SCREEN = 'screen'
    TYPE_HEARTBEAT = 'heartbeat'
    TYPE_SYSTEM = 'system'
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    device_sn = db.Column(
        db.String(50),
        db.ForeignKey('devices.device_sn', ondelete='CASCADE'),
        nullable=False,
        index=True
    )
    data_type = db.Column(db.String(20), nullable=False, index=True)
    data_value = db.Column(db.JSON)  # MySQL 5.7+ JSON类型
    raw_data = db.Column(db.Text)     # 原始数据备份
    created_at = db.Column(db.DateTime, default=datetime.utcnow, index=True)

    # 复合索引优化查询性能
    __table_args__ = (
        db.Index('idx_device_type_time', 'device_sn', 'data_type', 'created_at'),
        db.Index('idx_device_time', 'device_sn', 'created_at'),
    )

    def __repr__(self):
        return f'<DeviceData {self.device_sn} {self.data_type}>'

    @property
    def parsed_value(self):
        """解析JSON数据"""
        import json
        if self.data_value:
            return self.data_value
        elif self.raw_data:
            try:
                return json.loads(self.raw_data)
            except:
                return None
        return None


# 7. 设备控制日志表（DeviceControlLog）- 新增，用于记录控制操作
class DeviceControlLog(db.Model):
    __tablename__ = "device_control_logs"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    device_sn = db.Column(
        db.String(50),
        db.ForeignKey('devices.device_sn', ondelete='CASCADE'),
        nullable=False,
        index=True
    )
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='SET NULL'),
        index=True
    )
    control_type = db.Column(db.String(50), nullable=False)  # light/screen/system
    action = db.Column(db.String(50), nullable=False)  # on/off/set_brightness
    parameters = db.Column(db.JSON)  # 参数详情
    result = db.Column(db.String(20), default='pending')  # pending/success/failed
    response_time = db.Column(db.Integer)  # 响应时间(ms)
    created_at = db.Column(db.DateTime, default=datetime.utcnow)

    # 索引
    __table_args__ = (
        db.Index('idx_device_user_time', 'device_sn', 'user_id', 'created_at'),
    )


# 8. 系统配置表（SystemConfig）- 新增，用于系统级配置
class SystemConfig(db.Model):
    __tablename__ = "system_configs"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    key = db.Column(db.String(100), unique=True, nullable=False, index=True)
    value = db.Column(db.JSON)
    description = db.Column(db.String(255))
    is_public = db.Column(db.Boolean, default=False)  # 是否公开配置
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)


# 9. 用户偏好设置表（UserPreference）- 新增，用于存储用户偏好
class UserPreference(db.Model):
    __tablename__ = "user_preferences"
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='CASCADE'),
        nullable=False,
        unique=True
    )
    
    # 界面偏好
    theme = db.Column(db.String(20), default='light')  # light/dark/auto
    language = db.Column(db.String(10), default='zh-CN')
    timezone = db.Column(db.String(50), default='Asia/Shanghai')
    
    # 数据显示偏好
    temperature_unit = db.Column(db.String(1), default='C')  # C/F
    data_refresh_interval = db.Column(db.Integer, default=30)  # 秒
    show_celsius = db.Column(db.Boolean, default=True)
    show_fahrenheit = db.Column(db.Boolean, default=False)
    
    # 通知偏好
    email_notifications = db.Column(db.Boolean, default=True)
    push_notifications = db.Column(db.Boolean, default=True)
    notification_sound = db.Column(db.Boolean, default=True)
    
    # 设备排序和显示
    device_sort_order = db.Column(db.String(20), default='name')  # name/last_seen/created
    show_offline_devices = db.Column(db.Boolean, default=True)
    
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)


# 10. 通知设置表（NotificationSetting）- 新增，用于存储用户通知配置
class NotificationSetting(db.Model):
    __tablename__ = "notification_settings"
    
    NOTIFICATION_TYPE_CHOICES = [
        'device_offline',
        'device_online',
        'temperature_alert',
        'humidity_alert',
        'system_maintenance',
        'firmware_update'
    ]
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='CASCADE'),
        nullable=False,
        index=True
    )
    
    notification_type = db.Column(
        db.String(50),
        nullable=False,
        index=True
    )
    
    enabled = db.Column(db.Boolean, default=True)
    
    # 阈值设置（针对数值类型通知）
    threshold_value = db.Column(db.Numeric(5, 2))  # 温度/湿度阈值
    threshold_operator = db.Column(db.String(10))  # above/below
    
    # 通知方式
    email_enabled = db.Column(db.Boolean, default=True)
    push_enabled = db.Column(db.Boolean, default=True)
    sms_enabled = db.Column(db.Boolean, default=False)
    
    # 通知时间限制
    quiet_hours_start = db.Column(db.Time)
    quiet_hours_end = db.Column(db.Time)
    
    # 通知频率限制
    max_notifications_per_hour = db.Column(db.Integer, default=5)
    
    created_at = db.Column(db.DateTime, default=datetime.utcnow)
    updated_at = db.Column(db.DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)
    
    # 复合索引
    __table_args__ = (
        db.UniqueConstraint('user_id', 'notification_type', name='uq_user_notification_type'),
        db.Index('idx_user_type_enabled', 'user_id', 'notification_type', 'enabled'),
    )


# 11. 系统日志表（SystemLog）- 新增，用于记录系统日志
class SystemLog(db.Model):
    __tablename__ = "system_logs"
    
    # 日志级别定义
    LEVEL_DEBUG = 'DEBUG'
    LEVEL_INFO = 'INFO'
    LEVEL_WARNING = 'WARNING'
    LEVEL_ERROR = 'ERROR'
    LEVEL_CRITICAL = 'CRITICAL'
    
    id = db.Column(db.Integer, primary_key=True, autoincrement=True)
    level = db.Column(db.String(10), nullable=False, index=True)
    module = db.Column(db.String(50), nullable=False, index=True)
    message = db.Column(db.Text, nullable=False)
    context = db.Column(db.JSON)  # 额外上下文信息
    
    # 关联用户（可选）
    user_id = db.Column(
        db.Integer,
        db.ForeignKey('users.id', ondelete='SET NULL'),
        index=True
    )
    
    # 关联设备（可选）
    device_sn = db.Column(
        db.String(50),
        db.ForeignKey('devices.device_sn', ondelete='SET NULL'),
        index=True
    )
    
    # 请求信息（可选）
    request_id = db.Column(db.String(36))  # 请求追踪ID
    client_ip = db.Column(db.String(45))  # 客户端IP
    user_agent = db.Column(db.String(255))  # 用户代理
    
    created_at = db.Column(db.DateTime, default=datetime.utcnow, index=True)
    
    # 复合索引
    __table_args__ = (
        db.Index('idx_level_time', 'level', 'created_at'),
        db.Index('idx_module_time', 'module', 'created_at'),
        db.Index('idx_user_time', 'user_id', 'created_at'),
        db.Index('idx_device_time', 'device_sn', 'created_at'),
    )
    
    def __repr__(self):
        return f'<SystemLog {self.level} {self.module}>'