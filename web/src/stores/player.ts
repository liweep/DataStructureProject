import { defineStore } from 'pinia'
import { computed, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { Song } from '@/api/types'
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
  /* 是否拿到了在线音频：拿不到就退回按时长模拟 */
  const realAudio = ref(false)

  let timer = 0
  let queueIndex = -1
  let advancing = false
  let audio: HTMLAudioElement | null = null
  let pendingStart = false
  let playToken = 0

  const audioDuration = ref(0)

  const duration = computed(() => {
    if (realAudio.value && audioDuration.value > 0) {
      return audioDuration.value
    }
    return current.value?.durationSec ?? 0
  })
  const progress = computed(() =>
    duration.value > 0 ? Math.min(100, (elapsed.value / duration.value) * 100) : 0
  )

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

  function tick() {
    if (!playing.value || !current.value) {
      return
    }
    elapsed.value = Math.min(duration.value, elapsed.value + 0.25)
    if (elapsed.value >= duration.value) {
      void next()
    }
  }

  /* ---------- 在线音频 ---------- */

  function ensureAudio(): HTMLAudioElement {
    if (audio) {
      return audio
    }

    const element = new Audio()

    element.preload = 'auto'
    element.style.display = 'none'
    if (typeof document !== 'undefined' && document.body) {
      document.body.appendChild(element)
    }
    element.addEventListener('timeupdate', () => {
      if (realAudio.value) {
        elapsed.value = Math.min(element.currentTime, duration.value)
      }
    })
    element.addEventListener('loadedmetadata', () => {
      if (Number.isFinite(element.duration)) {
        audioDuration.value = element.duration
      }
    })
    element.addEventListener('ended', () => {
      void next()
    })
    element.addEventListener('play', () => {
      if (realAudio.value) {
        playing.value = true
      }
    })
    element.addEventListener('pause', () => {
      /* 切歌时的 load() 也会触发 pause，起始阶段不跟着改状态 */
      if (!realAudio.value || pendingStart) {
        return
      }
      playing.value = false
      clearTimer()
    })

    audio = element
    return element
  }

  function releaseAudio() {
    if (audio) {
      audio.pause()
      audio.removeAttribute('src')
      audio.load()
    }
    audioDuration.value = 0
    realAudio.value = false
  }

  function stopPlayback() {
    playToken += 1
    pendingStart = false
    playing.value = false
    clearTimer()
    releaseAudio()
  }

  /* 播放一首歌：优先用在线音频，接口不可用或没有版权时退回模拟计时 */
  async function startPlayback(song: Song) {
    playToken += 1
    const token = playToken

    pendingStart = true
    releaseAudio()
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

    if (url) {
      const element = ensureAudio()

      element.src = url
      realAudio.value = true
      try {
        await element.play()
        pendingStart = false
        return
      } catch {
        /* 播放被拦截或地址失效，继续走模拟计时 */
      }
      if (token !== playToken) {
        return
      }
      releaseAudio()
    }

    pendingStart = false
    playing.value = true
    startTimer()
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

  async function removeFromPlaylist(id: number) {
    busy.value = true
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
      if (audio) {
        audio.pause()
      }
      return
    }
    if (realAudio.value && audio) {
      if (elapsed.value >= duration.value) {
        audio.currentTime = 0
      }
      playing.value = true
      void audio.play().catch(() => {
        playing.value = false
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
    if (realAudio.value && audio) {
      audio.currentTime = target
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
        if (realAudio.value && audio) {
          audio.currentTime = 0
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
