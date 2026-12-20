<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { TopNResult } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import TimingBars from '@/components/TimingBars.vue'
import { useLibraryStore } from '@/stores/library'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import {
  formatDate,
  formatDuration,
  formatMs,
  formatNumber,
  sortKeyLabel,
  speedupText
} from '@/utils/format'

const library = useLibraryStore()
const player = usePlayerStore()
const ui = useUiStore()

const key = ref<'duration' | 'release_date'>('duration')
const n = ref(10)
const algo = ref<'heap' | 'sort'>('heap')
const loading = ref(false)
const result = ref<TopNResult | null>(null)
const elapsed = ref(0)

const metricLabel = computed(() => sortKeyLabel(key.value))

const bars = computed(() => {
  if (!result.value) {
    return []
  }
  const heapMs = result.value.algo === 'heap' ? result.value.tookMs : result.value.baselineMs ?? 0
  const sortMs = result.value.algo === 'heap' ? result.value.baselineMs ?? 0 : result.value.tookMs
  return [
    { label: '小顶堆 Top-N', ms: heapMs, tone: 'gold' as const },
    { label: '全排序 Top-N', ms: sortMs, tone: 'violet' as const }
  ]
})

const speedup = computed(() => {
  if (bars.value.length < 2) {
    return ''
  }
  return speedupText(bars.value[0].ms, bars.value[1].ms)
})

const maxMetric = computed(() => {
  if (!result.value) {
    return 1
  }
  return Math.max(...result.value.items.map(metricOf), 1)
})

function metricOf(song: { durationSec: number; releaseDate: number }): number {
  return key.value === 'duration' ? song.durationSec : song.releaseDate
}

function metricText(song: { durationSec: number; releaseDate: number }): string {
  return key.value === 'duration'
    ? formatDuration(song.durationSec)
    : formatDate(song.releaseDate)
}

async function run() {
  if (n.value <= 0) {
    ui.push('N 必须是正整数', 'error')
    return
  }
  loading.value = true
  try {
    result.value = await api.topn({ key: key.value, n: n.value, algo: algo.value, compare: true })
    elapsed.value = Date.now()
  } catch (err) {
    result.value = null
    ui.push(err instanceof ApiError ? err.message : '排行失败', 'error')
  } finally {
    loading.value = false
  }
}

function setN(value: number) {
  n.value = value
  void run()
}

function setKey(value: 'duration' | 'release_date') {
  key.value = value
  void run()
}

function setAlgo(value: 'heap' | 'sort') {
  algo.value = value
  void run()
}

onMounted(run)
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>Top-N 榜单</h1>
        <p>
          小顶堆只维护 N 个候选：新元素只有比堆顶更大才替换，复杂度 O(n log N)；全排序则先排完再截断。
          N 远小于总数时堆占优，N 接近总数时反而会被 log 因子拖慢。
        </p>
      </div>
      <div class="head-actions">
        <span class="tag mono">曲库 {{ formatNumber(library.songCount) }} 首</span>
      </div>
    </div>

    <PanelBox title="榜单参数" :hint="`按${metricLabel}降序，同值按编号升序`">
      <div class="form-row">
        <div class="field">
          <label>排序字段</label>
          <select
            class="select"
            :value="key"
            @change="setKey(($event.target as HTMLSelectElement).value as 'duration' | 'release_date')"
          >
            <option value="duration">时长</option>
            <option value="release_date">发行日期</option>
          </select>
        </div>
        <div class="field">
          <label>取前 N 名</label>
          <input v-model.number="n" class="input mono" type="number" min="1" />
        </div>
        <div class="field">
          <label>算法</label>
          <select
            class="select"
            :value="algo"
            @change="setAlgo(($event.target as HTMLSelectElement).value as 'heap' | 'sort')"
          >
            <option value="heap">小顶堆</option>
            <option value="sort">全排序</option>
          </select>
        </div>
        <button class="btn primary" :disabled="loading" @click="run">
          <AppIcon name="trophy" :size="14" />
          生成榜单
        </button>
      </div>

      <div class="chips">
        <button class="chip" @click="setN(10)">前 10</button>
        <button class="chip" @click="setN(50)">前 50</button>
        <button class="chip" @click="setN(100)">前 100</button>
        <button class="chip" @click="setN(Math.max(1, library.songCount))">
          取全部（{{ formatNumber(Math.max(1, library.songCount)) }}）
        </button>
      </div>

      <div class="summary">
        <div class="summary-item">
          <span class="muted">返回条数</span>
          <strong class="num">{{ formatNumber(result?.total ?? 0) }}</strong>
        </div>
        <div class="summary-item">
          <span class="muted">本次算法</span>
          <strong>{{ algo === 'heap' ? '小顶堆' : '全排序' }}</strong>
        </div>
        <div class="summary-item">
          <span class="muted">堆 vs 全排序</span>
          <strong class="gold">{{ speedup || '—' }}</strong>
        </div>
      </div>

      <div v-if="bars.length" class="compare">
        <TimingBars
          :items="bars"
          note="对比同时执行两种算法，取各自一次完整调用的耗时；N ≈ 全库时堆不再占优。"
        />
      </div>
    </PanelBox>

    <PanelBox :title="`${metricLabel} Top-${result?.total ?? n}`" hint="点击播放或加入列表">
      <div v-if="result && result.items.length" class="rank-list">
        <div
          v-for="(song, index) in result.items"
          :key="song.id"
          class="rank-item"
          :class="{ top: index < 3 }"
        >
          <span class="rank-no" :class="`rank-${index + 1}`">
            {{ index + 1 }}
          </span>
          <div class="rank-main">
            <div class="rank-head">
              <span class="rank-title">{{ song.title }}</span>
              <span class="rank-artist">{{ song.artist }}</span>
              <span class="rank-metric mono">{{ metricText(song) }}</span>
            </div>
            <div class="rank-track">
              <div
                class="rank-fill"
                :class="{ gold: index === 0 }"
                :style="{ width: `${Math.max(3, (metricOf(song) / maxMetric) * 100)}%` }"
              />
            </div>
          </div>
          <div class="rank-actions">
            <button class="btn icon small" title="加入播放列表" @click="player.addToPlaylist(song.id)">
              <AppIcon name="plus" :size="13" />
            </button>
            <button class="btn icon small" title="播放" @click="player.play(song.id)">
              <AppIcon name="play" :size="13" />
            </button>
          </div>
        </div>
      </div>
      <div v-else class="empty">
        <strong>还没有榜单</strong>
        <span>点「生成榜单」按当前参数取前 N 名</span>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.chips {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  margin: 12px 0 4px;
}

