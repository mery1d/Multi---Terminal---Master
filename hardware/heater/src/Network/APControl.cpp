#include <../include/Network/APControl.h>
#include <../include/Log/LogUtil.h>

#define LOG_MODULE_NAME "AP_CTRL"

APControl apControl; // 全局实例

// 构造函数
APControl::APControl() : server(80), isAPActive(false), lastConnectionTime(0) {
    strcpy(ssid, AP_SSID);
    strcpy(password, AP_PASSWORD);
    resetToDefaults();
}

// 析构函数
APControl::~APControl() {
    end();
}

// 重置为默认配置
void APControl::resetToDefaults() {
    // 默认设备配置
    strcpy(config.deviceName, "Smart Heater");
    config.defaultTemp = 25;
    config.defaultFanSpeed = 30;
    config.safetyThreshold = 65;
    config.ecoModeTemp = 18;
    config.nightModeStart = 22;
    config.nightModeEnd = 7;
    config.autoSaveConfig = true;
    config.enableOTA = true;
    config.displayBrightness = 80;
    
    // 默认预设方案
    const char* presetNames[] = {"舒适", "睡眠", "节能", "快速加热", "静音", "强力", "外出", "回家"};
    for (int i = 0; i < 8; i++) {
        strcpy(presets[i].name, presetNames[i]);
        presets[i].temp = 20 + i * 5;
        presets[i].fanSpeed = 20 + i * 8;
        presets[i].mode = i % 3;
        presets[i].isAutoMode = (i % 2 == 0);
        presets[i].timerHour = 0;
        presets[i].timerMinute = 0;
        presets[i].isActive = true;
    }
    
    // 清空定时任务
    for (int i = 0; i < 16; i++) {
        timers[i].id = i;
        timers[i].hour = 0;
        timers[i].minute = 0;
        timers[i].action = 0;
        timers[i].value = 0;
        timers[i].isActive = false;
        timers[i].repeatDays = 0;
    }
    
    // 重置统计数据
    memset(&stats, 0, sizeof(stats));
}

// 开始AP模式
bool APControl::begin(const char* customSSID, const char* customPassword) {
    // 生成唯一SSID
    if (customSSID) {
        strncpy(ssid, customSSID, sizeof(ssid) - 1);
    } else {
        snprintf(ssid, sizeof(ssid), AP_SSID, ESP.getEfuseMac() & 0xFFFF);
    }
    
    if (customPassword) {
        strncpy(password, customPassword, sizeof(password) - 1);
    }
    
    LOG_INFO("启动AP模式: %s", ssid);
    
    // 启动WiFi AP
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(ssid, password, AP_CHANNEL, 0, AP_MAX_CONNECTIONS)) {
        LOG_ERROR("AP启动失败");
        return false;
    }
    
    // 配置AP网络参数
    IPAddress apIP(192, 168, 4, 1);
    IPAddress apGateway(192, 168, 4, 1);
    IPAddress apSubnet(255, 255, 255, 0);
    WiFi.softAPConfig(apIP, apGateway, apSubnet);
    
    // 初始化LittleFS
    if (!LittleFS.begin()) {
        LOG_WARN("LittleFS初始化失败，使用内存配置");
    }
    
    // 加载保存的配置
    loadConfigFromFS();
    
    // 设置Web服务器路由
    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/api/status", HTTP_GET, [this]() { handleGetStatus(); });
    server.on("/api/control", HTTP_POST, [this]() { handleSetControl(); });
    server.on("/api/config", HTTP_GET, [this]() { handleGetConfig(); });
    server.on("/api/config", HTTP_POST, [this]() { handleSetConfig(); });
    server.on("/api/presets", HTTP_GET, [this]() { handleGetPresets(); });
    server.on("/api/presets", HTTP_POST, [this]() { handleSetPresets(); });
    server.on("/api/timers", HTTP_GET, [this]() { handleGetTimers(); });
    server.on("/api/timers", HTTP_POST, [this]() { handleSetTimers(); });
    server.on("/api/stats", HTTP_GET, [this]() { handleGetStats(); });
    server.on("/api/reset-stats", HTTP_POST, [this]() { handleResetStats(); });
    server.on("/api/exit-ap", HTTP_POST, [this]() {
        LOG_INFO("用户请求退出AP模式");
        end();
        DynamicJsonDocument response(256);
        response["success"] = true;
        response["message"] = "AP模式已退出，正在切换到联网模式";
        server.send(200, "application/json", response.as<String>());
    });
    
    // 为所有API端点添加活动检测
    server.onNotFound([this]() {
        lastConnectionTime = millis();
        server.send(404, "text/plain", "Not found");
    });
    
    // 文件上传处理
    server.on("/update", HTTP_POST, [this]() {
        server.send(200, "text/plain", "Update completed");
    }, [this]() {
        HTTPUpload& upload = server.upload();
        if (upload.status == UPLOAD_FILE_START) {
            LOG_INFO("开始固件更新...");
        } else if (upload.status == UPLOAD_FILE_WRITE) {
            // 处理固件数据写入
        } else if (upload.status == UPLOAD_FILE_END) {
            LOG_INFO("固件更新完成");
        }
    });
    
    // 启动Web服务器
    server.begin();
    isAPActive = true;
    lastConnectionTime = millis();
    
    LOG_INFO("AP模式已启动，访问地址: http://%s", AP_IP);
    return true;
}

// 结束AP模式
void APControl::end() {
    if (isAPActive) {
        server.stop();
        WiFi.softAPdisconnect(true);
        isAPActive = false;
        LOG_INFO("AP模式已关闭");
        
        // 切换到STA模式并尝试重连WiFi
        WiFi.mode(WIFI_STA);
        LOG_INFO("切换到联网模式，尝试重连WiFi...");
    }
}

// 主循环
void APControl::loop() {
    if (isAPActive) {
        server.handleClient();
        checkTimers();
        
        // 检查超时
        unsigned long currentTime = millis();
        if (currentTime - lastConnectionTime > AP_TIMEOUT) {
            LOG_INFO("AP模式超时，自动退出");
            end();
        }
    }
}

// 检查定时任务
void APControl::checkTimers() {
    static unsigned long lastCheck = 0;
    unsigned long now = millis();
    
    // 每分钟检查一次
    if (now - lastCheck < 60000) return;
    lastCheck = now;
    
    // 获取当前时间（需要NTP支持，这里简化为系统运行时间）
    // 实际实现中需要获取真实时间
    uint8_t currentHour = (now / 3600000 + 8) % 24; // 假设UTC+8
    uint8_t currentMinute = (now / 60000) % 60;
    uint8_t currentDay = (now / 86400000) % 7; // 周日到周六
    
    // 检查每个定时任务
    for (int i = 0; i < 16; i++) {
        if (timers[i].isActive && 
            timers[i].hour == currentHour && 
            timers[i].minute == currentMinute) {
            
            // 检查是否应该执行（重复天数检查）
            if (timers[i].repeatDays & (1 << currentDay)) {
                LOG_INFO("执行定时任务 %d", i);
                
                // 触发定时任务回调
                if (onTimerExecute) {
                    onTimerExecute(timers[i]);
                }
            }
        }
    }
}

