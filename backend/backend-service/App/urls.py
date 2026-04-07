"""
光联小站后端API路由注册模块
统一规范的RESTful接口注册和文档说明
遵循标准：
- 使用/api前缀统一版本管理
- 采用RESTful设计规范
- 使用JSON格式参数传递
- 统一响应格式
"""

from .exts import api

# ======================== 路由注册函数定义 ========================

def register_auth_routes():
    """注册认证相关接口路由"""
    from App.Apis.Auth.auth_api import AuthLogin, AuthLogout, AuthRegister, AuthEmailCaptcha, AuthDeleteAccount, AuthRefreshToken, AuthChangePassword
    
    # 认证基础接口
    api.add_resource(AuthLogin, '/api/auth/login')
    api.add_resource(AuthLogout, '/api/auth/logout')
    api.add_resource(AuthRegister, '/api/auth/register')
    api.add_resource(AuthEmailCaptcha, '/api/auth/captcha')
    api.add_resource(AuthDeleteAccount, '/api/auth/delete')
    api.add_resource(AuthRefreshToken, '/api/auth/refresh')
    api.add_resource(AuthChangePassword, '/api/auth/password')

def register_device_routes():
    """注册设备相关路由"""
    from App.Apis.Device.device_api import DeviceListResource, DeviceDetailResource, DeviceUnbindResource, DeviceQueryResource
    from App.Apis.Device.device_binding_api import GenerateBindCodeResource, CheckBindStatusResource
    from App.Apis.Device.device_control import DeviceControlResource
    from App.Apis.Device.device_data_api import DeviceLatestDataResource, DeviceHistoryDataResource, DeviceAllDataResource
    from App.Apis.Device.realtime_data_api import (
        RealtimeDataResource, 
        RealtimeHistoryDataResource,
        DeviceStatisticsResource,
        AlertResource,
        DeviceRealtimeStreamResource
    )

    # 设备管理 - 兼容API文档设计
    api.add_resource(DeviceListResource, '/api/devices')              # GET: 设备列表
    
    # 🔧 新增：基于device_sn参数的接口（兼容API文档）
    api.add_resource(DeviceQueryResource, '/api/device')                # GET/PUT/DELETE: 基于device_sn
    
    # 基于device_id的接口（保留向后兼容）
    api.add_resource(DeviceDetailResource, '/api/device/<int:device_id>')  # GET/PUT/DELETE: 基于device_id
    
    # 设备解绑
    api.add_resource(DeviceUnbindResource, '/api/device/unbind')    # POST: 设备解绑

    # 设备绑定
    api.add_resource(GenerateBindCodeResource, '/api/device/bind')    # POST: 生成绑定码
    api.add_resource(CheckBindStatusResource, '/api/device/bind/status')  # GET: 检查绑定状态

    # 设备控制
    api.add_resource(DeviceControlResource, '/api/device/control')  # POST: 设备控制

    # 设备数据
    api.add_resource(DeviceLatestDataResource, '/api/device/latest')  # GET: 设备最新数据
    api.add_resource(DeviceHistoryDataResource, '/api/device/history')  # GET: 设备历史数据
    api.add_resource(DeviceAllDataResource, '/api/device/all')  # GET: 设备全量数据

    # 增强的数据监控接口
    api.add_resource(RealtimeDataResource, '/api/realtime/devices')  # GET: 实时数据
    api.add_resource(RealtimeHistoryDataResource, '/api/realtime/history')  # GET: 历史数据
    api.add_resource(DeviceStatisticsResource, '/api/realtime/statistics')  # GET: 统计数据
    api.add_resource(AlertResource, '/api/realtime/alerts')  # GET: 告警信息
    api.add_resource(DeviceRealtimeStreamResource, '/api/realtime/stream')  # GET: 实时流连接

def register_control_routes():
    """注册设备控制相关接口路由"""
    from App.Apis.Control.batch_control import BatchControlResource
    from App.Apis.Control.light_control import LightControlResource
    from App.Apis.Control.screen_control import ScreenControlResource
    from App.Apis.Control.sensor_control import SensorResource, SensorHistoryResource
    from App.Apis.Control.device_status import DeviceStatusResource
    from App.Apis.Control.device_update_api import (
        SensorUpdateResource,
        ScreenUpdateResource,
        LightUpdateResource,
        AllDataUpdateResource,
        DeviceUnbindRemoteResource
    )
    
    # 批量控制
    api.add_resource(BatchControlResource, '/api/control/batch')
    
    # 单设备类型控制
    api.add_resource(LightControlResource, '/api/device/light/control')
    api.add_resource(ScreenControlResource, '/api/device/screen/control')
    api.add_resource(SensorResource, '/api/device/sensor')                    # 温湿度实时数据
    api.add_resource(SensorHistoryResource, '/api/device/sensor/history')     # 温湿度历史数据
    
    # 设备状态查询
    api.add_resource(DeviceStatusResource, '/api/device/status')
    
    # 设备状态更新接口
    api.add_resource(SensorUpdateResource, '/api/device/sensor/update')
    api.add_resource(ScreenUpdateResource, '/api/device/screen/update')
    api.add_resource(LightUpdateResource, '/api/device/light/update')
    api.add_resource(AllDataUpdateResource, '/api/device/all/update')
    api.add_resource(DeviceUnbindRemoteResource, '/api/device/unbind/remote')

