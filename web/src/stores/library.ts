import { defineStore } from 'pinia'
import { computed, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { DatasetInfo, Meta } from '@/api/types'
import { useUiStore } from './ui'

export const useLibraryStore = defineStore('library', () => {
  const ui = useUiStore()

  const meta = ref<Meta | null>(null)
  const datasets = ref<DatasetInfo[]>([])
  const dataDir = ref('')
  const loading = ref(false)
  const switching = ref(false)
  const error = ref('')
  const lastSync = ref('')

  const songCount = computed(() => meta.value?.count ?? 0)
  const playlistCount = computed(() => meta.value?.indexes.playlist ?? 0)
  const historyCount = computed(() => meta.value?.indexes.history ?? 0)

  const datasetsBySize = computed(() =>
    [...datasets.value]
      .filter((item) => item.name.startsWith('songs_') || item.name === 'sample_songs.csv')
      .sort((a, b) => a.rows - b.rows)
  )

  async function refresh(silent = false) {
    if (!silent) {
      loading.value = true
    }
    error.value = ''
    try {
      const [metaResult, datasetResult] = await Promise.all([api.meta(), api.datasets()])
      meta.value = metaResult
      datasets.value = datasetResult.items
      dataDir.value = datasetResult.dataDir
      lastSync.value = new Date().toLocaleTimeString('zh-CN', { hour12: false })
    } catch (err) {
      error.value = err instanceof ApiError ? err.message : '加载失败'
      if (!silent) {
        ui.push(error.value, 'error')
      }
    } finally {
      loading.value = false
    }
  }

  async function activate(name: string) {
    if (!name || switching.value) {
      return
    }
    switching.value = true
    try {
      const result = await api.activateDataset(name)
      meta.value = result
      await refresh(true)
      ui.push(`已切换数据集 ${name}，重建索引完成`)
      return true
    } catch (err) {
      const message = err instanceof ApiError ? err.message : '切换失败'
      ui.push(message, 'error')
      return false
    } finally {
      switching.value = false
    }
  }

  function syncCounters(playlist: number, history: number) {
    if (!meta.value) {
      return
    }
    meta.value.indexes.playlist = playlist
    meta.value.indexes.history = history
  }

  return {
    meta,
    datasets,
    datasetsBySize,
    dataDir,
    loading,
    switching,
    error,
    lastSync,
    songCount,
    playlistCount,
    historyCount,
    refresh,
    activate,
    syncCounters
  }
})