// 主页处理
void APControl::handleRoot() {
    lastConnectionTime = millis();
    String html = R"HTML(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>智能暖炉 AP控制模式</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', sans-serif; background: white; min-height: 100vh; color: #333; }
        .container { max-width: 1400px; margin: 0 auto; padding: 20px; }
        .header { background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); padding: 30px; border-radius: 15px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); margin-bottom: 30px; text-align: center; }
        .header h1 { color: #4a5568; margin-bottom: 15px; font-size: 28px; font-weight: 700; }
        .device-info { color: #718096; font-size: 16px; margin-top: 10px; }
        .nav-tabs { display: flex; justify-content: center; gap: 2px; background: rgba(255, 255, 255, 0.8); border-radius: 10px; padding: 4px; margin: 20px 0; }
        .nav-tab { flex: 1; padding: 15px 20px; text-align: center; border-radius: 8px; cursor: pointer; transition: all 0.3s ease; background: transparent; color: #4a5568; font-weight: 500; }
        .nav-tab.active { background: white; color: #667eea; box-shadow: 0 2px 10px rgba(0,0,0,0.1); }
        .tab-content { display: none; background: rgba(255, 255, 255, 0.95); backdrop-filter: blur(10px); border-radius: 15px; padding: 30px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); margin-bottom: 30px; }
        .tab-content.active { display: block; }
        .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(350px, 1fr)); gap: 25px; }
        .card { background: white; padding: 25px; border-radius: 12px; box-shadow: 0 4px 16px rgba(0,0,0,0.08); transition: transform 0.3s ease, box-shadow 0.3s ease; }
        .card:hover { transform: translateY(-5px); box-shadow: 0 8px 24px rgba(0,0,0,0.12); }
        .card h2 { color: #2d3748; margin-bottom: 20px; font-size: 20px; font-weight: 600; border-bottom: 2px solid #e2e8f0; padding-bottom: 10px; }
        .status { display: flex; justify-content: space-between; align-items: center; padding: 12px 0; border-bottom: 1px solid #f7fafc; }
        .status:last-child { border-bottom: none; }
        .status-label { font-weight: 500; color: #4a5568; }
        .status-value { font-weight: 600; color: #2d3748; }
        .status-value.on { color: #38a169; }
        .status-value.off { color: #e53e3e; }
        .status-value.warning { color: #ed8936; }
        .slider-container { margin: 20px 0; }
        .slider-container label { display: block; margin-bottom: 8px; font-weight: 500; color: #4a5568; }
        .slider { width: 100%; height: 8px; border-radius: 4px; background: #e2e8f0; outline: none; -webkit-appearance: none; transition: background 0.3s ease; }
        .slider:hover { background: #cbd5e0; }
        .slider::-webkit-slider-thumb { appearance: none; width: 22px; height: 22px; border-radius: 50%; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); cursor: pointer; box-shadow: 0 2px 8px rgba(102, 126, 234, 0.4); transition: transform 0.2s ease; }
        .slider::-webkit-slider-thumb:hover { transform: scale(1.1); }
        .slider::-moz-range-thumb { width: 22px; height: 22px; border-radius: 50%; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); cursor: pointer; border: none; box-shadow: 0 2px 8px rgba(102, 126, 234, 0.4); }
        .btn { padding: 12px 24px; margin: 8px; border: none; border-radius: 8px; cursor: pointer; font-size: 14px; font-weight: 500; transition: all 0.3s ease; }
        .btn-primary { background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: white; }
        .btn-primary:hover { transform: translateY(-2px); box-shadow: 0 4px 12px rgba(102, 126, 234, 0.4); }
        .btn-success { background: #38a169; color: white; }
        .btn-success:hover { background: #2f855a; }
        .btn-danger { background: #e53e3e; color: white; }
        .btn-danger:hover { background: #c53030; }
        .btn-warning { background: #ed8936; color: white; }
        .btn-warning:hover { background: #dd6b20; }
        .btn-outline { background: transparent; color: #4a5568; border: 2px solid #e2e8f0; }
        .btn-outline:hover { border-color: #667eea; color: #667eea; }
        .preset-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(140px, 1fr)); gap: 12px; margin-top: 20px; }
        .preset-btn { padding: 16px 12px; text-align: center; border: 2px solid #e2e8f0; border-radius: 10px; background: white; cursor: pointer; transition: all 0.3s ease; position: relative; }
        .preset-btn:hover { border-color: #667eea; background: #f7f9fc; transform: translateY(-2px); }
        .preset-btn.active { border-color: #667eea; background: #ebf4ff; color: #667eea; }
        .preset-btn .preset-name { font-weight: 500; margin-bottom: 4px; }
        .preset-btn .preset-temp { font-size: 12px; color: #718096; }
        .mode-selector { display: flex; gap: 12px; margin: 20px 0; }
        .mode-btn { flex: 1; padding: 14px; text-align: center; border: 2px solid #e2e8f0; border-radius: 10px; background: white; cursor: pointer; transition: all 0.3s ease; }
        .mode-btn:hover { border-color: #48bb78; background: #f7fff9; }
        .mode-btn.active { border-color: #48bb78; background: #f0fff4; color: #2f855a; }
        .stats-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 20px; }
        .stat-item { text-align: center; padding: 20px; background: #f8fafc; border-radius: 10px; transition: transform 0.3s ease; }
        .stat-item:hover { transform: translateY(-3px); }
        .stat-value { font-size: 28px; font-weight: 700; color: #667eea; margin-bottom: 8px; }
        .stat-label { font-size: 13px; color: #718096; text-transform: uppercase; letter-spacing: 0.5px; }
        .form-group { margin-bottom: 20px; }
        .form-group label { display: block; margin-bottom: 8px; font-weight: 500; color: #4a5568; }
        .form-group input, .form-group select { width: 100%; padding: 12px 16px; border: 2px solid #e2e8f0; border-radius: 8px; font-size: 14px; transition: border-color 0.3s ease; }
        .form-group input:focus, .form-group select:focus { outline: none; border-color: #667eea; }
        .form-group.checkbox { display: flex; align-items: center; gap: 10px; }
        .form-group.checkbox input { width: auto; }
        .timer-item { background: #f8fafc; padding: 16px; border-radius: 8px; margin-bottom: 12px; border-left: 4px solid #667eea; }
        .timer-item .timer-header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px; }
        .timer-item .timer-time { font-weight: 600; color: #2d3748; }
        .timer-item .timer-actions { display: flex; gap: 8px; }
        .footer { background: rgba(255, 255, 255, 0.9); backdrop-filter: blur(10px); padding: 20px; border-radius: 10px; text-align: center; color: #718096; font-size: 14px; }
        .alert { padding: 16px; border-radius: 8px; margin-bottom: 20px; font-weight: 500; }
        .alert-success { background: #f0fff4; color: #2f855a; border-left: 4px solid #48bb78; }
        .alert-error { background: #fff5f5; color: #e53e3e; border-left: 4px solid #fc8181; }
    </style>
    <script>
        // Page load
        window.onload = function() {
            updateStatus();
            loadConfig();
            loadPresets();
            loadTimers();
            loadStats();
            setInterval(updateStatus, 3000);
        };
        
        // Tab switching
        function switchTab(tabId) {
            document.querySelectorAll('.nav-tab').forEach(tab => tab.classList.remove('active'));
            document.querySelectorAll('.tab-content').forEach(content => content.classList.remove('active'));
            document.getElementById(tabId + '-tab').classList.add('active');
            document.getElementById(tabId + '-content').classList.add('active');
        }
        
        // Update status display
        function updateStatus() {
            fetch('/api/status')
                .then(response => response.json())
                .then(data => {
                    if (data) {
                        document.getElementById('power-status').textContent = data.power ? '开启' : '关闭';
                        document.getElementById('power-status').className = 'status-value ' + (data.power ? 'on' : 'off');
                        
                        document.getElementById('heater-status').textContent = data.heater ? '开启' : '关闭';
                        document.getElementById('heater-status').className = 'status-value ' + (data.heater ? 'on' : 'off');
                        
                        document.getElementById('fan-status').textContent = data.fan ? '开启' : '关闭';
                        document.getElementById('fan-status').className = 'status-value ' + (data.fan ? 'on' : 'off');
                        
                        document.getElementById('temp-display').textContent = data.currentTemp ? data.currentTemp + '°C' : '--°C';
                        document.getElementById('target-temp-display').textContent = data.targetTemp ? data.targetTemp + '°C' : '--°C';
                        document.getElementById('fan-display').textContent = data.fanSpeed ? data.fanSpeed + '%' : '--%';
                        document.getElementById('mode-display').textContent = data.mode || '手动';
                        document.getElementById('gas-display').textContent = data.gasLevel ? data.gasLevel.toFixed(2) + 'V' : '--V';
                        document.getElementById('person-display').textContent = data.personDetected ? '检测到' : '未检测';
                        document.getElementById('alarm-display').textContent = data.isAlarmActive ? '警报中' : '正常';
                        document.getElementById('alarm-display').className = 'status-value ' + (data.isAlarmActive ? 'warning' : 'on');
                        
                        // Update sliders
                        if (data.targetTemp) {
                            const tempSlider = document.getElementById('temp-slider');
                            if (tempSlider.value != data.targetTemp) {
                                tempSlider.value = data.targetTemp;
                                document.getElementById('temp-value').textContent = data.targetTemp;
                            }
                        }
                        if (data.fanSpeed) {
                            const fanSlider = document.getElementById('fan-slider');
                            if (fanSlider.value != data.fanSpeed) {
                                fanSlider.value = data.fanSpeed;
                                document.getElementById('fan-value').textContent = data.fanSpeed;
                            }
                        }
                    }
                })
                .catch(error => console.error('Error:', error));
        }
        
        // Load device config
        function loadConfig() {
            fetch('/api/config')
                .then(response => response.json())
                .then(data => {
                    if (data) {
                        document.getElementById('device-name').value = data.deviceName || 'Smart Heater';
                        document.getElementById('default-temp').value = data.defaultTemp || 25;
                        document.getElementById('default-fan').value = data.defaultFanSpeed || 30;
                        document.getElementById('safety-threshold').value = data.safetyThreshold || 65;
                        document.getElementById('eco-temp').value = data.ecoModeTemp || 18;
                        document.getElementById('night-start').value = data.nightModeStart || 22;
                        document.getElementById('night-end').value = data.nightModeEnd || 7;
                        document.getElementById('brightness').value = data.displayBrightness || 80;
                    }
                });
        }
        
        // Save device config
        function saveConfig() {
            const config = {
                deviceName: document.getElementById('device-name').value,
                defaultTemp: parseInt(document.getElementById('default-temp').value),
                defaultFanSpeed: parseInt(document.getElementById('default-fan').value),
                safetyThreshold: parseInt(document.getElementById('safety-threshold').value),
                ecoModeTemp: parseInt(document.getElementById('eco-temp').value),
                nightModeStart: parseInt(document.getElementById('night-start').value),
                nightModeEnd: parseInt(document.getElementById('night-end').value),
                displayBrightness: parseInt(document.getElementById('brightness').value)
            };
            
            fetch('/api/config', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(config)
            })
            .then(response => response.json())
            .then(data => {
                if (data.success) {
                    showAlert('配置保存成功！', 'success');
                } else {
                    showAlert('配置保存失败', 'error');
                }
            });
        }
        
        // Load presets
        function loadPresets() {
            fetch('/api/presets')
                .then(response => response.json())
                .then(data => {
                    if (data && data.presets) {
                        const presetGrid = document.getElementById('preset-grid');
                        presetGrid.innerHTML = '';
                        data.presets.forEach(preset => {
                            const presetBtn = document.createElement('div');
                            presetBtn.className = 'preset-btn';
                            presetBtn.innerHTML = `
                                <div class="preset-name">${preset.name}</div>
                                <div class="preset-temp">${preset.temp}°C / ${preset.fanSpeed}%</div>
                            `;
                            presetBtn.onclick = () => activatePreset(preset.index);
                            presetGrid.appendChild(presetBtn);
                        });
                    }
                });
        }
        
        // Load timers
        function loadTimers() {
            fetch('/api/timers')
                .then(response => response.json())
                .then(data => {
                    if (data && data.timers) {
                        const timerList = document.getElementById('timer-list');
                        timerList.innerHTML = '';
                        data.timers.forEach(timer => {
                            if (timer.isActive) {
                                const timerItem = document.createElement('div');
                                timerItem.className = 'timer-item';
                                const days = ['周日', '周一', '周二', '周三', '周四', '周五', '周六'];
                                const repeatDays = [];
                                for (let i = 0; i < 7; i++) {
                                    if (timer.repeatDays & (1 << i)) {
                                        repeatDays.push(days[i]);
                                    }
                                }
                                timerItem.innerHTML = `
                                    <div class="timer-header">
                                        <div class="timer-time">${timer.hour.toString().padStart(2, '0')}:${timer.minute.toString().padStart(2, '0')}</div>
                                        <div class="timer-actions">
                                            <button class="btn btn-outline" onclick="editTimer(${timer.id})">编辑</button>
                                            <button class="btn btn-danger" onclick="deleteTimer(${timer.id})">删除</button>
                                        </div>
                                    </div>
                                    <div>操作: ${getActionText(timer.action)}</div>
                                    <div>重复: ${repeatDays.length > 0 ? repeatDays.join(', ') : '每天'}</div>
                                `;
                                timerList.appendChild(timerItem);
                            }
                        });
                    }
                });
        }
        
        // Load stats
        function loadStats() {
            fetch('/api/stats')
                .then(response => response.json())
                .then(data => {
                    if (data) {
                        document.getElementById('total-runtime').textContent = (data.totalRuntime / 60).toFixed(1) + 'h';
                        document.getElementById('today-runtime').textContent = (data.todayRuntime / 60).toFixed(1) + 'h';
                        document.getElementById('power-consumption').textContent = data.totalPowerConsumption.toFixed(2) + 'kWh';
                        document.getElementById('heating-cycles').textContent = data.heatingCycles;
                        document.getElementById('alarms').textContent = data.alarmCount;
                        document.getElementById('person-detections').textContent = data.personDetections;
                        document.getElementById('avg-temp').textContent = data.avgTemp.toFixed(1) + '°C';
                    }
                });
        }
        
        // Control functions
        function controlPower() {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'power', value: !document.getElementById('power-status').textContent.includes('开启') })
            }).then(updateStatus);
        }
        
        function controlHeater() {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'heater', value: !document.getElementById('heater-status').textContent.includes('开启') })
            }).then(updateStatus);
        }
        
        function controlFan() {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'fan', value: !document.getElementById('fan-status').textContent.includes('开启') })
            }).then(updateStatus);
        }
        
        function setTemperature(temp) {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'temperature', value: parseInt(temp) })
            }).then(updateStatus);
        }
        
        function setFanSpeed(speed) {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'fanSpeed', value: parseInt(speed) })
            }).then(updateStatus);
        }
        
        function activatePreset(presetIndex) {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'preset', value: presetIndex })
            }).then(updateStatus);
        }
        
        function setMode(mode) {
            fetch('/api/control', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ action: 'mode', value: mode })
            }).then(updateStatus);
        }
        
        function resetStats() {
            if (confirm('确定要重置统计数据吗？')) {
                fetch('/api/reset-stats', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' }
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        showAlert('统计数据已重置', 'success');
                        loadStats();
                    }
                });
            }
        }
        
        // Helper functions
        function getActionText(action) {
            const actions = {
                0: '开机',
                1: '关机',
                2: '设置温度',
                3: '设置风扇速度',
                4: '切换模式'
            };
            return actions[action] || '未知';
        }
        
        function showAlert(message, type) {
            const alertDiv = document.createElement('div');
            alertDiv.className = 'alert alert-' + type;
            alertDiv.textContent = message;
            const mainContent = document.querySelector('.tab-content.active');
            mainContent.insertBefore(alertDiv, mainContent.firstChild);
            setTimeout(() => {
                alertDiv.remove();
            }, 3000);
        }
        
        // 退出AP模式
        function exitAPMode() {
            if (confirm('确定要退出AP控制模式吗？退出后将切换到联网模式。')) {
                fetch('/api/exit-ap', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' }
                })
                .then(response => response.json())
                .then(data => {
                    if (data.success) {
                        showAlert('AP模式已退出，正在切换到联网模式...', 'success');
                        setTimeout(() => {
                            window.location.reload();
                        }, 2000);
                    } else {
                        showAlert('退出AP模式失败', 'error');
                    }
                })
                .catch(error => {
                    showAlert('网络错误，请稍后重试', 'error');
                });
            }
        }
        
        // Add new timer
        function addTimer() {
            const hour = document.getElementById('timer-hour').value;
            const minute = document.getElementById('timer-minute').value;
            const action = document.getElementById('timer-action').value;
            const value = document.getElementById('timer-value').value;
            const repeatDays = Array.from(document.querySelectorAll('#timer-days input:checked'))
                .reduce((acc, checkbox) => acc | (1 << checkbox.value), 0);
            
            const timer = {
                hour: parseInt(hour),
                minute: parseInt(minute),
                action: parseInt(action),
                value: parseInt(value),
                isActive: true,
                repeatDays: repeatDays
            };
            
            fetch('/api/timers', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ timers: [timer] })
            })
            .then(response => response.json())
            .then(data => {
                if (data.success) {
                    showAlert('定时任务添加成功', 'success');
                    loadTimers();
                }
            });
        }
    </script>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1>智能暖炉 AP控制模式</h1>
            <div class="device-info">
                设备：<span id="device-name-display">Smart Heater</span> | IP：192.168.4.1 | 状态：<span id="ap-status">已启动</span>
            </div>
            <div style="margin-top: 15px;">
                <button class="btn btn-danger" onclick="exitAPMode()">退出AP模式</button>
            </div>
        </div>
        
        <!-- Navigation Tabs -->
        <div class="nav-tabs">
            <div class="nav-tab active" id="dashboard-tab" onclick="switchTab('dashboard')">控制面板</div>
            <div class="nav-tab" id="config-tab" onclick="switchTab('config')">设备配置</div>
            <div class="nav-tab" id="presets-tab" onclick="switchTab('presets')">预设管理</div>
            <div class="nav-tab" id="timers-tab" onclick="switchTab('timers')">定时任务</div>
            <div class="nav-tab" id="stats-tab" onclick="switchTab('stats')">使用统计</div>
        </div>
        
        <!-- Dashboard Tab -->
        <div class="tab-content active" id="dashboard-content">
            <div class="grid">
                <!-- 状态监控 -->
                <div class="card">
                    <h2>实时状态监控</h2>
                    <div class="status">
                        <span class="status-label">电源状态</span>
                        <span class="status-value off" id="power-status">关闭</span>
                    </div>
                    <div class="status">
                        <span class="status-label">加热器</span>
                        <span class="status-value off" id="heater-status">关闭</span>
                    </div>
                    <div class="status">
                        <span class="status-label">风扇</span>
                        <span class="status-value off" id="fan-status">关闭</span>
                    </div>
                    <div class="status">
                        <span class="status-label">当前温度</span>
                        <span class="status-value" id="temp-display">--°C</span>
                    </div>
                    <div class="status">
                        <span class="status-label">目标温度</span>
                        <span class="status-value" id="target-temp-display">--°C</span>
                    </div>
                    <div class="status">
                        <span class="status-label">风扇速度</span>
                        <span class="status-value" id="fan-display">--%</span>
                    </div>
                    <div class="status">
                        <span class="status-label">运行模式</span>
                        <span class="status-value" id="mode-display">手动</span>
                    </div>
                    <div class="status">
                        <span class="status-label">气体浓度</span>
                        <span class="status-value" id="gas-display">--V</span>
                    </div>
                    <div class="status">
                        <span class="status-label">人员检测</span>
                        <span class="status-value" id="person-display">未检测</span>
                    </div>
                    <div class="status">
                        <span class="status-label">安全状态</span>
                        <span class="status-value on" id="alarm-display">正常</span>
                    </div>
                </div>
                
                <!-- 快速控制 -->
                <div class="card">
                    <h2>快速控制</h2>
                    <div style="margin-bottom: 20px;">
                        <button class="btn btn-primary" onclick="controlPower()">电源控制</button>
                        <button class="btn btn-warning" onclick="controlHeater()">加热器</button>
                        <button class="btn btn-success" onclick="controlFan()">风扇</button>
                    </div>
                    
                    <div class="slider-container">
                        <label>目标温度：<span id="temp-value">25</span>°C</label>
                        <input type="range" class="slider" id="temp-slider" min="16" max="30" value="25" oninput="setTemperature(this.value); document.getElementById('temp-value').textContent = this.value;">
                    </div>
                    
                    <div class="slider-container">
                        <label>风扇速度：<span id="fan-value">30</span>%</label>
                        <input type="range" class="slider" id="fan-slider" min="0" max="100" value="30" oninput="setFanSpeed(this.value); document.getElementById('fan-value').textContent = this.value;">
                    </div>
                    
                    <div class="mode-selector">
                        <div class="mode-btn" onclick="setMode('auto')">自动</div>
                        <div class="mode-btn" onclick="setMode('eco')">节能</div>
                        <div class="mode-btn" onclick="setMode('sleep')">睡眠</div>
                        <div class="mode-btn" onclick="setMode('heat')">加热</div>
                    </div>
                </div>
                
                <!-- 预设方案 -->
                <div class="card">
                    <h2>快速预设</h2>
                    <div class="preset-grid" id="preset-grid">
                        <div class="preset-btn" onclick="activatePreset(0)">
                            <div class="preset-name">舒适</div>
                            <div class="preset-temp">25°C / 30%</div>
                        </div>
                        <div class="preset-btn" onclick="activatePreset(1)">
                            <div class="preset-name">睡眠</div>
                            <div class="preset-temp">20°C / 20%</div>
                        </div>
                        <div class="preset-btn" onclick="activatePreset(2)">
                            <div class="preset-name">节能</div>
                            <div class="preset-temp">18°C / 15%</div>
                        </div>
                        <div class="preset-btn" onclick="activatePreset(3)">
                            <div class="preset-name">快速加热</div>
                            <div class="preset-temp">30°C / 80%</div>
                        </div>
                    </div>
                </div>
            </div>
        </div>
        
        <!-- Config Tab -->
        <div class="tab-content" id="config-content">
            <h2>设备详细配置</h2>
            <div class="grid">
                <div class="card">
                    <h2>基本设置</h2>
                    <div class="form-group">
                        <label>设备名称</label>
                        <input type="text" id="device-name" placeholder="输入设备名称">
                    </div>
                    <div class="form-group">
                        <label>默认温度 (°C)</label>
                        <input type="number" id="default-temp" min="16" max="30" placeholder="默认温度">
                    </div>
                    <div class="form-group">
                        <label>默认风扇速度 (%)</label>
                        <input type="number" id="default-fan" min="0" max="100" placeholder="默认风扇速度">
                    </div>
                    <div class="form-group">
                        <label>安全温度阈值 (°C)</label>
                        <input type="number" id="safety-threshold" min="50" max="80" placeholder="安全阈值">
                    </div>
                </div>
                
                <div class="card">
                    <h2>高级设置</h2>
                    <div class="form-group">
                        <label>节能模式温度 (°C)</label>
                        <input type="number" id="eco-temp" min="16" max="22" placeholder="节能温度">
                    </div>
                    <div class="form-group">
                        <label>夜间模式开始 (时)</label>
                        <input type="number" id="night-start" min="0" max="23" placeholder="开始时间">
                    </div>
                    <div class="form-group">
                        <label>夜间模式结束 (时)</label>
                        <input type="number" id="night-end" min="0" max="23" placeholder="结束时间">
                    </div>
                    <div class="form-group">
                        <label>屏幕亮度 (%)</label>
                        <input type="number" id="brightness" min="0" max="100" placeholder="屏幕亮度">
                    </div>
                </div>
            </div>
            <div style="margin-top: 20px; text-align: center;">
                <button class="btn btn-primary" onclick="saveConfig()">保存配置</button>
                <button class="btn btn-outline" onclick="loadConfig()">刷新配置</button>
            </div>
        </div>
        
        <!-- Presets Tab -->
        <div class="tab-content" id="presets-content">
            <h2>预设方案管理</h2>
            <div class="card">
                <h2>预设方案列表</h2>
                <div class="preset-grid" id="preset-grid">
                    <!-- Presets will be loaded via JavaScript -->
                </div>
            </div>
            <div class="card">
                <h2>预设说明</h2>
                <p>预设方案允许您快速切换不同的工作模式，每个预设包含温度、风扇速度和运行模式的组合。</p>
                <ul style="margin-top: 10px; padding-left: 20px;">
                    <li><strong>舒适模式</strong>：适合日常使用的温度和风扇速度</li>
                    <li><strong>睡眠模式</strong>：较低的温度和安静的风扇速度</li>
                    <li><strong>节能模式</strong>：最低的能耗设置</li>
                    <li><strong>快速加热</strong>：最高功率快速升温</li>
                    <li><strong>自定义模式</strong>：根据个人喜好设置</li>
                </ul>
            </div>
        </div>
        
        <!-- Timers Tab -->
        <div class="tab-content" id="timers-content">
            <h2>定时任务管理</h2>
            <div class="grid">
                <div class="card">
                    <h2>添加新定时任务</h2>
                    <div class="form-group">
                        <label>时间</label>
                        <div style="display: flex; gap: 10px;">
                            <input type="number" id="timer-hour" min="0" max="23" placeholder="时">
                            <input type="number" id="timer-minute" min="0" max="59" placeholder="分">
                        </div>
                    </div>
                    <div class="form-group">
                        <label>操作</label>
                        <select id="timer-action">
                            <option value="0">开机</option>
                            <option value="1">关机</option>
                            <option value="2">设置温度</option>
                            <option value="3">设置风扇速度</option>
                            <option value="4">切换模式</option>
                        </select>
                    </div>
                    <div class="form-group">
                        <label>值</label>
                        <input type="number" id="timer-value" placeholder="温度或速度值">
                    </div>
                    <div class="form-group" id="timer-days">
                        <label>重复</label>
                        <div style="display: flex; flex-wrap: wrap; gap: 10px;">
                            <label class="checkbox"><input type="checkbox" value="0"> 周日</label>
                            <label class="checkbox"><input type="checkbox" value="1"> 周一</label>
                            <label class="checkbox"><input type="checkbox" value="2"> 周二</label>
                            <label class="checkbox"><input type="checkbox" value="3"> 周三</label>
                            <label class="checkbox"><input type="checkbox" value="4"> 周四</label>
                            <label class="checkbox"><input type="checkbox" value="5"> 周五</label>
                            <label class="checkbox"><input type="checkbox" value="6"> 周六</label>
                        </div>
                    </div>
                    <button class="btn btn-primary" onclick="addTimer()">添加定时任务</button>
                </div>
                
                <div class="card">
                    <h2>已设置的定时任务</h2>
                    <div id="timer-list">
                        <!-- Timers will be loaded via JavaScript -->
                    </div>
                </div>
            </div>
        </div>
        
        <!-- Stats Tab -->
        <div class="tab-content" id="stats-content">
            <h2>使用统计数据</h2>
            <div class="stats-grid">
                <div class="stat-item">
                    <div class="stat-value" id="total-runtime">0小时</div>
                    <div class="stat-label">总运行时间</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="today-runtime">0小时</div>
                    <div class="stat-label">今日运行</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="power-consumption">0kWh</div>
                    <div class="stat-label">总耗电量</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="heating-cycles">0</div>
                    <div class="stat-label">加热循环</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="alarms">0</div>
                    <div class="stat-label">报警次数</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="person-detections">0</div>
                    <div class="stat-label">人员检测</div>
                </div>
                <div class="stat-item">
                    <div class="stat-value" id="avg-temp">0°C</div>
                    <div class="stat-label">平均温度</div>
                </div>
            </div>
            <div style="margin-top: 30px; text-align: center;">
                <button class="btn btn-danger" onclick="resetStats()">重置统计数据</button>
            </div>
        </div>
        
        <div class="footer">
            <p>智能暖炉 AP控制模式 | 版本 1.0.0 | 基于 ESP32-S3</p>
        </div>
    </div>
