<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api } from '@/api/client'
import type { TopNResult } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import TimingBars from '@/components/TimingBars.vue'
import CoverArt from '@/components/ui/CoverArt.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import TrackRow from '@/components/ui/TrackRow.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useLibraryStore } from '@/stores/library'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatNumber } from '@/utils/format'

const library = useLibraryStore()
const ui = useUiStore()
const { play, add } = useSongActions()
const { loading, run } = useAsyncTask('生成失败')

const key = ref<'duration' | 'release_date'>('duration')
const n = ref(10)
const algo = ref<'heap' | 'sort'>('heap')
const result = ref<TopNResult | null>(null)

const top3 = computed(() => (result.value?.items ?? []).slice(0, 3))
const rest = computed(() => (result.value?.items ?? []).slice(3))

const bars = computed(() => {
  if (!result.value) {
    return []
  }
  const heap = result.value.algo === 'heap' ? result.value.tookMs : result.value.baselineMs ?? 0
  const sort = result.value.algo === 'heap' ? result.value.baselineMs ?? 0 : result.value.tookMs

  return [
    { label: '小顶堆', ms: heap, tone: 'primary' as const },
    { label: '全排序', ms: sort, tone: 'gray' as const }
  ]
})

const medal = (index: number): string => ['gold', 'silver', 'bronze'][index] ?? ''

function metricText(song: { durationSec: number; releaseDate: number }): string {
  return key.value === 'duration' ? formatDuration(song.durationSec) : formatDate(song.releaseDate)
}

async function generate() {
  if (n.value <= 0) {
    ui.push('N 必须是正整数', 'error')
    return
  }
  const data = await run(() =>
    api.topn({ key: key.value, n: n.value, algo: algo.value, compare: true })
  )

  result.value = data ?? null
}

function setN(value: number) {
  n.value = value
  void generate()
}

onMounted(() => {
  void generate()
})
</script>

<template>
  <div class="page">
    <PanelBox title="榜单参数" hint="小顶堆 O(n log K) vs 全排序 O(n log n)">
      <div class="toolbar">
        <div class="field">
          <label>字段</label>
          <select v-model="key" class="select" @change="generate">
            <option value="duration">时长</option>
            <option value="release_date">发行日期</option>
          </select>
        </div>
        <div class="field">
          <label>N</label>
          <input v-model.number="n" class="input mono" type="number" min="1" />
        </div>
        <div class="field">
          <label>算法</label>
          <select v-model="algo" class="select" @change="generate">
            <option value="heap">小顶堆</option>
            <option value="sort">全排序</option>
          </select>
        </div>
        <button class="btn primary" :disabled="loading" @click="generate">
          <AppIcon name="trophy" :size="13" />
          生成
        </button>
        <button class="btn small ghost" @click="setN(10)">10</button>
        <button class="btn small ghost" @click="setN(50)">50</button>
        <button class="btn small ghost" @click="setN(100)">100</button>
        <button class="btn small ghost" @click="setN(Math.max(1, library.songCount))">全部</button>
      </div>

      <TimingBars v-if="result" :items="bars" note="同一份数据、同一台机器上的实测耗时" style="margin-top: 16px" />
    </PanelBox>

    <template v-if="result && result.items.length > 0">
      <div class="rank-grid">
        <article
          v-for="(song, index) in top3"
          :key="song.id"
          class="rank-card"
          @click="play(song)"
        >
          <span class="rank-badge" :class="medal(index)">{{ index + 1 }}</span>
          <CoverArt :title="song.title" :artist="song.artist" :size="48" />
          <div class="rank-main">
            <span class="track-title">{{ song.title }}</span>
            <span class="track-artist">{{ song.artist }} · {{ metricText(song) }}</span>
          </div>
          <button class="btn icon small" title="播放" @click.stop="play(song)">
            <AppIcon name="play" :size="13" />
          </button>
        </article>
      </div>

      <PanelBox :title="`Top-${result.n}`" :hint="`共 ${formatNumber(result.total)} 首参与，耗时 ${result.tookMs.toFixed(2)} ms`">
        <div class="track-list">
          <TrackRow
            v-for="(song, index) in rest"
            :key="song.id"
            :song="song"
            :index="index + 3"
            show-index
            @play="play"
            @add="add"
          />
        </div>
      </PanelBox>
    </template>

    <EmptyState
      v-else-if="!loading"
      title="还没有榜单数据"
      hint="设置 N 后点生成，堆结构会在 O(n log K) 内选出前 N 首"
      icon="trophy"
    />
  </div>
</template>
