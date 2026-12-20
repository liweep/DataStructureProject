import { defineStore } from 'pinia'
import { ref } from 'vue'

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
  const busy = ref(false)

  function fail(err: unknown, fallback = '操作失败') {
    ui.push(err instanceof ApiError ? err.message : fallback, 'error')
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
      current.value = result.current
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
      library.syncCounters(0, history.value.length)
      ui.push(result.message)
    } catch (err) {
      fail(err)
    } finally {
      busy.value = false
    }
  }

  async function play(id: number, silent = false) {
    busy.value = true
    try {
      const result = await api.historyPlay(id)
      current.value = result.current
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
    for (const song of songs) {
      await play(song.id, true)
    }
    if (songs.length > 0) {
      ui.push(`已把 ${songs.length} 首加入播放历史`)
    }
  }

  async function back() {
    busy.value = true
    try {
      const result = await api.historyBack()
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
      await refreshHistory()
      ui.push(`已回退 ${total} 首，播放历史清空`)
    } catch (err) {
      fail(err, '批量回退失败')
    } finally {
      busy.value = false
    }
  }

  return {
    playlist,
    history,
    current,
    busy,
    refreshPlaylist,
    refreshHistory,
    refreshAll,
    addToPlaylist,
    removeFromPlaylist,
    clearPlaylist,
    play,
    playAll,
    back,
    backAll
  }
})