</body>
</html>
    )HTML";
    
    server.send(200, "text/html", html);
}

// API: 获取设备状态
void APControl::handleGetStatus() {
    lastConnectionTime = millis();
    DynamicJsonDocument doc(1024);
    
    // 获取当前状态（从回调函数）
    if (onGetStatus) {
        String statusStr = onGetStatus();
        deserializeJson(doc, statusStr);
    } else {
        // 默认状态
        doc["power"] = false;
        doc["heater"] = false;
        doc["fan"] = false;
        doc["currentTemp"] = 20.0;
        doc["targetTemp"] = 25;
        doc["fanSpeed"] = 30;
        doc["mode"] = "manual";
        doc["gasLevel"] = 0.0;
        doc["personDetected"] = false;
        doc["isAlarmActive"] = false;
    }
    
    server.send(200, "application/json", doc.as<String>());
}

// API: 设置控制命令
void APControl::handleSetControl() {
    lastConnectionTime = millis();
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"No data\"}");
        return;
    }
    
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, server.arg("plain"));
    
    String action = doc["action"];
    String value = doc["value"];
    
    LOG_INFO("收到控制命令: %s = %s", action.c_str(), value.c_str());
    
    // 处理控制命令
    if (onControlCommand) {
        uint8_t temp = 25;
        uint8_t fanSpeed = 30;
        bool power = false;
        
        if (action == "temperature") {
            temp = value.toInt();
        } else if (action == "fanSpeed") {
            fanSpeed = value.toInt();
        } else if (action == "power") {
            power = value == "true" || value.toInt() == 1;
        }
        
        onControlCommand(temp, fanSpeed, power);
    }
    
    // 发送响应
    DynamicJsonDocument response(256);
    response["success"] = true;
    response["message"] = "Command executed";
    
    server.send(200, "application/json", response.as<String>());
}

