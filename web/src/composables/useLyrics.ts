import { computed, ref } from 'vue'

import { api } from '@/api/client'
import { usePlayerStore } from '@/stores/player'
import { activeLineIndex, parseLrc, type LyricLine } from '@/utils/lrc'

const cache = new Map<string, LyricLine[]>()
let seq = 0

/* 歌词：与封面一样做进程内缓存，同一首歌只请求一次 */
export function useLyrics() {
  const player = usePlayerStore()

  const lines = ref<LyricLine[]>([])
  const loading = ref(false)
  const status = ref<'idle' | 'ok' | 'none'>('idle')

  const activeIndex = computed(() => activeLineIndex(lines.value, player.elapsed))

  async function load(title: string, artist: string) {
    const key = `${title}|${artist}`
    const cached = cache.get(key)

    if (cached) {
      lines.value = cached
      status.value = cached.length > 0 ? 'ok' : 'none'
      return
    }

    const token = (seq += 1)
    lines.value = []
    loading.value = true
    status.value = 'idle'

    try {
      const result = await api.musicLyric(title, artist)
      if (token !== seq) {
        return
      }
      const parsed = result.ok && result.lyric ? parseLrc(result.lyric) : []

      cache.set(key, parsed)
      lines.value = parsed
      status.value = parsed.length > 0 ? 'ok' : 'none'
    } catch {
      if (token === seq) {
        cache.set(key, [])
        status.value = 'none'
      }
    } finally {
      if (token === seq) {
        loading.value = false
      }
    }
  }

  function reset() {
    seq += 1
    lines.value = []
    status.value = 'idle'
    loading.value = false
  }

  return { lines, activeIndex, loading, status, load, reset }
}
