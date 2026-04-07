"""
MQTT状态API
提供MQTT订阅状态查询和管理接口
"""

import logging
from flask import Blueprint, jsonify, request
from App.Services.mqtt_device_service import mqtt_device_service
from App.Mqtt.user_mqtt_manager import user_mqtt_manager

# 创建模块专用日志器
logger = logging.getLogger(__name__)

mqtt_status_bp = Blueprint('mqtt_status', __name__)

@mqtt_status_bp.route('/api/mqtt/status', methods=['GET'])
def get_mqtt_system_status():
    """获取MQTT系统状态"""
    try:
        from App.Mqtt.mqtt_ext import mqtt_service
        
        status = {
            'mqtt_connected': mqtt_service.is_connected() if mqtt_service else False,
            'subscribed_users': user_mqtt_manager.get_subscribed_users(),
            'total_subscribed_users': len(user_mqtt_manager.get_subscribed_users())
        }
        
        return jsonify({
            'success': True,
            'status': status
        })
        
    except Exception as e:
            logger.error(f"获取MQTT系统状态失败: {e}")
            return jsonify({
                'success': False,
                'error': str(e)
            }), 500

@mqtt_status_bp.route('/api/mqtt/user/<int:user_id>/status', methods=['GET'])
def get_user_mqtt_status(user_id):
    """获取用户MQTT状态"""
    try:
        status = mqtt_device_service.get_user_mqtt_status(user_id)
        if status:
            return jsonify({
                'success': True,
                'status': status
            })
        else:
            return jsonify({
                'success': False,
                'error': 'Failed to get user MQTT status'
            }), 400
            
    except Exception as e:
            logger.error(f"获取用户MQTT状态失败: {e}")
            return jsonify({
                'success': False,
                'error': str(e)
            }), 500

@mqtt_status_bp.route('/api/mqtt/user/<int:user_id>/refresh', methods=['POST'])
def refresh_user_mqtt(user_id):
    """刷新用户MQTT订阅"""
    try:
        from App.Services.mqtt_device_service import mqtt_device_service
        
        success = user_mqtt_manager.refresh_user_subscriptions(user_id)
        
        if success:
            return jsonify({
                'success': True,
                'message': f'User {user_id} MQTT subscriptions refreshed'
            })
        else:
            return jsonify({
                'success': False,
                'error': 'Failed to refresh MQTT subscriptions'
            }), 400
            
    except Exception as e:
            logger.error(f"刷新用户MQTT订阅失败: {e}")
            return jsonify({
                'success': False,
                'error': str(e)
            }), 500