// API: 获取配置
void APControl::handleGetConfig() {
    lastConnectionTime = millis();
    DynamicJsonDocument doc(1024);
    doc["deviceName"] = config.deviceName;
    doc["defaultTemp"] = config.defaultTemp;
    doc["defaultFanSpeed"] = config.defaultFanSpeed;
    doc["safetyThreshold"] = config.safetyThreshold;
    doc["ecoModeTemp"] = config.ecoModeTemp;
    doc["nightModeStart"] = config.nightModeStart;
    doc["nightModeEnd"] = config.nightModeEnd;
    doc["displayBrightness"] = config.displayBrightness;
    
    server.send(200, "application/json", doc.as<String>());
}

// API: 设置配置
void APControl::handleSetConfig() {
    lastConnectionTime = millis();
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"No data\"}");
        return;
    }
    
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, server.arg("plain"));
    
    // 更新配置
    if (doc.containsKey("deviceName")) {
        strcpy(config.deviceName, doc["deviceName"]);
    }
    if (doc.containsKey("defaultTemp")) {
        config.defaultTemp = doc["defaultTemp"];
    }
    if (doc.containsKey("defaultFanSpeed")) {
        config.defaultFanSpeed = doc["defaultFanSpeed"];
    }
    if (doc.containsKey("safetyThreshold")) {
        config.safetyThreshold = doc["safetyThreshold"];
    }
    if (doc.containsKey("ecoModeTemp")) {
        config.ecoModeTemp = doc["ecoModeTemp"];
    }
    if (doc.containsKey("nightModeStart")) {
        config.nightModeStart = doc["nightModeStart"];
    }
    if (doc.containsKey("nightModeEnd")) {
        config.nightModeEnd = doc["nightModeEnd"];
    }
    if (doc.containsKey("displayBrightness")) {
        config.displayBrightness = doc["displayBrightness"];
    }
    
    // 保存配置到文件系统
    if (config.autoSaveConfig) {
        saveConfigToFS();
    }
    
    DynamicJsonDocument response(256);
    response["success"] = true;
    response["message"] = "Configuration saved";
    
    server.send(200, "application/json", response.as<String>());
}

