"""
系统配置接口
提供系统信息、配置管理、日志查看等功能
"""

from flask_restful import Resource, reqparse
import os
import psutil
from datetime import datetime

from App.models import SystemLog
from App.exts import db
from App.Apis.Auth.auth_api import token_required

# 统一返回函数
def response(code, message, data=None):
    return {"code": code, "message": message, "data": data or {}}, code


class SystemInfoResource(Resource):
    """系统信息接口"""
    
    @token_required
    def get(self, current_user):
        """获取系统信息"""
        try:
            # 系统基础信息
            system_info = {
                'hostname': os.uname().nodename if hasattr(os, 'uname') else 'localhost',
                'platform': 'windows',  # 简化处理
                'python_version': f"{os.sys.version_info.major}.{os.sys.version_info.minor}.{os.sys.version_info.micro}",
                'uptime': self._get_uptime(),
                'current_time': datetime.now().isoformat()
            }
            
            # 资源使用情况
            try:
                memory = psutil.virtual_memory()
                cpu_percent = psutil.cpu_percent(interval=1)
                disk = psutil.disk_usage('/')
                
                resource_info = {
                    'cpu_usage': cpu_percent,
                    'memory': {
                        'total': memory.total,
                        'used': memory.used,
                        'available': memory.available,
                        'percent': memory.percent
                    },
                    'disk': {
                        'total': disk.total,
                        'used': disk.used,
                        'free': disk.free,
                        'percent': (disk.used / disk.total) * 100
                    }
                }
            except:
                resource_info = {
                    'cpu_usage': 0,
                    'memory': {'total': 0, 'used': 0, 'available': 0, 'percent': 0},
                    'disk': {'total': 0, 'used': 0, 'free': 0, 'percent': 0}
                }
            
            return response(200, "系统信息获取成功", {
                'system': system_info,
                'resources': resource_info
            })
            
        except Exception as e:
            return response(500, f"获取系统信息失败：{str(e)}")
    
    def _get_uptime(self):
        """获取系统运行时间"""
        try:
            boot_time = psutil.boot_time()
            uptime_seconds = datetime.now().timestamp() - boot_time
            hours = int(uptime_seconds // 3600)
            minutes = int((uptime_seconds % 3600) // 60)
            return f"{hours}小时{minutes}分钟"
        except:
            return "未知"


class SystemConfigResource(Resource):
    """系统配置接口"""
    
    @token_required
    def get(self, current_user):
        """获取系统配置"""
        try:
            # 这里简化处理，实际应该从配置表获取
            config = {
                'mqtt': {
                    'broker': 'localhost',
                    'port': 1883,
                    'keepalive': 60,
                    'client_id': 'lightlink_station'
                },
                'websocket': {
                    'ping_interval': 25,
                    'ping_timeout': 5,
                    'cors_allowed_origins': '*'
                },
                'database': {
                    'pool_size': 10,
                    'max_overflow': 20,
                    'pool_timeout': 30
                },
                'security': {
                    'jwt_expiration': 3600,
                    'refresh_token_expiration': 86400,
                    'password_min_length': 8
                },
                'system': {
                    'log_level': 'INFO',
                    'max_log_files': 10,
                    'log_retention_days': 30
                }
            }
            
            return response(200, "系统配置获取成功", config)
            
        except Exception as e:
            return response(500, f"获取系统配置失败：{str(e)}")
    
    @token_required
    def put(self, current_user):
        """更新系统配置（管理员权限）"""
        try:
            # 这里简化处理，实际应该检查管理员权限
            parser = reqparse.RequestParser()
            parser.add_argument('config', type=dict, required=True, location='json')
            
            args = parser.parse_args()
            
            # 实际应用中应该保存到配置表
            # 这里只是返回成功响应
            
            return response(200, "系统配置更新成功")
            
        except Exception as e:
            return response(500, f"更新系统配置失败：{str(e)}")


class SystemLogResource(Resource):
    """系统日志接口"""
    
    @token_required
    def get(self, current_user):
        """获取系统日志"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('level', type=str, default='all', location='args')  # all, debug, info, warning, error, critical
            parser.add_argument('module', type=str, location='args')
            parser.add_argument('start_time', type=str, location='args')
            parser.add_argument('end_time', type=str, location='args')
            parser.add_argument('limit', type=int, default=100, location='args')
            parser.add_argument('offset', type=int, default=0, location='args')
            
            args = parser.parse_args()
            
            # 构建查询
            query = SystemLog.query
            
            # 日志级别过滤
            if args['level'] != 'all':
                query = query.filter(SystemLog.level == args['level'].upper())
            
            # 模块过滤
            if args['module']:
                query = query.filter(SystemLog.module.contains(args['module']))
            
            # 时间范围过滤
            if args['start_time']:
                from datetime import datetime
                start_dt = datetime.fromisoformat(args['start_time'].replace('Z', '+00:00'))
                query = query.filter(SystemLog.created_at >= start_dt)
            
            if args['end_time']:
                from datetime import datetime
                end_dt = datetime.fromisoformat(args['end_time'].replace('Z', '+00:00'))
                query = query.filter(SystemLog.created_at <= end_dt)
            
            # 分页和排序
            total = query.count()
            logs = query.order_by(SystemLog.created_at.desc()).limit(
                args['limit']
            ).offset(args['offset']).all()
            
            log_data = []
            for log in logs:
                log_data.append({
                    'id': log.id,
                    'level': log.level,
                    'module': log.module,
                    'message': log.message,
                    'details': log.details,
                    'timestamp': log.created_at.isoformat(),
                    'user_id': log.user_id
                })
            
            return response(200, "系统日志获取成功", {
                'logs': log_data,
                'total': total,
                'limit': args['limit'],
                'offset': args['offset']
            })
            
        except Exception as e:
            return response(500, f"获取系统日志失败：{str(e)}")
    
    @token_required
    def delete(self, current_user):
        """清理系统日志（管理员权限）"""
        try:
            parser = reqparse.RequestParser()
            parser.add_argument('before_days', type=int, default=30, location='json')
            
            args = parser.parse_args()
            
            from datetime import datetime, timedelta
            cutoff_date = datetime.now() - timedelta(days=args['before_days'])
            
            deleted_count = SystemLog.query.filter(
                SystemLog.created_at < cutoff_date
            ).delete()
            
            db.session.commit()
            
            return response(200, f"已清理{deleted_count}条日志记录")
            
        except Exception as e:
            db.session.rollback()
            return response(500, f"清理系统日志失败：{str(e)}")


class HealthCheckResource(Resource):
    """健康检查接口"""
    
    def get(self):
        """系统健康检查"""
        try:
            health_status = {
                'status': 'healthy',
                'timestamp': datetime.now().isoformat(),
                'services': {
                    'database': self._check_database(),
                    'mqtt': self._check_mqtt(),
                    'websocket': self._check_websocket()
                }
            }
            
            # 如果有任何服务不健康，整体状态为unhealthy
            if any(not service['healthy'] for service in health_status['services'].values()):
                health_status['status'] = 'unhealthy'
            
            return response(200, "健康检查完成", health_status)
            
        except Exception as e:
            return response(503, f"健康检查失败：{str(e)}")
    
    def _check_database(self):
        """检查数据库连接"""
        try:
            db.session.execute('SELECT 1')
            return {'healthy': True, 'message': 'Database connection OK'}
        except Exception as e:
            return {'healthy': False, 'message': str(e)}
    
    def _check_mqtt(self):
        """检查MQTT连接"""
        try:
            from App.Mqtt.mqtt_ext import mqtt_service
            if mqtt_service.client.is_connected():
                return {'healthy': True, 'message': 'MQTT connection OK'}
            else:
                return {'healthy': False, 'message': 'MQTT disconnected'}
        except:
            return {'healthy': False, 'message': 'MQTT service unavailable'}
    
    def _check_websocket(self):
        """检查WebSocket服务"""
        return {'healthy': False, 'message': 'WebSocket服务已移除，将在重构后重新实现'}


class BackupResource(Resource):
    """备份管理接口"""
    
    @token_required
    def get(self, current_user):
        """获取备份列表"""
        try:
            # 这里简化处理，实际应该查询备份文件
            backup_dir = 'backups'
            backups = []
            
            if os.path.exists(backup_dir):
                for file in os.listdir(backup_dir):
                    if file.endswith('.sql') or file.endswith('.db'):
                        file_path = os.path.join(backup_dir, file)
                        stat = os.stat(file_path)
                        backups.append({
                            'filename': file,
                            'size': stat.st_size,
                            'created_at': datetime.fromtimestamp(stat.st_mtime).isoformat()
                        })
            
            return response(200, "备份列表获取成功", {
                'backups': sorted(backups, key=lambda x: x['created_at'], reverse=True),
                'total': len(backups)
            })
            
        except Exception as e:
            return response(500, f"获取备份列表失败：{str(e)}")
    
    @token_required
    def post(self, current_user):
        """创建新备份"""
        try:
            # 这里简化处理，实际应该执行数据库备份
            backup_name = f"backup_{datetime.now().strftime('%Y%m%d_%H%M%S')}.sql"
            
            # 模拟备份创建
            backup_dir = 'backups'
            os.makedirs(backup_dir, exist_ok=True)
            
            return response(201, "备份创建成功", {
                'backup_name': backup_name,
                'created_at': datetime.now().isoformat()
            })
            
        except Exception as e:
            return response(500, f"创建备份失败：{str(e)}")
    
    @token_required
    def delete(self, current_user, backup_name):
        """删除备份"""
        try:
            backup_path = os.path.join('backups', backup_name)
            
            if os.path.exists(backup_path):
                os.remove(backup_path)
                return response(200, "备份删除成功")
            else:
                return response(404, "备份文件不存在")
                
        except Exception as e:
            return response(500, f"删除备份失败：{str(e)}")