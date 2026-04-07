"""
设备状态优化工具
用于验证和测试设备状态监控的优化效果
"""

import time
import threading
from datetime import datetime, timedelta
from App.Services.mqtt_service import mqtt_service, get_device_status_from_cache
from App.Services.device_status_monitor import device_status_monitor
from App.models import Device
from App.exts import db

class DeviceStatusOptimizer:
    """设备状态优化验证工具"""
    
    def __init__(self):
        self.test_results = {}
        
    def test_cache_performance(self, device_sn):
        """测试缓存性能"""
        print(f"🔍 测试设备 {device_sn} 的缓存性能...")
        
        # 测试从缓存获取状态
        start_time = time.time()
        cached_status = get_device_status_from_cache(device_sn)
        cache_time = time.time() - start_time
        
        # 测试从数据库获取状态
        start_time = time.time()
        device = Device.query.filter_by(device_sn=device_sn).first()
        db_time = time.time() - start_time
        
        result = {
            'cache_time': cache_time,
            'db_time': db_time,
            'speedup': db_time / cache_time if cache_time > 0 else 'N/A',
            'cache_hit': cached_status is not None
        }
        
        print(f"   📊 缓存性能: {result}")
        return result
    
    def test_database_update_frequency(self, device_sn, duration_minutes=5):
        """测试数据库更新频率"""
        print(f"🔍 测试设备 {device_sn} 的数据库更新频率...")
        
        update_count = 0
        last_status = None
        
        def monitor_updates():
            nonlocal update_count, last_status
            device = Device.query.filter_by(device_sn=device_sn).first()
            if device:
                current_status = device.status
                if last_status != current_status:
                    update_count += 1
                    last_status = current_status
        
        # 模拟5分钟的心跳
        start_time = time.time()
        while time.time() - start_time < duration_minutes * 60:
            monitor_updates()
            time.sleep(10)  # 每10秒检查一次
        
        print(f"   📊 在{duration_minutes}分钟内数据库更新次数: {update_count}")
        return update_count
    
    def test_offline_detection_speed(self, device_sn):
        """测试离线检测速度"""
        print(f"🔍 测试设备 {device_sn} 的离线检测速度...")
        
        # 模拟设备离线
        device = Device.query.filter_by(device_sn=device_sn).first()
        if not device:
            print(f"   ❌ 设备 {device_sn} 不存在")
            return None
            
        original_time = device.last_online
        
        # 设置设备为30秒前在线（模拟离线）
        device.last_online = datetime.now() - timedelta(seconds=30)
        device.status = 1  # 设置为在线
        db.session.commit()
        
        start_time = time.time()
        
        # 等待监控器检测到离线
        detected = False
        for i in range(10):  # 最多等待150秒
            device.refresh()  # 刷新对象状态
            if device.status == 0:
                detected = True
                break
            time.sleep(15)  # 监控器检查间隔
        
        detection_time = time.time() - start_time
        
        # 恢复原始状态
        device.last_online = original_time
        device.status = 1
        db.session.commit()
        
        result = {
            'detected': detected,
            'detection_time': detection_time,
            'expected_time': 40  # 30秒超时 + 10秒缓冲
        }
        
        print(f"   📊 离线检测结果: {result}")
        return result
    
    def generate_performance_report(self):
        """生成性能报告"""
        print("📋 生成设备状态优化性能报告...")
        
        # 获取所有设备
        devices = Device.query.limit(10).all()
        
        total_cache_time = 0
        total_db_time = 0
        cache_hits = 0
        
        for device in devices:
            result = self.test_cache_performance(device.device_sn)
            total_cache_time += result['cache_time']
            total_db_time += result['db_time']
            if result['cache_hit']:
                cache_hits += 1
        
        report = {
            'total_devices': len(devices),
            'avg_cache_time': total_cache_time / len(devices),
            'avg_db_time': total_db_time / len(devices),
            'cache_hit_rate': cache_hits / len(devices),
            'speedup_ratio': total_db_time / total_cache_time,
            'optimization_enabled': True,
            'timestamp': datetime.now().isoformat()
        }
        
        print("📊 性能报告:")
        for key, value in report.items():
            print(f"   {key}: {value}")
        
        return report
    
    def cleanup_test_data(self):
        """清理测试数据"""
        print("🧹 清理测试数据...")
        
        # 清理过期缓存
        from App.Services.mqtt_service import cleanup_device_cache
        cleanup_device_cache(max_age_hours=1)
        
        print("   ✅ 测试数据清理完成")

# 使用示例
def run_optimization_test():
    """运行优化测试"""
    optimizer = DeviceStatusOptimizer()
    
    print("🚀 开始设备状态优化测试...")
    print("=" * 50)
    
    # 运行性能报告
    report = optimizer.generate_performance_report()
    
    # 清理测试数据
    optimizer.cleanup_test_data()
    
    print("=" * 50)
    print("✅ 设备状态优化测试完成")
    
    return report

if __name__ == "__main__":
    run_optimization_test()