// API: 获取预设
void APControl::handleGetPresets() {
    lastConnectionTime = millis();
    DynamicJsonDocument doc(2048);
    JsonArray presetsArray = doc.createNestedArray("presets");
    
    for (int i = 0; i < 8; i++) {
        JsonObject presetObj = presetsArray.createNestedObject();
        presetObj["index"] = i;
        presetObj["name"] = presets[i].name;
        presetObj["temp"] = presets[i].temp;
        presetObj["fanSpeed"] = presets[i].fanSpeed;
        presetObj["mode"] = presets[i].mode;
        presetObj["isAutoMode"] = presets[i].isAutoMode;
        presetObj["timerHour"] = presets[i].timerHour;
        presetObj["timerMinute"] = presets[i].timerMinute;
        presetObj["isActive"] = presets[i].isActive;
    }
    
    server.send(200, "application/json", doc.as<String>());
}

// API: 设置预设
void APControl::handleSetPresets() {
    lastConnectionTime = millis();
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"No data\"}");
        return;
    }
    
    DynamicJsonDocument doc(2048);
    deserializeJson(doc, server.arg("plain"));
    
    if (doc.containsKey("presets")) {
        JsonArray presetsArray = doc["presets"];
        for (int i = 0; i < 8 && i < presetsArray.size(); i++) {
            JsonObject presetObj = presetsArray[i];
            if (presetObj.containsKey("name")) {
                strcpy(presets[i].name, presetObj["name"]);
            }
            if (presetObj.containsKey("temp")) {
                presets[i].temp = presetObj["temp"];
            }
            if (presetObj.containsKey("fanSpeed")) {
                presets[i].fanSpeed = presetObj["fanSpeed"];
            }
            if (presetObj.containsKey("mode")) {
                presets[i].mode = presetObj["mode"];
            }
            if (presetObj.containsKey("isAutoMode")) {
                presets[i].isAutoMode = presetObj["isAutoMode"];
            }
            if (presetObj.containsKey("timerHour")) {
                presets[i].timerHour = presetObj["timerHour"];
            }
            if (presetObj.containsKey("timerMinute")) {
                presets[i].timerMinute = presetObj["timerMinute"];
            }
            if (presetObj.containsKey("isActive")) {
                presets[i].isActive = presetObj["isActive"];
            }
        }
    }
    
    // 保存配置到文件系统
    if (config.autoSaveConfig) {
        saveConfigToFS();
    }
    
    DynamicJsonDocument response(256);
    response["success"] = true;
    response["message"] = "Presets saved";
    
    server.send(200, "application/json", response.as<String>());
}

