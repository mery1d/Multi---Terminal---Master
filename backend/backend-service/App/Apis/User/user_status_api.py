"""
用户在线状态API
"""
from flask import Blueprint, jsonify, request
from flask_jwt_extended import jwt_required, get_jwt_identity

user_status_bp = Blueprint('user_status', __name__, url_prefix='/api/user')

@user_status_bp.route('/status/online', methods=['GET'])
@jwt_required()
def get_current_user_status():
    """获取当前用户在线状态（WebSocket功能已移除）"""
    user_id = get_jwt_identity()
    return jsonify({
        'status': 'success',
        'data': {
            'user_id': user_id,
            'online_status': {
                'is_online': False,
                'last_seen': None,
                'message': 'WebSocket功能已移除，将在重构后重新实现'
            }
        }
    })

@user_status_bp.route('/status/<int:user_id>', methods=['GET'])
@jwt_required()
def get_user_status(user_id):
    """获取指定用户在线状态（WebSocket功能已移除）"""
    return jsonify({
        'status': 'success',
        'data': {
            'user_id': user_id,
            'online_status': {
                'is_online': False,
                'last_seen': None,
                'message': 'WebSocket功能已移除，将在重构后重新实现'
            }
        }
    })

@user_status_bp.route('/status/stats', methods=['GET'])
@jwt_required()
def get_status_stats():
    """获取在线状态统计（WebSocket功能已移除）"""
    return jsonify({
        'status': 'success',
        'data': {
            'total_connections': 0,
            'active_users': 0,
            'message': 'WebSocket功能已移除，将在重构后重新实现'
        }
    })

@user_status_bp.route('/status/heartbeat', methods=['POST'])
@jwt_required()
def send_heartbeat():
    """发送心跳包（WebSocket功能已移除）"""
    return jsonify({
        'status': 'success',
        'message': '心跳已接收',
        'timestamp': None
    })