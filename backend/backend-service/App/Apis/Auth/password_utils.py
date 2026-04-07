"""
密码工具模块
提供密码哈希和验证功能
"""

from werkzeug.security import generate_password_hash, check_password_hash
import re

def hash_password(password):
    """
    哈希密码
    
    Args:
        password: 原始密码
        
    Returns:
        str: 哈希后的密码
    """
    return generate_password_hash(password)

def verify_password(password, password_hash):
    """
    验证密码
    
    Args:
        password: 原始密码
        password_hash: 哈希后的密码
        
    Returns:
        bool: 密码是否正确
    """
    return check_password_hash(password_hash, password)

def validate_password(password):
    """
    验证密码强度
    
    Args:
        password: 密码
        
    Returns:
        tuple: (is_valid, message)
    """
    if len(password) < 6:
        return False, "密码长度至少6位"
    
    if len(password) > 128:
        return False, "密码长度不能超过128位"
    
    # 检查是否包含数字
    if not re.search(r'\d', password):
        return False, "密码必须包含数字"
    
    # 检查是否包含字母
    if not re.search(r'[a-zA-Z]', password):
        return False, "密码必须包含字母"
    
    return True, "密码强度合格"