// API: 获取定时任务
void APControl::handleGetTimers() {
    lastConnectionTime = millis();
    DynamicJsonDocument doc(2048);
    JsonArray timersArray = doc.createNestedArray("timers");
    
    for (int i = 0; i < 16; i++) {
        JsonObject timerObj = timersArray.createNestedObject();
        timerObj["id"] = timers[i].id;
        timerObj["hour"] = timers[i].hour;
        timerObj["minute"] = timers[i].minute;
        timerObj["action"] = timers[i].action;
        timerObj["value"] = timers[i].value;
        timerObj["isActive"] = timers[i].isActive;
        timerObj["repeatDays"] = timers[i].repeatDays;
    }
    
    server.send(200, "application/json", doc.as<String>());
}

// API: 设置定时任务
void APControl::handleSetTimers() {
    lastConnectionTime = millis();
    if (!server.hasArg("plain")) {
        server.send(400, "application/json", "{\"success\":false,\"message\":\"No data\"}");
        return;
    }
    
    DynamicJsonDocument doc(2048);
    deserializeJson(doc, server.arg("plain"));
    
    if (doc.containsKey("timers")) {
        JsonArray timersArray = doc["timers"];
        for (int i = 0; i < 16 && i < timersArray.size(); i++) {
            JsonObject timerObj = timersArray[i];
            if (timerObj.containsKey("id")) {
                timers[i].id = timerObj["id"];
            }
            if (timerObj.containsKey("hour")) {
                timers[i].hour = timerObj["hour"];
            }
            if (timerObj.containsKey("minute")) {
                timers[i].minute = timerObj["minute"];
            }
            if (timerObj.containsKey("action")) {
                timers[i].action = timerObj["action"];
            }
            if (timerObj.containsKey("value")) {
                timers[i].value = timerObj["value"];
            }
            if (timerObj.containsKey("isActive")) {
                timers[i].isActive = timerObj["isActive"];
            }
            if (timerObj.containsKey("repeatDays")) {
                timers[i].repeatDays = timerObj["repeatDays"];
            }
        }
    }
    
    // 保存配置到文件系统
    if (config.autoSaveConfig) {
        saveConfigToFS();
    }
    
    DynamicJsonDocument response(256);
    response["success"] = true;
    response["message"] = "Timers saved";
    
    server.send(200, "application/json", response.as<String>());
}

