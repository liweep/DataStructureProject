import { reactive } from 'vue'

import { api } from '@/api/client'

/*
 * 封面：外网接口一次 1~2 秒，单线程服务要排队，
 * 因此做进程内缓存 + 并发上限 2 + 失败也缓存（null），避免滚动列表时重复请求。
 */

const cache = reactive<Record<string, string | null>>({})
const inflight = new Map<string, Promise<void>>()
const queue: Array<() => Promise<void>> = []
const MAX_PARALLEL = 2
let running = 0

function pump() {
  while (running < MAX_PARALLEL && queue.length > 0) {
    const task = queue.shift()!

    running += 1
    void task().finally(() => {
      running -= 1
      pump()
    })
  }
}

export function coverKey(title: string, artist: string): string {
  return `${title.trim()}|${artist.trim()}`
}

/* 未解析或解析失败时返回空串，调用方用渐变兜底 */
export function coverUrl(title: string, artist: string): string {
  return cache[coverKey(title, artist)] ?? ''
}

export function ensureCover(title: string, artist: string): Promise<void> {
  const key = coverKey(title, artist)
  const cached = inflight.get(key)

  if (key in cache || cached) {
    return cached ?? Promise.resolve()
  }

  const task = new Promise<void>((resolve) => {
    queue.push(async () => {
      if (!(key in cache)) {
        try {
          const result = await api.musicCover(title, artist)
          cache[key] = result.ok && result.cover ? result.cover : null
        } catch {
          cache[key] = null
        }
      }
      inflight.delete(key)
      resolve()
    })
    pump()
  })

  inflight.set(key, task)
  return task
}
