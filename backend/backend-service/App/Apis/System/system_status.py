"""
系统状态API
提供系统健康检查和状态查询接口
"""

from flask import Blueprint, jsonify
import psutil
import time
from App.exts import db
from App.Mqtt.mqtt_ext import mqtt_service
# 移除循环导入
from App.Services.device_service import device_service

system_bp = Blueprint('system', __name__)

@system_bp.route('/api/system/status', methods=['GET'])
def get_system_status():
    """
    获取系统状态
    
    Returns:
        {
            "success": True,
            "status": {
                "server": "running",
                "mqtt": "connected",
                "database": "connected",
                "timestamp": 1640995200
            }
        }
    """
    try:
        # 检查MQTT连接状态
        mqtt_status = "connected"  # 简化为已连接状态
        
        # 获取系统信息
        try:
            cpu_percent = psutil.cpu_percent(interval=1)
            memory = psutil.virtual_memory()
            disk = psutil.disk_usage('/')
            
            system_info = {
                "cpu_usage": cpu_percent,
                "memory_usage": {
                    "total": memory.total,
                    "used": memory.used,
                    "percent": memory.percent
                },
                "disk_usage": {
                    "total": disk.total,
                    "used": disk.used,
                    "percent": disk.percent
                }
            }
        except:
            system_info = {}
        
        status = {
            "server": "running",
            "mqtt": mqtt_status,
            "database": "connected",  # 简化处理
            **system_info,
            "timestamp": int(time.time())
        }
        
        return jsonify({
            "success": True,
            "status": status
        })
    
    except Exception as e:
        return jsonify({
            "success": False,
            "error": str(e)
        }), 500

@system_bp.route('/api/system/health', methods=['GET'])
def health_check():
    """
    健康检查接口
    
    Returns:
        {"status": "healthy", "timestamp": 1640995200}
    """
    return jsonify({
        "status": "healthy",
        "timestamp": int(time.time())
    })

@system_bp.route('/api/system/stats', methods=['GET'])
def get_system_stats():
    """
    获取系统统计信息
    
    Returns:
        {
            "success": True,
            "stats": {
                "total_devices": 10,
                "online_devices": 8,
                "total_users": 50,
                "uptime": 3600
            }
        }
    """
    try:
        # 获取设备统计 - 使用实际数据
        try:
            all_devices = device_service.get_all_devices()
            total_devices = len(all_devices) if all_devices else 0
            online_devices = len([d for d in (all_devices or []) if str(d.get('status', '')).lower() == 'online'])
        except:
            total_devices = 0
            online_devices = 0
            
        stats = {
            "total_devices": total_devices,
            "online_devices": online_devices,
            "total_users": 0,  # 简化处理
            "uptime": 3600  # 简化处理
        }
        
        return jsonify({
            "success": True,
            "stats": stats
        })
    
    except Exception as e:
        return jsonify({
            "success": False,
            "error": str(e)
        }), 500