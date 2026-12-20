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
import { formatDate, formatDuration, formatNumber } from '@/utils/format'

const library = useLibraryStore()
const player = usePlayerStore()
const ui = useUiStore()

const key = ref<'duration' | 'release_date'>('duration')
const n = ref(10)
const algo = ref<'heap' | 'sort'>('heap')
const loading = ref(false)
const result = ref<TopNResult | null>(null)

const metricLabel = computed(() => (key.value === 'duration' ? '时长' : '发行日期'))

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

function metricText(song: { durationSec: number; releaseDate: number }): string {
  return key.value === 'duration' ? formatDuration(song.durationSec) : formatDate(song.releaseDate)
}

async function run() {
  if (n.value <= 0) {
    ui.push('N 必须是正整数', 'error')
    return
  }
  loading.value = true
  try {
    result.value = await api.topn({ key: key.value, n: n.value, algo: algo.value, compare: true })
  } catch (err) {
    result.value = null
    ui.push(err instanceof ApiError ? err.message : '生成失败', 'error')
  } finally {
    loading.value = false
  }
}

function setN(value: number) {
  n.value = value
  void run()
}

onMounted(run)
</script>

<template>
  <div class="page">
    <PanelBox title="参数">
      <div class="toolbar">
        <div class="field">
          <label>字段</label>
          <select
            class="select"
            :value="key"
            @change="key = ($event.target as HTMLSelectElement).value as 'duration' | 'release_date'; run()"
          >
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
          <select
            class="select"
            :value="algo"
            @change="algo = ($event.target as HTMLSelectElement).value as 'heap' | 'sort'; run()"
          >
            <option value="heap">小顶堆</option>
            <option value="sort">全排序</option>
          </select>
        </div>
        <button class="btn primary" :disabled="loading" @click="run">生成</button>
        <button class="btn small ghost" @click="setN(10)">10</button>
        <button class="btn small ghost" @click="setN(50)">50</button>
        <button class="btn small ghost" @click="setN(100)">100</button>
        <button class="btn small ghost" @click="setN(Math.max(1, library.songCount))">全部</button>
      </div>
    </PanelBox>

    <PanelBox
      :title="`${metricLabel} Top-${result?.total ?? n}`"
      :hint="`共 ${formatNumber(library.songCount)} 首候选`"
    >
      <TimingBars v-if="bars.length" :items="bars" />

      <div class="table-shell">
        <div class="table-wrap">
          <table class="table">
            <thead>
              <tr>
                <th class="col-rank">#</th>
                <th>歌曲</th>
                <th>歌手</th>
                <th class="right">{{ metricLabel }}</th>
                <th class="col-actions"></th>
              </tr>
            </thead>
            <tbody>
              <tr v-for="(song, index) in result?.items ?? []" :key="song.id">
                <td class="col-rank mono">{{ index + 1 }}</td>
                <td class="cell-title">{{ song.title }}</td>
                <td class="dim">{{ song.artist }}</td>
                <td class="right mono">{{ metricText(song) }}</td>
                <td class="col-actions">
                  <div class="row-actions">
                    <button class="btn icon small" title="加入播放列表" @click="player.addToPlaylist(song.id)">
                      <AppIcon name="plus" :size="13" />
                    </button>
                    <button class="btn icon small" title="播放" @click="player.play(song.id)">
                      <AppIcon name="play" :size="13" />
                    </button>
                  </div>
                </td>
              </tr>
              <tr v-if="!result || result.items.length === 0">
                <td colspan="5"><div class="empty">暂无榜单</div></td>
              </tr>
            </tbody>
          </table>
        </div>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.table-shell {
  margin-top: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  overflow: hidden;
}

.table-wrap {
  max-height: 560px;
}

.col-rank {
  width: 56px;
  color: var(--muted);
}

.col-actions {
  width: 84px;
}

@media (max-width: 860px) {
  .table th:nth-child(3),
  .table td:nth-child(3) {
    display: none;
  }

  .cell-title {
    max-width: 130px;
  }

  .col-rank {
    width: 40px;
  }

  .col-actions {
    width: 70px;
  }

  .table td.col-actions {
    padding: 8px 6px;
  }
}
</style>