def register_user_routes():
    """注册用户中心相关接口路由"""
    from App.Apis.User.user_api import UserHomepageResource, UserProfileResourceIndex, UserStatsResource
    from App.Apis.User.user_profile import UserProfileResource
    from App.Apis.User.user_settings import UserSettingsResource
    from App.Apis.User.user_profile_api import (
        NewUserProfileResource,
        UserPreferenceResource,
        NotificationSettingResource,
        UserDashboardResource
    )
    
    api.add_resource(UserHomepageResource, '/api/user/homepage')
    api.add_resource(UserProfileResourceIndex, '/api/user/profile')
    api.add_resource(UserStatsResource, '/api/user/stats')
    api.add_resource(UserProfileResource, '/api/user/profile/detail')
    api.add_resource(UserSettingsResource, '/api/user/settings')
    
    # 增强的用户管理接口
    api.add_resource(NewUserProfileResource, '/api/user/me')  # GET/PUT: 用户资料
    api.add_resource(UserPreferenceResource, '/api/user/preferences')  # GET/PUT: 偏好设置
    api.add_resource(NotificationSettingResource, '/api/user/notifications')  # GET/POST: 通知设置
    api.add_resource(NotificationSettingResource, '/api/user/notifications/<int:setting_id>', endpoint='notification_detail')  # PUT/DELETE: 通知设置详情
    api.add_resource(UserDashboardResource, '/api/user/dashboard')  # GET: 用户仪表板

def register_system_routes():
    """注册系统相关接口路由"""
    from App.Apis.System.system_config_api import (
        SystemInfoResource,
        SystemConfigResource,
        SystemLogResource,
        HealthCheckResource,
        BackupResource
    )
    
    # 系统信息
    api.add_resource(SystemInfoResource, '/api/system/info')  # GET: 系统信息
    api.add_resource(SystemConfigResource, '/api/system/config')  # GET/PUT: 系统配置
    api.add_resource(SystemLogResource, '/api/system/logs')  # GET/DELETE: 系统日志
    api.add_resource(HealthCheckResource, '/api/system/health')  # GET: 健康检查
    api.add_resource(BackupResource, '/api/system/backup')  # GET/POST: 备份管理
    api.add_resource(BackupResource, '/api/system/backup/<string:backup_name>', endpoint='backup_detail')  # DELETE: 备份详情


# ======================== 测试路由 ========================

from flask import jsonify
from flask_restful import Resource

class HelloWorldResource(Resource):
    """测试路由 - 用于局域网访问测试"""
    
    def get(self):
        """GET请求测试 - 推送Hello World到指定用户（优化版）"""
        from App.Utils.optimized_async_executor import run_async_fire_and_forget
        from App.Services.optimized_websocket_service import push_to_user
        import time
        
        # 默认推送给用户1进行测试
        user_device_sn = "ESP8266_ECFABCD4FBB2"
        test_data = {
            "type": "test_message",
            "message": "Hello World",
            "from": "HelloWorldResource GET",
            "timestamp": "2025-01-01T12:00:00",
            "sent_at": int(time.time() * 1000)  # 添加发送时间戳
        }
        
        # 立即执行推送，不等待，强制不使用批量推送
        push_to_user(user_device_sn, "test_message", test_data, use_batch=False)


        return {
            "message": "Hello World推送已发送! 🚀",
            "websocket_push": f"立即推送到设备 {user_device_sn}",
            "push_status": "已发送",
            "target_device": user_device_sn,
            "timestamp": "2025-01-01T12:00:00",
            "optimization": "优化版 - 高性能异步推送",
            "sent_at": test_data["sent_at"]
        }
    
# 注册测试路由
api.add_resource(HelloWorldResource, '/api/test')  # GET/POST: 测试路由


# ======================== 统一注册入口 ========================

def register_all_routes():
    """注册所有API路由 - 统一入口函数"""
    register_auth_routes()
    register_device_routes()
    register_control_routes()
    register_user_routes()
    register_system_routes()

# 执行路由注册
register_all_routes()