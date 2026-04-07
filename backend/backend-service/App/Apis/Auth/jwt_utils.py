"""
JWT工具模块
提供JWT Token的生成、验证和刷新功能
"""

import jwt
from datetime import datetime, timedelta, timezone
from flask import current_app
from App.models import User

def generate_tokens(user_id):
    """
    生成访问令牌和刷新令牌
    
    Args:
        user_id: 用户ID
        
    Returns:
        dict: 包含access_token和refresh_token的字典
    """
    access_payload = {
        'user_id': user_id,
        'exp': datetime.now(timezone.utc) + timedelta(hours=24),
        'type': 'access'
    }
    
    refresh_payload = {
        'user_id': user_id,
        'exp': datetime.now(timezone.utc) + timedelta(days=7),
        'type': 'refresh'
    }
    
    access_token = jwt.encode(access_payload, current_app.config['SECRET_KEY'], algorithm='HS256')
    refresh_token = jwt.encode(refresh_payload, current_app.config['SECRET_KEY'], algorithm='HS256')
    
    return {
        'access_token': access_token,
        'refresh_token': refresh_token
    }

def verify_token(token):
    """
    验证JWT Token
    
    Args:
        token: JWT令牌
        
    Returns:
        dict: 解码后的payload，验证失败返回None
    """
    try:
        payload = jwt.decode(token, current_app.config['SECRET_KEY'], algorithms=['HS256'])
        return payload
    except jwt.ExpiredSignatureError:
        return None
    except jwt.InvalidTokenError:
        return None

def refresh_access_token(refresh_token):
    """
    使用刷新令牌获取新的访问令牌
    
    Args:
        refresh_token: 刷新令牌
        
    Returns:
        dict: 新的access_token，失败返回None
    """
    payload = verify_token(refresh_token)
    if not payload or payload.get('type') != 'refresh':
        return None
    
    user_id = payload.get('user_id')
    user = User.query.get(user_id)
    if not user:
        return None
    
    return generate_tokens(user_id)

def revoke_token(user_id):
    """
    撤销用户的所有令牌（用于退出登录）
    
    Args:
        user_id: 用户ID
    """
    # 在实际应用中，可以将令牌加入黑名单
    # 这里简单处理，返回成功
    return True