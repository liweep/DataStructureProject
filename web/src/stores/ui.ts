import { defineStore } from 'pinia'
import { ref } from 'vue'

export interface ToastItem {
  id: number
  type: 'success' | 'error'
  message: string
}

let seed = 0

export const useUiStore = defineStore('ui', () => {
  const toasts = ref<ToastItem[]>([])

  function push(message: string, type: 'success' | 'error' = 'success') {
    const id = ++seed
    toasts.value.push({ id, type, message })
    window.setTimeout(() => dismiss(id), type === 'error' ? 5200 : 3000)
  }

  function dismiss(id: number) {
    toasts.value = toasts.value.filter((item) => item.id !== id)
  }

  return { toasts, push, dismiss }
})
