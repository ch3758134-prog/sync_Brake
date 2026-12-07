import App from './App.vue'
import { createSSRApp } from 'vue'
import * as Pinia from 'pinia'

export function createApp() {
  const app = createSSRApp(App)
  app.use(Pinia.createPinia())

  // HBuilderX 内置 Pinia；按 uni-app 官方入口契约同时返回 Pinia。
  return { app, Pinia }
}
