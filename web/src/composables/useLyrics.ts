import { computed, ref } from 'vue'

import { api } from '@/api/client'
import { usePlayerStore } from '@/stores/player'
import { activeLineIndex, parseLyrics, type LyricLine } from '@/utils/lrc'

/*
 * 歌词：两级来源 + localStorage 缓存。
 * 1) 后端 /api/music/lyric（网易云）；
 * 2) 拿不到就直连 LRCLIB（允许跨域），纯文本歌词也接受，只要"有词"就展示；
 * 3) 成功的歌词长期缓存，失败的记 24 小时，避免每次打开都重新请求。
 */

interface LyricEntry {
  lines: LyricLine[]
  timed: boolean
  source: string
  at: number
}

interface FoundLyrics {
  lines: LyricLine[]
  timed: boolean
  source: string
}

const STORAGE_KEY = 'musicbox:lyrics:v1'
const MAX_ENTRIES = 600
const FAIL_TTL = 24 * 60 * 60 * 1000
const REQUEST_TIMEOUT = 9000

function loadEntries(): Record<string, LyricEntry> {
  try {
    if (typeof localStorage === 'undefined') {
      return {}
    }
    const raw = localStorage.getItem(STORAGE_KEY)

    if (!raw) {
      return {}
    }
    const parsed = JSON.parse(raw) as Record<string, LyricEntry>

    return parsed && typeof parsed === 'object' ? parsed : {}
  } catch {
    return {}
  }
}

const entries = loadEntries()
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
    /* 配额不足时退化为纯内存缓存 */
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

function normalize(text: string): string {
  return text.replace(/\s+/g, '').toLowerCase()
}

async function fetchFromLrclib(title: string, artist: string): Promise<FoundLyrics | null> {
  const controller = new AbortController()
  const timer = window.setTimeout(() => controller.abort(), REQUEST_TIMEOUT)

  try {
    const query = new URLSearchParams({ track_name: title, artist_name: artist })
    const response = await fetch(`https://lrclib.net/api/search?${query.toString()}`, {
      signal: controller.signal
    })

    if (!response.ok) {
      return null
    }

    const list = (await response.json()) as Array<{
      artistName?: string
      syncedLyrics?: string | null
      plainLyrics?: string | null
    }>

    if (!Array.isArray(list)) {
      return null
    }

    const want = normalize(artist)
    const matched = list.filter((item) => {
      const got = normalize(item.artistName ?? '')

      return got !== '' && (got.includes(want) || want.includes(got))
    })
    const ordered = [...matched, ...list.filter((item) => !matched.includes(item))]

    for (const item of ordered.slice(0, 8)) {
      const raw = item.syncedLyrics || item.plainLyrics

      if (!raw) {
        continue
      }
      const parsed = parseLyrics(raw)

      if (parsed.lines.length > 0) {
        return { lines: parsed.lines, timed: parsed.timed, source: 'lrclib' }
      }
    }
    return null
  } catch {
    return null
  } finally {
    window.clearTimeout(timer)
  }
}

let seq = 0

export function useLyrics() {
  const player = usePlayerStore()

  const lines = ref<LyricLine[]>([])
  const timed = ref(true)
  const loading = ref(false)
  const status = ref<'idle' | 'ok' | 'none'>('idle')
  const source = ref('')

  const activeIndex = computed(() =>
    timed.value ? activeLineIndex(lines.value, player.elapsed) : -1
  )

  function apply(entry: LyricEntry) {
    lines.value = entry.lines
    timed.value = entry.timed
    source.value = entry.source
    status.value = entry.lines.length > 0 ? 'ok' : 'none'
  }

  function reset() {
    seq += 1
    lines.value = []
    timed.value = true
    source.value = ''
    status.value = 'idle'
    loading.value = false
  }

  async function load(title: string, artist: string) {
    const key = `${title}|${artist}`
    const cached = entries[key]

    if (cached) {
      if (cached.lines.length > 0) {
        apply(cached)
        return
      }
      if (Date.now() - cached.at < FAIL_TTL) {
        apply(cached)
        return
      }
    }

    const token = (seq += 1)
    lines.value = []
    timed.value = true
    source.value = ''
    loading.value = true
    status.value = 'idle'

    let found: FoundLyrics | null = null

    try {
      const result = await api.musicLyric(title, artist)

      if (result.ok && result.lyric) {
        const parsed = parseLyrics(result.lyric)

        if (parsed.lines.length > 0) {
          found = { lines: parsed.lines, timed: parsed.timed, source: 'netease' }
        }
      }
    } catch {
      found = null
    }

    if (token !== seq) {
      return
    }

    if (!found) {
      found = await fetchFromLrclib(title, artist)
      if (token !== seq) {
        return
      }
    }

    if (found) {
      const entry: LyricEntry = { ...found, at: Date.now() }

      entries[key] = entry
      schedulePersist()
      apply(entry)
    } else {
      const entry: LyricEntry = { lines: [], timed: true, source: 'none', at: Date.now() }

      entries[key] = entry
      schedulePersist()
      apply(entry)
    }
    loading.value = false
  }

  return { lines, timed, activeIndex, loading, status, source, load, reset }
}