.chip {
  padding: 4px 11px;
  border-radius: 999px;
  border: 1px solid var(--line);
  background: transparent;
  color: var(--text-dim);
  font-size: 12px;
  cursor: pointer;
  transition: border-color 0.16s ease, color 0.16s ease, background 0.16s ease;
}

.chip:hover {
  color: var(--gold);
  border-color: rgba(233, 180, 76, 0.4);
  background: var(--gold-soft);
}

.summary {
  display: flex;
  gap: 28px;
  flex-wrap: wrap;
  margin: 16px 0 14px;
  padding: 14px 16px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: rgba(255, 255, 255, 0.02);
}

.summary-item {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.summary-item span {
  font-size: 11px;
  letter-spacing: 0.6px;
  text-transform: uppercase;
}

.summary-item strong {
  font-size: 17px;
  font-weight: 600;
}

.summary-item strong.gold {
  color: var(--gold);
}

.compare {
  padding: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  background: rgba(255, 255, 255, 0.02);
}

.rank-list {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.rank-item {
  display: flex;
  align-items: center;
  gap: 14px;
  padding: 10px 8px;
  border-radius: 10px;
  transition: background 0.16s ease;
}

.rank-item:hover {
  background: rgba(255, 255, 255, 0.035);
}

.rank-no {
  width: 30px;
  height: 30px;
  flex: none;
  display: grid;
  place-items: center;
  border-radius: 9px;
  border: 1px solid var(--line);
  font-family: var(--font-mono);
  font-size: 12px;
  color: var(--text-dim);
}

.rank-item.top .rank-no {
  border-color: rgba(233, 180, 76, 0.35);
  color: var(--gold);
  background: var(--gold-soft);
}

.rank-1 {
  color: #1c1405 !important;
  background: linear-gradient(145deg, #f3c669, #d9a23a);
  border-color: transparent !important;
  font-weight: 700;
}

.rank-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
  gap: 6px;
}

.rank-head {
  display: flex;
  align-items: baseline;
  gap: 12px;
  min-width: 0;
}

.rank-title {
  font-size: 13.5px;
  font-weight: 550;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
  max-width: 46%;
}

.rank-artist {
  font-size: 11.5px;
  color: var(--muted);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.rank-metric {
  margin-left: auto;
  font-size: 12.5px;
  color: var(--text-dim);
  white-space: nowrap;
}

.rank-track {
  height: 4px;
  border-radius: 999px;
  background: rgba(255, 255, 255, 0.05);
  overflow: hidden;
}

.rank-fill {
  height: 100%;
  border-radius: 999px;
  background: linear-gradient(90deg, var(--violet), rgba(146, 150, 255, 0.35));
  transition: width 0.5s cubic-bezier(0.22, 1, 0.36, 1);
}

.rank-fill.gold {
  background: linear-gradient(90deg, var(--gold), rgba(233, 180, 76, 0.35));
}

.rank-actions {
  display: flex;
  gap: 6px;
  opacity: 0;
  transition: opacity 0.16s ease;
}

.rank-item:hover .rank-actions {
  opacity: 1;
}

@media (max-width: 760px) {
  .rank-title {
    max-width: 60%;
  }

  .rank-actions {
    opacity: 1;
  }
}
</style>
