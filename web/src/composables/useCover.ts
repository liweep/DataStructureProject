import { reactive } from 'vue'

import { api } from '@/api/client'

/*
 * 封面缓存：内存 + localStorage 双层。
 * - 成功拿到的封面直链长期有效，直接复用，不再请求；
 * - 解析失败的记录 24 小时后重试，避免一次网络抖动就永久没有封面；
 * - 上限 1200 条，超出按时间淘汰最旧的，防止撑爆 localStorage；
 * - 请求并发上限 2（C 服务是单线程，发太多只会排队）。
 */

interface CoverEntry {
  url: string | null
  at: number
}

const STORAGE_KEY = 'musicbox:covers:v1'
const MAX_ENTRIES = 1200
const FAIL_TTL = 24 * 60 * 60 * 1000
const MAX_PARALLEL = 2

function loadEntries(): Record<string, CoverEntry> {
  try {
    if (typeof localStorage === 'undefined') {
      return {}
    }
    const raw = localStorage.getItem(STORAGE_KEY)

    if (!raw) {
      return {}
    }
    const parsed = JSON.parse(raw) as Record<string, CoverEntry>

    return parsed && typeof parsed === 'object' ? parsed : {}
  } catch {
    return {}
  }
}

const entries = loadEntries()
const cache = reactive<Record<string, string | null>>({})

Object.keys(entries).forEach((key) => {
  cache[key] = entries[key].url
})

const inflight = new Map<string, Promise<void>>()
const queue: Array<() => Promise<void>> = []
let running = 0
let saveTimer = 0

function persist() {
  try {
    if (typeof localStorage === 'undefined') {
      return
    }
    const keys = Object.keys(entries)

    if (keys.length > MAX_ENTRIES) {
      keys
        .sort((a, b) => entries[a].at - entries[b].at)
        .slice(0, keys.length - MAX_ENTRIES)
        .forEach((key) => delete entries[key])
    }
    localStorage.setItem(STORAGE_KEY, JSON.stringify(entries))
  } catch {
    /* 隐私模式或配额不足时忽略，退化为纯内存缓存 */
  }
}

function schedulePersist() {
  if (saveTimer) {
    return
  }
  saveTimer = window.setTimeout(() => {
    saveTimer = 0
    persist()
  }, 800)
}

function remember(key: string, url: string | null) {
  entries[key] = { url, at: Date.now() }
  cache[key] = url
  schedulePersist()
}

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
  const pending = inflight.get(key)

  if (pending) {
    return pending
  }

  const entry = entries[key]

  if (entry) {
    const failedRecently = entry.url === null && Date.now() - entry.at < FAIL_TTL

    if (entry.url || failedRecently) {
      return Promise.resolve()
    }
  }

  const task = new Promise<void>((resolve) => {
    queue.push(async () => {
      if (!(key in cache)) {
        try {
          const result = await api.musicCover(title, artist)

          remember(key, result.ok && result.cover ? result.cover : null)
        } catch {
          remember(key, null)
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
