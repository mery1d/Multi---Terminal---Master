#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
WebSocket延迟测试工具
用于直接测量WebSocket推送的延迟性能
"""
import json
import time
import threading
import random
import uuid
import asyncio
import websockets
import statistics
from datetime import datetime
import matplotlib.pyplot as plt

# 配置
WEBSOCKET_URL = "ws://localhost:5001/ws"
TEST_USER_ID = "1"  # 替换为实际的测试用户ID
TEST_DURATION_SECONDS = 20  # 测试持续时间
MESSAGE_INTERVAL_MS = 300  # 消息间隔

# 测试数据存储
latency_data = []
success_count = 0
fail_count = 0
message_times = {}
start_time = None

class WebSocketLatencyTester:
    def __init__(self):
        self.ws_client = None
        self.test_running = False
        
    def start_test(self):
        """启动测试"""
        global start_time
        start_time = time.time()
        self.test_running = True
        
        # 启动WebSocket客户端
        ws_thread = threading.Thread(target=self._start_websocket_client)
        ws_thread.daemon = True
        ws_thread.start()
        
        # 等待WebSocket连接建立
        time.sleep(2)
        
        # 启动消息发送线程
        send_thread = threading.Thread(target=self._send_test_messages)
        send_thread.daemon = True
        send_thread.start()
        
        # 等待测试完成
        self._wait_for_test_completion()
        

    
    async def _websocket_handler(self):
        """WebSocket消息处理"""
        try:
            async with websockets.connect(WEBSOCKET_URL) as websocket:
                self.ws_client = websocket
                print(f"🌐 WebSocket已连接到 {WEBSOCKET_URL}")
                
                # 发送身份验证
                auth_data = {
                    "type": "auth",
                    "user_id": TEST_USER_ID
                }
                await websocket.send(json.dumps(auth_data))
                
                # 处理WebSocket消息
                while self.test_running:
                    try:
                        message = await asyncio.wait_for(websocket.recv(), timeout=0.1)
                        self._process_websocket_message(message)
                    except asyncio.TimeoutError:
                        continue
                    except websockets.exceptions.ConnectionClosed:
                        print("❌ WebSocket连接已关闭")
                        self.test_running = False
                        break
                    except Exception as e:
                        print(f"❌ WebSocket消息处理错误: {e}")
        except Exception as e:
            print(f"❌ WebSocket连接失败: {e}")
            self.test_running = False
    
    def _process_websocket_message(self, message):
        """处理WebSocket消息并计算延迟"""
        global success_count, fail_count
        
        try:
            data = json.loads(message)
            # 检查是否是我们的测试消息
            if "test_id" in data:
                test_id = data["test_id"]
                if test_id in message_times:
                    # 计算延迟（毫秒）
                    send_time = message_times[test_id]
                    receive_time = time.time() * 1000
                    latency = receive_time - send_time
                    
                    # 记录延迟数据
                    latency_data.append(latency)
                    success_count += 1
                    
                    # 打印实时延迟信息（每5条消息打印一次）
                    if success_count % 5 == 0:
                        avg_latency = statistics.mean(latency_data[-5:])
                        print(f"✅ 已接收 {success_count} 条消息，最近5条平均延迟: {avg_latency:.2f}ms")
                    
                    # 删除已处理的消息时间记录
                    del message_times[test_id]
            # 也检查其他可能的消息格式（为了兼容服务器可能的推送格式）
            elif "t" in data and "d" in data and "ts" in data:
                # 检查是否是服务器推送的测试消息
                if isinstance(data["d"], dict) and "test_id" in data["d"]:
                    test_id = data["d"]["test_id"]
                    if test_id in message_times:
                        send_time = message_times[test_id]
                        receive_time = time.time() * 1000
                        latency = receive_time - send_time
                        
                        latency_data.append(latency)
                        success_count += 1
                        
                        if success_count % 5 == 0:
                            avg_latency = statistics.mean(latency_data[-5:])
                            print(f"✅ 已接收 {success_count} 条消息，最近5条平均延迟: {avg_latency:.2f}ms")
                        
                        del message_times[test_id]
        except Exception as e:
            fail_count += 1
            print(f"❌ 处理WebSocket消息失败: {e}")
    
    def _start_websocket_client(self):
        """启动WebSocket客户端"""
        loop = asyncio.new_event_loop()
        asyncio.set_event_loop(loop)
        loop.run_until_complete(self._websocket_handler())
    
    def _send_test_messages(self):
        """直接通过WebSocket发送测试消息"""
        if not self.ws_client:
            print("❌ WebSocket客户端未初始化，等待连接...")
            # 等待WebSocket连接建立
            wait_time = 0
            while not self.ws_client and wait_time < 5 and self.test_running:
                time.sleep(0.5)
                wait_time += 0.5
            
            if not self.ws_client:
                print("❌ WebSocket连接超时，无法发送测试消息")
                return
        
        elapsed = 0
        while self.test_running and elapsed < TEST_DURATION_SECONDS:
            try:
                # 生成测试消息ID
                test_id = str(uuid.uuid4())
                
                # 创建测试消息
                timestamp_ms = int(time.time() * 1000)
                
                # 保存发送时间
                message_times[test_id] = timestamp_ms
                
                # 创建测试消息体（直接调用服务器的推送接口）
                # 这里模拟不同类型的消息，测试不同场景下的延迟
                message_types = [
                    # 场景1: 发送测试命令，让服务器推送响应
                    {
                        "type": "test_push",
                        "test_id": test_id,
                        "timestamp": timestamp_ms,
                        "data_type": "light_state",
                        "data": {
                            "on": random.choice([True, False]),
                            "brightness": random.randint(1, 100)
                        }
                    },
                    # 场景2: 发送设备状态更新请求
                    {
                        "type": "test_push",
                        "test_id": test_id,
                        "timestamp": timestamp_ms,
                        "data_type": "screen_state",
                        "data": {
                            "text": f"Test {success_count+1}",
                            "color": "#%06x" % random.randint(0, 0xFFFFFF)
                        }
                    },
                    # 场景3: 发送传感器数据更新
                    {
                        "type": "test_push",
                        "test_id": test_id,
                        "timestamp": timestamp_ms,
                        "data_type": "sensor_data",
                        "data": {
                            "temperature": round(random.uniform(20, 30), 2),
                            "humidity": round(random.uniform(40, 70), 2)
                        }
                    }
                ]
                
                # 随机选择一个消息类型发送
                test_message = random.choice(message_types)
                
                # 在独立的异步线程中发送消息
                loop = asyncio.new_event_loop()
                asyncio.set_event_loop(loop)
                loop.run_until_complete(self.ws_client.send(json.dumps(test_message)))
                loop.close()
                
                # 等待指定间隔
                time.sleep(MESSAGE_INTERVAL_MS / 1000.0)
                elapsed = time.time() - start_time
            except Exception as e:
                print(f"❌ 发送测试消息失败: {e}")
                time.sleep(0.1)  # 发生错误时短暂暂停
    
    def _wait_for_test_completion(self):
        """等待测试完成并生成报告"""
        while self.test_running:
            elapsed = time.time() - start_time
            if elapsed >= TEST_DURATION_SECONDS:
                self.test_running = False
                break
            time.sleep(0.5)
        
        # 生成测试报告
        self._generate_report()
    
    def _generate_report(self):
        """生成测试报告"""
        print("\n=====================================")
        print("📊 WebSocket延迟测试报告")
        print("=====================================")
        print(f"测试时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"测试持续时间: {TEST_DURATION_SECONDS}秒")
        print(f"消息间隔: {MESSAGE_INTERVAL_MS}毫秒")
        print(f"发送消息数: {len(message_times) + success_count + fail_count}")
        print(f"成功接收: {success_count}条")
        print(f"失败: {fail_count}条")
        
        if latency_data:
            # 计算统计数据
            min_latency = min(latency_data)
            max_latency = max(latency_data)
            avg_latency = statistics.mean(latency_data)
            median_latency = statistics.median(latency_data)
            
            # 计算百分位数
            sorted_latencies = sorted(latency_data)
            p90_latency = sorted_latencies[int(len(sorted_latencies) * 0.9)]
            p95_latency = sorted_latencies[int(len(sorted_latencies) * 0.95)]
            p99_latency = sorted_latencies[int(len(sorted_latencies) * 0.99)]
            
            print(f"\n延迟统计 (毫秒):")
            print(f"最小值: {min_latency:.2f}ms")
            print(f"最大值: {max_latency:.2f}ms")
            print(f"平均值: {avg_latency:.2f}ms")
            print(f"中位数: {median_latency:.2f}ms")
            print(f"90%分位数: {p90_latency:.2f}ms")
            print(f"95%分位数: {p95_latency:.2f}ms")
            print(f"99%分位数: {p99_latency:.2f}ms")
            
            # 绘制延迟分布图
            self._plot_latency_distribution()
        else:
            print("\n❌ 没有收集到有效的延迟数据")
        
        print("=====================================")
    
    def _plot_latency_distribution(self):
        """绘制延迟分布图"""
        try:
            plt.figure(figsize=(10, 6))
            plt.hist(latency_data, bins=min(50, len(latency_data)), alpha=0.7, color='blue')
            plt.title('WebSocket推送延迟分布')
            plt.xlabel('延迟 (毫秒)')
            plt.ylabel('频率')
            plt.grid(True)
            
            # 添加统计线
            plt.axvline(statistics.mean(latency_data), color='red', linestyle='dashed', linewidth=2, label=f'平均值: {statistics.mean(latency_data):.2f}ms')
            plt.axvline(statistics.median(latency_data), color='green', linestyle='dashed', linewidth=2, label=f'中位数: {statistics.median(latency_data):.2f}ms')
            
            plt.legend()
            
            # 保存图表
            chart_file = f"ws_latency_test_{datetime.now().strftime('%Y%m%d_%H%M%S')}.png"
            plt.savefig(chart_file)
            print(f"📈 延迟分布图已保存至: {chart_file}")
            
            # 如果可能，显示图表
            try:
                plt.show(block=False)
                plt.pause(2)  # 显示2秒后关闭
                plt.close()
            except:
                pass
        except Exception as e:
            print(f"❌ 绘制延迟分布图失败: {e}")

if __name__ == "__main__":
    print("🚀 WebSocket延迟测试工具启动...")
    print(f"🔧 测试配置: 用户ID={TEST_USER_ID}, 持续时间={TEST_DURATION_SECONDS}秒, 消息间隔={MESSAGE_INTERVAL_MS}毫秒")
    
    tester = WebSocketLatencyTester()
    tester.start_test()