<script setup lang="ts">
import { computed, ref } from 'vue'

import { api } from '@/api/client'
import type { RangeResult } from '@/api/types'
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
const { loading, run } = useAsyncTask('筛选失败')

const key = ref<'release_date' | 'duration'>('release_date')
const low = ref('20250101')
const high = ref('20251231')
const result = ref<RangeResult | null>(null)

const unit = computed(() => (key.value === 'duration' ? '秒' : 'YYYYMMDD'))

const bars = computed(() =>
  result.value
    ? [
        { label: 'AVL', ms: result.value.tookMs, tone: 'primary' as const },
        { label: '线性', ms: result.value.baselineMs ?? 0, tone: 'gray' as const }
      ]
    : []
)

function onKeyChange() {
  if (key.value === 'duration') {
    low.value = '240'
    high.value = '300'
  } else {
    low.value = '20250101'
    high.value = '20251231'
  }
  result.value = null
}

async function search() {
  const min = Number(low.value)
  const max = Number(high.value)

  if (!Number.isFinite(min) || !Number.isFinite(max) || min <= 0 || max <= 0) {
    ui.push('上下界必须是正整数', 'error')
    return
  }
  if (min > max) {
    ui.push('下界不能大于上界', 'error')
    return
  }
  const data = await run(() =>
    api.range({ key: key.value, low: min, high: max, algo: 'avl', compare: true, limit: 100 })
  )

  result.value = data ?? null
}
</script>

<template>
  <div class="search-panel">
    <div class="toolbar">
      <div class="field">
        <label>字段</label>
        <select v-model="key" class="select" @change="onKeyChange">
          <option value="release_date">发行日期</option>
          <option value="duration">时长</option>
        </select>
      </div>
      <div class="field">
        <label>下界（{{ unit }}）</label>
        <input v-model="low" class="input mono" />
      </div>
      <div class="field">
        <label>上界（{{ unit }}）</label>
        <input v-model="high" class="input mono" />
      </div>
      <button class="btn primary" :disabled="loading" @click="search">
        <AppIcon name="search" :size="14" />
        筛选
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
        <EmptyState v-if="result.items.length === 0" title="区间内没有歌曲" hint="调整上下界再试" icon="search" />
      </div>
    </template>
    <EmptyState v-else-if="!loading" title="设置上下界后筛选" hint="AVL 区间查询 O(log n + k)" icon="search" />
  </div>
</template>
