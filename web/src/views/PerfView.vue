<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { PerfLive, PerfResult, PerfRow } from '@/api/types'
import EChart from '@/components/EChart.vue'
import PanelBox from '@/components/PanelBox.vue'
import StatCard from '@/components/StatCard.vue'
import { useUiStore } from '@/stores/ui'
import { formatMs, formatNumber, speedupText } from '@/utils/format'

const ui = useUiStore()

const live = ref<PerfLive | null>(null)
const loading = ref(false)
const history = ref<Record<string, PerfResult>>({})

const AXIS = '#8d94a0'
const SPLIT = '#f1f3f6'
const PRIMARY = '#2f6bff'
const GRAY = '#c3cbd6'
const TEXT = '#12151a'
const LINE = '#e8eaee'

function avgOf(rows: PerfRow[], operation: string): number {
  return rows.find((row) => row.operation === operation)?.avgMs ?? 0
}

const rows = computed(() => live.value?.items ?? [])

const cards = computed(() => {
  const data = rows.value
  const pairs = [
    ['哈希 vs 线性', 'hash_find', 'linear_search'],
    ['Trie vs 线性', 'trie_prefix_search', 'linear_prefix_match'],
    ['AVL vs 线性', 'avl_range_query', 'linear_filter'],
    ['堆 vs 全排序', 'heap_top_n_n10', 'full_sort_top_n_n10']
  ]
  return pairs.map(([label, fast, slow]) => ({
    label,
    value: speedupText(avgOf(data, fast), avgOf(data, slow)),
    hint: `${formatMs(avgOf(data, fast))} / ${formatMs(avgOf(data, slow))}`
  }))
})

const liveOption = computed(() => {
  const data = rows.value
  const pairs = [
    ['哈希', 'hash_find', 'linear_search'],
    ['Trie', 'trie_prefix_search', 'linear_prefix_match'],
    ['AVL', 'avl_range_query', 'linear_filter'],
    ['Top-10', 'heap_top_n_n10', 'full_sort_top_n_n10']
  ]
  return {
    backgroundColor: 'transparent',
    grid: { left: 52, right: 16, top: 40, bottom: 28 },
    tooltip: {
      trigger: 'axis',
      backgroundColor: '#ffffff',
      borderColor: LINE,
      textStyle: { color: TEXT, fontSize: 12 },
      valueFormatter: (value: number) => formatMs(value)
    },
    legend: {
      top: 4,
      right: 8,
      itemWidth: 10,
      itemHeight: 10,
      textStyle: { color: AXIS, fontSize: 11 }
    },
    xAxis: {
      type: 'category',
      data: pairs.map((pair) => pair[0]),
      axisLine: { lineStyle: { color: SPLIT } },
      axisTick: { show: false },
      axisLabel: { color: AXIS, fontSize: 11 }
    },
    yAxis: {
      type: 'log',
      min: 0.0001,
      name: 'ms',
      nameTextStyle: { color: AXIS, fontSize: 10 },
      axisLine: { show: false },
      axisLabel: { color: AXIS, fontSize: 10 },
      splitLine: { lineStyle: { color: SPLIT } }
    },
    series: [
      {
        name: '索引',
        type: 'bar',
        barWidth: 16,
        data: pairs.map((pair) => avgOf(data, pair[1])),
        itemStyle: { color: PRIMARY, borderRadius: [3, 3, 0, 0] }
      },
      {
        name: '线性',
        type: 'bar',
        barWidth: 16,
        data: pairs.map((pair) => avgOf(data, pair[2])),
        itemStyle: { color: GRAY, borderRadius: [3, 3, 0, 0] }
      }
    ]
  }
})