// API: 获取统计数据
void APControl::handleGetStats() {
    lastConnectionTime = millis();
    DynamicJsonDocument doc(1024);
    doc["totalRuntime"] = stats.totalRuntime;
    doc["todayRuntime"] = stats.todayRuntime;
    doc["heatingCycles"] = stats.heatingCycles;
    doc["personDetections"] = stats.personDetections;
    doc["avgTemp"] = stats.avgTemp;
    doc["totalPowerConsumption"] = stats.totalPowerConsumption;
    doc["alarmCount"] = stats.alarmCount;
    
    server.send(200, "application/json", doc.as<String>());
}

// API: 重置统计数据
void APControl::handleResetStats() {
    lastConnectionTime = millis();
    resetStats();
    
    DynamicJsonDocument response(256);
    response["success"] = true;
    response["message"] = "Statistics reset";
    
    server.send(200, "application/json", response.as<String>());
}

// 保存配置到文件系统
void APControl::saveConfigToFS() {
    if (!LittleFS.exists("/config.json")) return;
    
    File configFile = LittleFS.open("/config.json", "w");
    if (configFile) {
        DynamicJsonDocument doc(4096);
        
        // 手动序列化配置结构体
        JsonObject configObj = doc.createNestedObject("config");
        configObj["deviceName"] = config.deviceName;
        configObj["defaultTemp"] = config.defaultTemp;
        configObj["defaultFanSpeed"] = config.defaultFanSpeed;
        configObj["safetyThreshold"] = config.safetyThreshold;
        configObj["ecoModeTemp"] = config.ecoModeTemp;
        configObj["nightModeStart"] = config.nightModeStart;
        configObj["nightModeEnd"] = config.nightModeEnd;
        configObj["autoSaveConfig"] = config.autoSaveConfig;
        configObj["enableOTA"] = config.enableOTA;
        configObj["displayBrightness"] = config.displayBrightness;
        
        // 手动序列化预设数组
        JsonArray presetsArray = doc.createNestedArray("presets");
        for (int i = 0; i < 8; i++) {
            JsonObject presetObj = presetsArray.createNestedObject();
            presetObj["name"] = presets[i].name;
            presetObj["temp"] = presets[i].temp;
            presetObj["fanSpeed"] = presets[i].fanSpeed;
            presetObj["mode"] = presets[i].mode;
            presetObj["isAutoMode"] = presets[i].isAutoMode;
            presetObj["timerHour"] = presets[i].timerHour;
            presetObj["timerMinute"] = presets[i].timerMinute;
            presetObj["isActive"] = presets[i].isActive;
        }
        
        // 手动序列化定时任务数组
        JsonArray timersArray = doc.createNestedArray("timers");
        for (int i = 0; i < 16; i++) {
            JsonObject timerObj = timersArray.createNestedObject();
            timerObj["id"] = timers[i].id;
            timerObj["hour"] = timers[i].hour;
            timerObj["minute"] = timers[i].minute;
            timerObj["action"] = timers[i].action;
            timerObj["value"] = timers[i].value;
            timerObj["isActive"] = timers[i].isActive;
            timerObj["repeatDays"] = timers[i].repeatDays;
        }
        
        serializeJson(doc, configFile);
        configFile.close();
        LOG_INFO("配置已保存");
    }
}

