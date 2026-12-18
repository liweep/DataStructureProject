import { ref } from 'vue'

import { ApiError } from '@/api/client'
import { useUiStore } from '@/stores/ui'

/*
 * 统一的异步任务包装：维护 loading、把失败转成 toast，
 * 并用递增令牌丢弃过期响应（快速切页时避免旧结果覆盖新结果）。
 */
export function useAsyncTask(defaultError = '操作失败') {
  const ui = useUiStore()
  const loading = ref(false)
  let seq = 0

  async function run<T>(task: () => Promise<T>, errorText = defaultError): Promise<T | null> {
    const token = (seq += 1)

    loading.value = true
    try {
      const result = await task()

      return token === seq ? result : null
    } catch (err) {
      if (token === seq) {
        ui.push(err instanceof ApiError ? err.message : errorText, 'error')
      }
      return null
    } finally {
      if (token === seq) {
        loading.value = false
      }
    }
  }

  return { loading, run }
}