const historyOption = computed(() => {
  const scales = ['1k', '10k', '100k']
  const labels: Record<string, string> = { '1k': '1 千', '10k': '1 万', '100k': '10 万' }
  const load = scales.map((scale) => {
    const items = history.value[scale]?.items ?? []
    return items.find((row) => row.operation === 'song_store_load_csv')?.avgMs ?? 0
  })
  const memory = scales.map((scale) => {
    const items = history.value[scale]?.items ?? []
    const row = items.find((item) => item.operation === 'song_store_load_csv')
    return row ? row.memoryKb / 1024 : 0
  })
  return {
    backgroundColor: 'transparent',
    grid: { left: 52, right: 52, top: 40, bottom: 28 },
    tooltip: {
      trigger: 'axis',
      backgroundColor: '#ffffff',
      borderColor: LINE,
      textStyle: { color: '#15181d', fontSize: 12 }
    },
    legend: {
      top: 4,
      right: 8,
      itemWidth: 10,
      itemHeight: 10,
      textStyle: { color: AXIS, fontSize: 11 }
    },
    xAxis: {
      type: 'category',
      data: scales.map((scale) => labels[scale]),
      axisLine: { lineStyle: { color: SPLIT } },
      axisTick: { show: false },
      axisLabel: { color: AXIS, fontSize: 11 }
    },
    yAxis: [
      {
        type: 'log',
        min: 0.1,
        name: '加载 ms',
        nameTextStyle: { color: AXIS, fontSize: 10 },
        axisLine: { show: false },
        axisLabel: { color: AXIS, fontSize: 10 },
        splitLine: { lineStyle: { color: SPLIT } }
      },
      {
        type: 'log',
        min: 0.01,
        name: '内存 MB',
        nameTextStyle: { color: AXIS, fontSize: 10 },
        axisLine: { show: false },
        axisLabel: { color: AXIS, fontSize: 10 },
        splitLine: { show: false }
      }
    ],
    series: [
      {
        name: '加载耗时',
        type: 'line',
        smooth: true,
        symbolSize: 6,
        data: load,
        lineStyle: { color: PRIMARY },
        itemStyle: { color: PRIMARY }
      },
      {
        name: '内存',
        type: 'line',
        yAxisIndex: 1,
        smooth: true,
        symbolSize: 6,
        data: memory,
        lineStyle: { color: '#0f7a55' },
        itemStyle: { color: '#0f7a55' }
      }
    ]
  }
})

async function loadLive() {
  loading.value = true
  try {
    live.value = await api.perfLive()
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '采集失败', 'error')
  } finally {
    loading.value = false
  }
}

async function loadHistory() {
  try {
    const scales = ['1k', '10k', '100k'] as const
    const results = await Promise.all(scales.map((scale) => api.perf(scale)))
    const next: Record<string, PerfResult> = {}
    scales.forEach((scale, index) => {
      next[scale] = results[index]
    })
    history.value = next
  } catch {
    history.value = {}
  }
}

onMounted(async () => {
  await Promise.all([loadLive(), loadHistory()])
})
</script>

<template>
  <div class="page">
    <div class="row">
      <span class="meta-text">
        <template v-if="live">
          当前数据集 <strong>{{ live.dataset }}</strong> · {{ formatNumber(live.count) }} 首 ·
          采集于 {{ live.at }}
        </template>
        <template v-else>尚未采集</template>
      </span>
      <button class="btn small" :disabled="loading" @click="loadLive">
        {{ loading ? '采集中…' : '重新采集' }}
      </button>
    </div>

    <div class="stat-grid">
      <StatCard
        v-for="card in cards"
        :key="card.label"
        :label="card.label"
        :value="card.value"
        :hint="card.hint"
      />
    </div>

    <PanelBox title="当前数据集：索引与线性基线" hint="每次点击重新采集，数值随机器负载波动">
      <EChart :option="liveOption" :height="280" />
    </PanelBox>

    <PanelBox title="实测明细" hint="现场采集，单位为毫秒">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th>用例</th>
              <th>操作</th>
              <th class="right">平均耗时</th>
              <th class="right">重复</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="row in rows" :key="`${row.case}-${row.operation}`">
              <td class="mono dim">{{ row.case }}</td>
              <td class="mono">{{ row.operation }}</td>
              <td class="right mono">{{ formatMs(row.avgMs) }}</td>
              <td class="right mono dim">{{ row.repeat }}</td>
            </tr>
            <tr v-if="rows.length === 0">
              <td colspan="4"><div class="empty">点击「重新采集」获取数据</div></td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>

    <PanelBox title="历史三档实测" hint="results/perf_*.csv，2026-12-15 采集">
      <EChart :option="historyOption" :height="260" />
    </PanelBox>
  </div>
</template>

<style scoped>
.row {
  display: flex;
  align-items: center;
  gap: 12px;
  flex-wrap: wrap;
}

.meta-text {
  font-size: 12.5px;
  color: var(--text-2);
}

.meta-text strong {
  font-weight: 600;
  color: var(--text);
}
</style>
