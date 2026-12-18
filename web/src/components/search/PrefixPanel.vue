<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api } from '@/api/client'
import type { PrefixResult } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import TrackRow from '@/components/ui/TrackRow.vue'
import TimingBars from '@/components/TimingBars.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useUiStore } from '@/stores/ui'
import { formatNumber } from '@/utils/format'

const ui = useUiStore()
const { play, add } = useSongActions()
const { loading, run } = useAsyncTask('检索失败')

const text = ref('再见')
const result = ref<PrefixResult | null>(null)

const bars = computed(() =>
  result.value
    ? [
        { label: 'Trie', ms: result.value.tookMs, tone: 'primary' as const },
        { label: '线性', ms: result.value.baselineMs ?? 0, tone: 'gray' as const }
      ]
    : []
)

async function search() {
  const q = text.value.trim()

  if (!q) {
    ui.push('请输入前缀', 'error')
    return
  }
  const data = await run(() => api.prefix({ q, algo: 'trie', compare: true, limit: 100 }))

  result.value = data ?? null
}

onMounted(() => {
  void search()
})
</script>

<template>
  <div class="search-panel">
    <div class="toolbar">
      <div class="field grow">
        <label>前缀</label>
        <input
          v-model="text"
          class="input"
          placeholder="歌名或歌手前缀"
          @keyup.enter="search"
        />
      </div>
      <button class="btn primary" :disabled="loading" @click="search">
        <AppIcon name="search" :size="14" />
        检索
      </button>
    </div>

    <template v-if="result">
      <div class="result-row">
        <span class="tag blue">命中 {{ formatNumber(result.total) }} 首</span>
        <span v-if="result.truncated" class="tag">显示前 100 条</span>
      </div>
      <TimingBars v-if="result.total > 0" :items="bars" />
      <div class="track-list">
        <TrackRow
          v-for="song in result.items"
          :key="song.id"
          :song="song"
          @play="play"
          @add="add"
        />
        <EmptyState v-if="result.items.length === 0" title="没有匹配结果" hint="换个前缀再试试" icon="search" />
      </div>
    </template>
    <EmptyState v-else-if="!loading" title="输入前缀后检索" hint="Trie 会按字符逐层匹配，O(m + k)" icon="search" />
  </div>
</template>
