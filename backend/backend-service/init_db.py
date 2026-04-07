#!/usr/bin/env python3
"""
初始化数据库
创建所有必要的表结构
"""
import pymysql
import os
from datetime import datetime, timedelta
import sqlalchemy
from sqlalchemy import create_engine, text

def init_database():
    """初始化数据库"""
    # 远程MySQL数据库连接信息
    HOSTNAME = "101.37.126.152"
    PORT = 3306
    DATABASE = "LLS"
    USERNAME = "root"
    PASSWORD = "1234"
    
    # 创建数据库引擎
    engine = create_engine(f'mysql+pymysql://{USERNAME}:{PASSWORD}@{HOSTNAME}:{PORT}/{DATABASE}?charset=utf8')
    conn = engine.connect()
    cursor = conn.execution_options(autocommit=False)
    
    try:
        # 创建用户表
        cursor.execute(text('''
            CREATE TABLE IF NOT EXISTS users (
                id INT PRIMARY KEY AUTO_INCREMENT,
                username VARCHAR(50) NOT NULL UNIQUE,
                password_hash VARCHAR(255) NOT NULL,
                email VARCHAR(100) NOT NULL UNIQUE,
                is_active BOOLEAN DEFAULT 1,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                last_login_at DATETIME
            )
        '''))
        
        # 创建邮箱验证码表
        cursor.execute(text('''
            CREATE TABLE IF NOT EXISTS email_captchas (
                id INT PRIMARY KEY AUTO_INCREMENT,
                email VARCHAR(100) NOT NULL,
                code VARCHAR(6) NOT NULL,
                type VARCHAR(20) DEFAULT 'register',
                is_used BOOLEAN DEFAULT 0,
                expires_at DATETIME NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        '''))
        
        # 创建绑定码表
        cursor.execute(text('''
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
                FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
            )
        '''))
        
        # 创建设备表（包含离线检测字段）
        cursor.execute(text('''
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
                FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
            )
        '''))
        
        # 创建设备配置表
        cursor.execute(text('''
            CREATE TABLE IF NOT EXISTS device_configs (
                id INT PRIMARY KEY AUTO_INCREMENT,
                device_sn VARCHAR(50) NOT NULL UNIQUE,
                light_enabled BOOLEAN DEFAULT 1,
                light_brightness INT DEFAULT 50 CHECK (light_brightness >= 0 AND light_brightness <= 100),
                light_mode VARCHAR(20) DEFAULT 'reading',
                light_color_temp INT DEFAULT 4000 CHECK (light_color_temp >= 2700 AND light_color_temp <= 6500),
                screen_enabled BOOLEAN DEFAULT 1,
                screen_brightness INT DEFAULT 70 CHECK (screen_brightness >= 0 AND screen_brightness <= 100),
                screen_dim_time INT DEFAULT 60,
                screen_off_time INT DEFAULT 300,
                temp_offset DECIMAL(3,1) DEFAULT 0,
                humidity_offset DECIMAL(3,1) DEFAULT 0,
                latest_temperature DECIMAL(5,2),
                latest_humidity DECIMAL(5,2),
                sensor_updated_at DATETIME,
                updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
                FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE CASCADE
            )
        '''))
        
        # 创建设备数据表
        cursor.execute(text('''
            CREATE TABLE IF NOT EXISTS device_data (
                id INT PRIMARY KEY AUTO_INCREMENT,
                device_sn VARCHAR(50) NOT NULL,
                data_type VARCHAR(20) NOT NULL,
                data_value TEXT,
                raw_data TEXT,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
                FOREIGN KEY (device_sn) REFERENCES devices(device_sn) ON DELETE CASCADE
            )
        '''))
        
        # 创建索引
        cursor.execute(text('CREATE INDEX IF NOT EXISTS idx_devices_user ON devices(user_id)'))
        cursor.execute(text('CREATE INDEX IF NOT EXISTS idx_devices_status ON devices(status)'))
        cursor.execute(text('CREATE INDEX IF NOT EXISTS idx_device_data_sn ON device_data(device_sn)'))
        cursor.execute(text('CREATE INDEX IF NOT EXISTS idx_device_data_type ON device_data(data_type)'))
        cursor.execute(text('CREATE INDEX IF NOT EXISTS idx_device_data_time ON device_data(created_at)'))
        
        conn.commit()
        print("✅ 数据库初始化完成")
        
        # 插入测试数据
        try:
            # 检查是否已有测试用户
            cursor.execute(text('SELECT id FROM users WHERE username = :username'), {'username': 'test_user'})
            if not cursor.fetchone():
                cursor.execute(text('''
                    INSERT INTO users (username, password_hash, email, is_active)
                    VALUES (:username, :password_hash, :email, :is_active)
                '''), {'username': 'test_user', 'password_hash': 'hashed_password', 'email': 'test@example.com', 'is_active': 1})
                
                user_id = cursor.lastrowid
                
                # 插入测试设备
                cursor.execute(text('''
                    INSERT INTO devices (device_sn, device_mac, device_name, user_id, status, last_online)
                    VALUES (:device_sn, :device_mac, :device_name, :user_id, :status, :last_online)
                '''), {'device_sn': 'TEST001', 'device_mac': '00:11:22:33:44:55', 'device_name': '测试设备1', 'user_id': user_id, 'status': 1, 'last_online': datetime.now()})
                
                cursor.execute(text('''
                    INSERT INTO devices (device_sn, device_mac, device_name, user_id, status, last_online)
                    VALUES (:device_sn, :device_mac, :device_name, :user_id, :status, :last_online)
                '''), {'device_sn': 'TEST002', 'device_mac': 'AA:BB:CC:DD:EE:FF', 'device_name': '测试设备2', 'user_id': user_id, 'status': 0, 'last_online': datetime.now() - timedelta(hours=1)})
                
                conn.commit()
                print("✅ 测试数据插入完成")
        except Exception as e:
            print(f"⚠️ 插入测试数据时出错: {e}")
        
    except Exception as e:
        conn.rollback()
        print(f"❌ 初始化失败: {e}")
    finally:
        conn.close()

if __name__ == '__main__':
    init_database()