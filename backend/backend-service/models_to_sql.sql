-- 将models.py转换为MySQL数据库SQL语句
-- 请在MySQL客户端直接执行以下SQL语句创建完整的表结构
use LLS;

-- 1. 用户表（users）
CREATE TABLE IF NOT EXISTS users (
    id INT PRIMARY KEY AUTO_INCREMENT,
    username VARCHAR(50) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    email VARCHAR(100) NOT NULL UNIQUE,
    is_active TINYINT(1) DEFAULT 1,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    last_login_at DATETIME,
    INDEX idx_users_username (username),
    INDEX idx_users_email (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 2. 邮箱验证码表（email_captchas）
CREATE TABLE IF NOT EXISTS email_captchas (
    id INT PRIMARY KEY AUTO_INCREMENT,
    email VARCHAR(100) NOT NULL,
    code VARCHAR(6) NOT NULL,
    type VARCHAR(20) NOT NULL DEFAULT 'register',
    is_used TINYINT(1) DEFAULT 0,
    expires_at DATETIME NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_email_type (email, type),
    INDEX idx_expires_at (expires_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 3. 绑定码表（bind_codes）
CREATE TABLE IF NOT EXISTS bind_codes (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    code VARCHAR(8) NOT NULL UNIQUE,
    status INT DEFAULT 0,
    expires_at DATETIME NOT NULL,
    device_mac VARCHAR(17) UNIQUE,
    device_sn VARCHAR(50) UNIQUE,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    used_at DATETIME,
    INDEX idx_code_status (code, status),
    INDEX idx_user_status (user_id, status),
    INDEX idx_expires (expires_at),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 4. 设备表（devices）
CREATE TABLE IF NOT EXISTS devices (
    id INT PRIMARY KEY AUTO_INCREMENT,
    device_sn VARCHAR(50) NOT NULL UNIQUE,
    device_mac VARCHAR(17) NOT NULL UNIQUE,
    device_name VARCHAR(100) DEFAULT '光联小站',
    user_id INT,
    status INT DEFAULT 0,
    offline_reason VARCHAR(255),
    firmware_version VARCHAR(20),
    ip_address VARCHAR(45),
    bound_at DATETIME,
    last_seen_at DATETIME,
    last_online DATETIME,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_devices_sn (device_sn),
    INDEX idx_devices_mac (device_mac),
    INDEX idx_devices_user (user_id),
    INDEX idx_devices_status (status),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL,
    UNIQUE KEY uq_devices_user (user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 5. 设备配置表（device_configs）
CREATE TABLE IF NOT EXISTS device_configs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    device_sn VARCHAR(50) NOT NULL UNIQUE,
    light_enabled TINYINT(1) DEFAULT 1,
    light_brightness INT DEFAULT 50,
    light_mode VARCHAR(20) DEFAULT 'reading',
    light_color_temp INT DEFAULT 4000,
    screen_enabled TINYINT(1) DEFAULT 1,
    screen_brightness INT DEFAULT 70,
    screen_dim_time INT DEFAULT 60,
    screen_off_time INT DEFAULT 300,
    temp_offset DECIMAL(3,1) DEFAULT 0,
    humidity_offset DECIMAL(3,1) DEFAULT 0,
    latest_temperature DECIMAL(5,2),
    latest_humidity DECIMAL(5,2),
    sensor_updated_at DATETIME,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    CHECK (light_brightness >= 0 AND light_brightness <= 100),
    CHECK (screen_brightness >= 0 AND screen_brightness <= 100),
    CHECK (light_color_temp >= 2700 AND light_color_temp <= 6500),
    FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 6. 设备数据表（device_data）
CREATE TABLE IF NOT EXISTS device_data (
    id INT PRIMARY KEY AUTO_INCREMENT,
    device_sn VARCHAR(50) NOT NULL,
    data_type VARCHAR(20) NOT NULL,
    data_value JSON,
    raw_data TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_device_type_time (device_sn, data_type, created_at),
    INDEX idx_device_time (device_sn, created_at),
    INDEX idx_device_data_type (data_type),
    INDEX idx_device_data_created (created_at),
    FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 7. 设备控制日志表（device_control_logs）
CREATE TABLE IF NOT EXISTS device_control_logs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    device_sn VARCHAR(50) NOT NULL,
    user_id INT,
    control_type VARCHAR(50) NOT NULL,
    action VARCHAR(50) NOT NULL,
    parameters JSON,
    result VARCHAR(20) DEFAULT 'pending',
    response_time INT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_device_user_time (device_sn, user_id, created_at),
    INDEX idx_device_control_device (device_sn),
    INDEX idx_device_control_user (user_id),
    FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE CASCADE,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 8. 系统配置表（system_configs）
CREATE TABLE IF NOT EXISTS system_configs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    `key` VARCHAR(100) NOT NULL UNIQUE,
    value JSON,
    description VARCHAR(255),
    is_public TINYINT(1) DEFAULT 0,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    INDEX idx_system_config_key (`key`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 9. 用户偏好设置表（user_preferences）
CREATE TABLE IF NOT EXISTS user_preferences (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL UNIQUE,
    theme VARCHAR(20) DEFAULT 'light',
    language VARCHAR(10) DEFAULT 'zh-CN',
    timezone VARCHAR(50) DEFAULT 'Asia/Shanghai',
    temperature_unit VARCHAR(1) DEFAULT 'C',
    data_refresh_interval INT DEFAULT 30,
    show_celsius TINYINT(1) DEFAULT 1,
    show_fahrenheit TINYINT(1) DEFAULT 0,
    email_notifications TINYINT(1) DEFAULT 1,
    push_notifications TINYINT(1) DEFAULT 1,
    notification_sound TINYINT(1) DEFAULT 1,
    device_sort_order VARCHAR(20) DEFAULT 'name',
    show_offline_devices TINYINT(1) DEFAULT 1,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 10. 通知设置表（notification_settings）
CREATE TABLE IF NOT EXISTS notification_settings (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    notification_type VARCHAR(50) NOT NULL,
    enabled TINYINT(1) DEFAULT 1,
    threshold_value DECIMAL(5,2),
    threshold_operator VARCHAR(10),
    email_enabled TINYINT(1) DEFAULT 1,
    push_enabled TINYINT(1) DEFAULT 1,
    sms_enabled TINYINT(1) DEFAULT 0,
    quiet_hours_start TIME,
    quiet_hours_end TIME,
    max_notifications_per_hour INT DEFAULT 5,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    UNIQUE KEY uq_user_notification_type (user_id, notification_type),
    INDEX idx_user_type_enabled (user_id, notification_type, enabled),
    INDEX idx_notification_type (notification_type),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 11. 系统日志表（system_logs）
CREATE TABLE IF NOT EXISTS system_logs (
    id INT PRIMARY KEY AUTO_INCREMENT,
    level VARCHAR(10) NOT NULL,
    module VARCHAR(50) NOT NULL,
    message TEXT NOT NULL,
    context JSON,
    user_id INT,
    device_sn VARCHAR(50),
    request_id VARCHAR(36),
    client_ip VARCHAR(45),
    user_agent VARCHAR(255),
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_level_time (level, created_at),
    INDEX idx_module_time (module, created_at),
    INDEX idx_user_time (user_id, created_at),
    INDEX idx_device_time (device_sn, created_at),
    INDEX idx_system_log_level (level),
    INDEX idx_system_log_module (module),
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL,
    FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE SET NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 插入测试数据（可选）
INSERT INTO users (username, password_hash, email, is_active)
VALUES ('test_user', 'hashed_password', 'test@example.com', 1)
ON DUPLICATE KEY UPDATE username=username;

-- 获取测试用户ID
SET @test_user_id = (SELECT id FROM users WHERE username = 'test_user');

-- 插入测试设备
INSERT INTO devices (device_sn, device_mac, device_name, user_id, status, last_online)
VALUES 
    ('TEST001', '00:11:22:33:44:55', '测试设备1', @test_user_id, 1, NOW()),
    ('TEST002', 'AA:BB:CC:DD:EE:FF', '测试设备2', @test_user_id, 0, NOW() - INTERVAL 1 HOUR)
ON DUPLICATE KEY UPDATE device_name=device_name;

-- 插入设备配置
INSERT INTO device_configs (device_sn)
VALUES ('TEST001'), ('TEST002')
ON DUPLICATE KEY UPDATE device_sn=device_sn;

-- 完成提示
SELECT '✅ 数据库表结构创建完成！共创建11个表并插入基本测试数据。' AS result;