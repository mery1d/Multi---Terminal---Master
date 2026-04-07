/**
 * 灯光模式配置
 * 定义所有支持的灯光模式及其属性
 */

export const LIGHT_MODES = {
  1: { code: 1, name: 'normal', label: '普通模式', icon: '💡' },
  2: { code: 2, name: 'breathing', label: '呼吸模式', icon: '🌊' },
  3: { code: 3, name: 'rainbow', label: '彩虹模式', icon: '🌈' },
  4: { code: 4, name: 'strobe', label: '频闪模式', icon: '⚡' }
};

// 反向映射：名称到代码
export const MODE_NAME_TO_CODE = {
  'normal': 1,
  'breathing': 2,
  'rainbow': 3,
  'strobe': 4
};

/**
 * 根据模式名称获取模式信息
 * @param {string} modeName - 模式名称
 * @returns {Object} 模式信息对象
 */
export function getModeInfo(modeName) {
  return Object.values(LIGHT_MODES).find(item => item.name === modeName) || 
         Object.values(LIGHT_MODES).find(item => item.code === modeName) ||
         LIGHT_MODES[1]; // 默认返回普通模式
}

/**
 * 获取所有可用模式列表
 * @returns {Array} 模式列表
 */
export function getAvailableModes() {
  return Object.values(LIGHT_MODES);
}