// 从文件系统加载配置
void APControl::loadConfigFromFS() {
    if (!LittleFS.exists("/config.json")) {
        LOG_INFO("配置文件不存在，使用默认配置");
        return;
    }
    
    File configFile = LittleFS.open("/config.json", "r");
    if (configFile) {
        DynamicJsonDocument doc(4096);
        deserializeJson(doc, configFile.readString());
        
        if (doc.containsKey("config")) {
            JsonObject configObj = doc["config"];
            // 复制配置数据
            if (configObj.containsKey("deviceName")) {
                strcpy(config.deviceName, configObj["deviceName"]);
            }
            if (configObj.containsKey("defaultTemp")) {
                config.defaultTemp = configObj["defaultTemp"];
            }
            if (configObj.containsKey("defaultFanSpeed")) {
                config.defaultFanSpeed = configObj["defaultFanSpeed"];
            }
            if (configObj.containsKey("safetyThreshold")) {
                config.safetyThreshold = configObj["safetyThreshold"];
            }
            if (configObj.containsKey("ecoModeTemp")) {
                config.ecoModeTemp = configObj["ecoModeTemp"];
            }
            if (configObj.containsKey("nightModeStart")) {
                config.nightModeStart = configObj["nightModeStart"];
            }
            if (configObj.containsKey("nightModeEnd")) {
                config.nightModeEnd = configObj["nightModeEnd"];
            }
            if (configObj.containsKey("autoSaveConfig")) {
                config.autoSaveConfig = configObj["autoSaveConfig"];
            }
            if (configObj.containsKey("enableOTA")) {
                config.enableOTA = configObj["enableOTA"];
            }
            if (configObj.containsKey("displayBrightness")) {
                config.displayBrightness = configObj["displayBrightness"];
            }
        }
        
        // 加载预设
        if (doc.containsKey("presets")) {
            JsonArray presetsArray = doc["presets"];
            for (int i = 0; i < 8 && i < presetsArray.size(); i++) {
                JsonObject presetObj = presetsArray[i];
                if (presetObj.containsKey("name")) {
                    strcpy(presets[i].name, presetObj["name"]);
                }
                if (presetObj.containsKey("temp")) {
                    presets[i].temp = presetObj["temp"];
                }
                if (presetObj.containsKey("fanSpeed")) {
                    presets[i].fanSpeed = presetObj["fanSpeed"];
                }
                if (presetObj.containsKey("mode")) {
                    presets[i].mode = presetObj["mode"];
                }
                if (presetObj.containsKey("isAutoMode")) {
                    presets[i].isAutoMode = presetObj["isAutoMode"];
                }
                if (presetObj.containsKey("timerHour")) {
                    presets[i].timerHour = presetObj["timerHour"];
                }
                if (presetObj.containsKey("timerMinute")) {
                    presets[i].timerMinute = presetObj["timerMinute"];
                }
                if (presetObj.containsKey("isActive")) {
                    presets[i].isActive = presetObj["isActive"];
                }
            }
        }
        
        // 加载定时任务
        if (doc.containsKey("timers")) {
            JsonArray timersArray = doc["timers"];
            for (int i = 0; i < 16 && i < timersArray.size(); i++) {
                JsonObject timerObj = timersArray[i];
                if (timerObj.containsKey("id")) {
                    timers[i].id = timerObj["id"];
                }
                if (timerObj.containsKey("hour")) {
                    timers[i].hour = timerObj["hour"];
                }
                if (timerObj.containsKey("minute")) {
                    timers[i].minute = timerObj["minute"];
                }
                if (timerObj.containsKey("action")) {
                    timers[i].action = timerObj["action"];
                }
                if (timerObj.containsKey("value")) {
                    timers[i].value = timerObj["value"];
                }
                if (timerObj.containsKey("isActive")) {
                    timers[i].isActive = timerObj["isActive"];
                }
                if (timerObj.containsKey("repeatDays")) {
                    timers[i].repeatDays = timerObj["repeatDays"];
                }
            }
        }
        
        configFile.close();
        LOG_INFO("配置已加载");
    }
}

// 更新统计数据
void APControl::updateStats(bool isHeating, float temp, bool personDetected) {
    stats.totalRuntime++;
    stats.todayRuntime++;
    stats.avgTemp = (stats.avgTemp + temp) / 2;
    
    if (isHeating) {
        stats.heatingCycles++;
    }
    
    if (personDetected) {
        stats.personDetections++;
    }
}

// 启动AP
void APControl::startAP() {
    if (!isAPActive) {
        begin();
    }
}

// 停止AP
void APControl::stopAP() {
    if (isAPActive) {
        end();
    }
}

// 重启AP
void APControl::restartAP() {
    if (isAPActive) {
        end();
        delay(1000);
        begin();
    }
}

// 配置管理函数实现
void APControl::setDeviceName(const char* name) {
    strncpy(config.deviceName, name, sizeof(config.deviceName) - 1);
}

void APControl::setDefaultTemp(uint8_t temp) {
    config.defaultTemp = temp;
}

void APControl::setDefaultFanSpeed(uint8_t speed) {
    config.defaultFanSpeed = speed;
}

void APControl::setSafetyThreshold(uint8_t threshold) {
    config.safetyThreshold = threshold;
}

void APControl::setEcoModeTemp(uint8_t temp) {
    config.ecoModeTemp = temp;
}

void APControl::setNightMode(uint8_t start, uint8_t end) {
    config.nightModeStart = start;
    config.nightModeEnd = end;
}

void APControl::setDisplayBrightness(uint8_t brightness) {
    config.displayBrightness = brightness;
}

// 预设管理
bool APControl::setPreset(uint8_t index, const PresetScheme& preset) {
    if (index >= 8) return false;
    presets[index] = preset;
    return true;
}

bool APControl::activatePreset(uint8_t index) {
    if (index >= 8 || !presets[index].isActive) return false;
    
    LOG_INFO("激活预设: %s", presets[index].name);
    
    if (onPresetActivate) {
        onPresetActivate(presets[index]);
    }
    return true;
}

// 定时任务管理
bool APControl::setTimer(uint8_t index, const TimerTask& timer) {
    if (index >= 16) return false;
    timers[index] = timer;
    return true;
}

bool APControl::activateTimer(uint8_t index, bool active) {
    if (index >= 16) return false;
    timers[index].isActive = active;
    return true;
}

// 统计数据管理
void APControl::resetStats() {
    memset(&stats, 0, sizeof(stats));
    LOG_INFO("统计数据已重置");
}