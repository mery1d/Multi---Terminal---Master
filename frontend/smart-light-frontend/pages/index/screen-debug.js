// // 屏幕亮度调试工具
// export const screenDebug = {
//   // 模拟屏幕亮度数据
//   testScreenData: [
//     {
//       update_type: 'screen_state',
//       device_sn: 'ESP8266_ECFABCD4FBB2',
//       data: {
//         type: 'screen_state',
//         brightness: 75,
//         ts: Math.floor(Date.now() / 1000)
//       }
//     },
//     {
//       update_type: 'screen_state',
//       device_sn: 'ESP8266_ECFABCD4FBB2',
//       data: {
//         type: 'screen_state',
//         screen: { brightness: 85 },
//         ts: Math.floor(Date.now() / 1000)
//       }
//     },
//     {
//       update_type: 'screen_state',
//       device_sn: 'ESP8266_ECFABCD4FBB2',
//       data: {
//         type: 'screen_state',
//         screen_brightness: 60,
//         ts: Math.floor(Date.now() / 1000)
//       }
//     }
//   ],

//   // 测试函数
//   testScreenSync: function() {
//     if (typeof window !== 'undefined' && window.updateDeviceState) {
//       console.log('🧪 开始测试屏幕亮度同步...');
      
//       this.testScreenData.forEach((data, index) => {
//         setTimeout(() => {
//           console.log(`测试数据 ${index + 1}:`, data);
//           window.updateDeviceState(data);
//         }, index * 1000);
//       });
//     } else {
//       console.log('❌ 调试环境未准备好');
//     }
//   }
// };