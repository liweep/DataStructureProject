import { defineStore } from 'pinia'
import { computed, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { Song } from '@/api/types'
import {
  audioDuration,
  bindAudioHandlers,
  pauseAudio,
  realAudio,
  resumeAudio,
  seekAudio,
  startAudio,
  stopAudio
} from '@/composables/useAudioEngine'
import { useLibraryStore } from './library'
import { useUiStore } from './ui'

export const usePlayerStore = defineStore('player', () => {
  const ui = useUiStore()
  const library = useLibraryStore()

  const playlist = ref<Song[]>([])
  const history = ref<Song[]>([])
  const current = ref<Song | null>(null)
  const playing = ref(false)
  const elapsed = ref(0)
  const busy = ref(false)

  let timer = 0
  let queueIndex = -1
  let advancing = false
  let playToken = 0

  const duration = computed(() => {
    if (realAudio.value && audioDuration.value > 0) {
      return audioDuration.value
    }
    return current.value?.durationSec ?? 0
  })
  const progress = computed(() =>
    duration.value > 0 ? Math.min(100, (elapsed.value / duration.value) * 100) : 0
  )

  /* 音频引擎的回调：真实播放时用音频时间，暂停/结束时同步状态 */
  bindAudioHandlers({
    onTime: (seconds) => {
      elapsed.value = Math.min(seconds, duration.value)
    },
    onEnded: () => {
      void next()
    },
    onPlay: () => {
      playing.value = true
    },
    onPause: () => {
      playing.value = false
      clearTimer()
    }
  })

  function fail(err: unknown, fallback = '操作失败') {
    ui.push(err instanceof ApiError ? err.message : fallback, 'error')
  }

  function clearTimer() {
    if (timer) {
      window.clearInterval(timer)
      timer = 0
    }
  }

  function startTimer() {
    clearTimer()
    timer = window.setInterval(tick, 250)
  }

  /* 拿不到在线音源时，按时长模拟推进，保证进度条与自动下一首仍可用 */
  function tick() {
    if (!playing.value || !current.value) {
      return
    }
    elapsed.value = Math.min(duration.value, elapsed.value + 0.25)
    if (elapsed.value >= duration.value) {
      void next()
    }
  }

  async function startPlayback(song: Song) {
    playToken += 1
    const token = playToken

    clearTimer()
    stopAudio()
    elapsed.value = 0
    playing.value = true

    let url = ''
    try {
      const result = await api.resolveMusic(song.title, song.artist)
      url = result.ok && result.url ? result.url : ''
    } catch {
      url = ''
    }
    if (token !== playToken) {
      return
    }

    if (url && (await startAudio(url))) {
      if (token !== playToken) {
        stopAudio()
        return
      }
      playing.value = true
      return
    }
    if (token !== playToken) {
      return
    }

    stopAudio()
    playing.value = true
    startTimer()
  }

  function stopPlayback() {
    playToken += 1
    playing.value = false
    clearTimer()
    stopAudio()
  }

  /* ---------- 队列与历史 ---------- */

  function syncQueueIndex() {
    if (!current.value) {
      queueIndex = -1
      return
    }
    queueIndex = playlist.value.findIndex((song) => song.id === current.value?.id)
  }

  async function refreshPlaylist() {
    try {
      const result = await api.playlist()
      playlist.value = result.items
      library.syncCounters(result.count, history.value.length)
    } catch (err) {
      fail(err, '播放列表加载失败')
    }
  }

  async function refreshHistory() {
    try {
      const result = await api.history()
      history.value = result.items
      if (!result.current) {
        stopPlayback()
        current.value = null
        elapsed.value = 0
        queueIndex = -1
      }
      library.syncCounters(playlist.value.length, result.count)
    } catch (err) {
      fail(err, '播放历史加载失败')
    }
  }

  async function refreshAll() {
    await Promise.all([refreshPlaylist(), refreshHistory()])
  }

  async function addToPlaylist(id: number, position?: number) {
    busy.value = true
    try {
      const result =
        position === undefined
          ? await api.playlistAppend(id)
          : await api.playlistInsert(id, position)
      if (result.playlist) {
        playlist.value = result.playlist.items
        library.syncCounters(result.playlist.count, history.value.length)
        if (queueIndex >= 0) {
          syncQueueIndex()
        }
      }
      ui.push(result.message)
    } catch (err) {
      fail(err)
    } finally {
      busy.value = false
    }
  }

  async function removeFromPlaylist(id: number) {    busy.value = true
    try {
      const result = await api.playlistRemove(id)
      await refreshPlaylist()
      syncQueueIndex()
      ui.push(result.message)
    } catch (err) {
      fail(err)
    } finally {
      busy.value = false
    }
  }

  async function clearPlaylist() {
    busy.value = true
    try {
      const result = await api.playlistClear()
      playlist.value = []
      queueIndex = -1
      library.syncCounters(0, history.value.length)
      ui.push(result.message)
    } catch (err) {
      fail(err)
    } finally {
      busy.value = false
    }
  }

  /* 批量追加（只补队列里没有的），用于"播放推荐列表中的某一首" */
  async function addManyToPlaylist(ids: number[]) {
    const existing = new Set(playlist.value.map((song) => song.id))
    const missing = ids.filter((id) => !existing.has(id))

    if (missing.length === 0) {
      return
    }
    busy.value = true
    try {
      for (const id of missing) {
        await api.playlistAppend(id)
      }
      await refreshPlaylist()
      ui.push(`已将 ${missing.length} 首加入播放列表`)
    } catch (err) {
      fail(err, '批量加入失败')
    } finally {
      busy.value = false
    }
  }

  /* 播放一首：写入播放历史（压栈），从 0 开始计时 */
  async function play(id: number, silent = false) {
    busy.value = true
    try {
      const result = await api.historyPlay(id)
      current.value = result.current
      await startPlayback(result.current)
      syncQueueIndex()
      await refreshHistory()
      if (!silent) {
        ui.push(result.message)
      }
    } catch (err) {
      fail(err)
    } finally {
      busy.value = false
    }
  }

  async function playAll(songs: Song[]) {
    if (songs.length === 0) {
      return
    }
    queueIndex = 0
    await play(songs[0].id, true)
    ui.push(`开始播放队列，共 ${songs.length} 首`)
  }

  /* 播放器控制 */
  function toggle() {
    if (!current.value) {
      if (playlist.value.length > 0) {
        queueIndex = 0
        void play(playlist.value[0].id, true)
      }
      return
    }
    if (playing.value) {
      playing.value = false
      clearTimer()
      if (realAudio.value) {
        pauseAudio()
      }
      return
    }
    if (realAudio.value) {
      if (elapsed.value >= duration.value) {
        seekAudio(0)
      }
      playing.value = true
      void resumeAudio().then((ok) => {
        if (!ok) {
          playing.value = false
        }
      })
      return
    }
    if (elapsed.value >= duration.value) {
      elapsed.value = 0
    }
    playing.value = true
    startTimer()
  }

  function seek(seconds: number) {
    if (!current.value) {
      return
    }
    const target = Math.max(0, Math.min(duration.value, seconds))

    elapsed.value = target
    if (realAudio.value) {
      seekAudio(target)
    }
  }

  async function next() {
    if (advancing) {
      return
    }
    advancing = true
    try {
      if (playlist.value.length === 0) {
        stopPlayback()
        elapsed.value = duration.value
        return
      }
      const base = queueIndex >= 0 && queueIndex < playlist.value.length ? queueIndex : -1
      const nextIndex = (base + 1) % playlist.value.length

      queueIndex = nextIndex
      await play(playlist.value[nextIndex].id, true)
    } finally {
      advancing = false
    }
  }

  async function prev() {
    if (playlist.value.length === 0) {
      if (current.value) {
        elapsed.value = 0
        if (realAudio.value) {
          seekAudio(0)
        }
      }
      return
    }
    const base = queueIndex >= 0 ? queueIndex : 0
    const prevIndex = (base - 1 + playlist.value.length) % playlist.value.length

    queueIndex = prevIndex
    await play(playlist.value[prevIndex].id, true)
  }

  async function back() {
    busy.value = true
    try {
      const result = await api.historyBack()

      current.value = result.current
      elapsed.value = 0
      syncQueueIndex()
      if (!result.current) {
        stopPlayback()
      } else {
        await startPlayback(result.current)
      }
      await refreshHistory()
      ui.push(
        result.current ? `回到《${result.current.title}》` : `已离开《${result.popped.title}》`
      )
    } catch (err) {
      fail(err, '回退失败')
    } finally {
      busy.value = false
    }
  }

  async function backAll() {
    const total = history.value.length

    if (total === 0) {
      return
    }
    busy.value = true
    try {
      for (let i = 0; i < total; i += 1) {
        await api.historyBack()
      }
      stopPlayback()
      current.value = null
      elapsed.value = 0
      queueIndex = -1
      await refreshHistory()
      ui.push(`已回退 ${total} 首，播放历史清空`)
    } catch (err) {
      fail(err, '批量回退失败')
    } finally {
      busy.value = false
    }
  }

  function reset() {
    stopPlayback()
    current.value = null
    elapsed.value = 0
    queueIndex = -1
  }

  return {
    playlist,
    history,
    current,
    playing,
    elapsed,
    duration,
    progress,
    busy,
    realAudio,
    refreshPlaylist,
    refreshHistory,
    refreshAll,
    addToPlaylist,
    addManyToPlaylist,
    removeFromPlaylist,
    clearPlaylist,
    play,
    playAll,
    toggle,
    seek,
    next,
    prev,
    back,
    backAll,
    reset
  }
})
