import { defineConfig } from 'vite'
import uni from '@dcloudio/vite-plugin-uni'

export default defineConfig({
  // 配置uni-app项目根目录
  base: './',
  resolve: {
    alias: {
      '@': '/' 
    }
  },
  plugins: [uni()],
  server: {
    port: 3000,
    open: true
  },
  // 针对 H5 平台的构建配置
  build: {
    // 禁用代码拆分（如果启用了的话）
    rollupOptions: {
      output: {
        // 移除代码拆分相关配置，或指定支持的格式
        format: 'esm', // 明确指定为 ES 模块格式
        manualChunks: undefined // 禁用手动代码拆分
      }
    }
  },
  // 针对不同平台的配置
  uni: {
    // 可以在这里添加平台特定配置
    h5: {
      devServer: {
        // H5 开发服务器配置
      }
    }
  },
  // 解决uni-icons组件警告
  vueCompilerOptions: {
    isCustomElement: tag => tag.startsWith('uni-')
  }
})
