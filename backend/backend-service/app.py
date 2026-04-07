import os
import threading
import os
from App import create_app
from App.Services.mqtt_service import mqtt_service

app = create_app()

# 初始化设备绑定服务 - 在应用上下文中调用
# from App.Apis.Device.device_binding_api import BindCodeCleanupService
# with app.app_context():
    # BindCodeCleanupService.cleanup_expired_codes()
    # print("设备绑定服务初始化完成")

# 初始化WebSocket延迟优化组件
from App.Utils.integration_example import WebSocketOptimizationExample
ws_optimization = WebSocketOptimizationExample(app)
ws_optimization.initialize()
print("WebSocket延迟优化组件已初始化完成")

# 使用优化后的WebSocket服务
from App.Services.optimized_websocket_service import start_optimized_websocket_server
websocket_thread = threading.Thread(target=start_optimized_websocket_server, daemon=True)
websocket_thread.start()
print("优化后的WebSocket服务已启动，监听 ws://localhost:5001")

# 在应用关闭时清理优化组件
@app.teardown_appcontext
def shutdown_optimization(exception):
    ws_optimization.shutdown()

if __name__ == '__main__':
    try:
        port = int(os.environ.get('PORT', 5000))
        debug = os.environ.get('FLASK_ENV') == 'development'
        
        # 简化的Flask应用运行
        app.run(
            host='0.0.0.0',
            port=port,
            debug=debug
        )
    except KeyboardInterrupt:
        mqtt_service.shutdown()
        print("应用已停止")
