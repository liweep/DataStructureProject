<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { BenchResult, PerfResult, PerfRow } from '@/api/types'
import EChart from '@/components/EChart.vue'
import PanelBox from '@/components/PanelBox.vue'
import StatCard from '@/components/StatCard.vue'
import TimingBars from '@/components/TimingBars.vue'
import { useUiStore } from '@/stores/ui'
import { formatMs, formatNumber, speedupText } from '@/utils/format'

const ui = useUiStore()

const scales = ['1k', '10k', '100k'] as const
type Scale = (typeof scales)[number]

const labels: Record<Scale, string> = { '1k': '1 千', '10k': '1 万', '100k': '10 万' }

const perf = ref<Record<string, PerfResult>>({})
const activeScale = ref<Scale>('10k')
const loading = ref(false)

const bench = ref<BenchResult | null>(null)
const benchType = ref<'lookup' | 'range' | 'prefix' | 'topn'>('lookup')
const benchLoading = ref(false)

const AXIS = '#8b929d'
const SPLIT = '#eef0f3'

function rowsOf(scale: Scale): PerfRow[] {
  return perf.value[scale]?.items ?? []
}

const activeRows = computed(() => rowsOf(activeScale.value))

function avg(scale: Scale, operation: string): number {
  return rowsOf(scale).find((row) => row.operation === operation)?.avgMs ?? 0
}

const cards = computed(() => {
  const scale = activeScale.value
  const pairs = [
    ['哈希 vs 线性', 'hash_find', 'linear_search'],
    ['Trie vs 线性', 'trie_prefix_search', 'linear_prefix_match'],
    ['AVL vs 线性', 'avl_range_query', 'linear_filter'],
    ['堆 vs 全排序', 'heap_top_n_n10', 'full_sort_top_n_n10']
  ]
  return pairs.map(([label, fast, slow]) => ({
    label,
    value: speedupText(avg(scale, fast), avg(scale, slow)),
    hint: `${formatMs(avg(scale, fast))} / ${formatMs(avg(scale, slow))}`
  }))
})

function barOption(scale: Scale) {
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
      borderColor: '#e6e8ec',
      textStyle: { color: '#15181d', fontSize: 12 },
      valueFormatter: (value: number) => formatMs(value)
    },
    legend: { top: 4, right: 8, itemWidth: 10, itemHeight: 10, textStyle: { color: '#495260', fontSize: 11 } },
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
        data: pairs.map((pair) => avg(scale, pair[1])),
        itemStyle: { color: '#2563eb', borderRadius: [3, 3, 0, 0] }
      },
      {
        name: '线性',
        type: 'bar',
        barWidth: 16,
        data: pairs.map((pair) => avg(scale, pair[2])),
        itemStyle: { color: '#c3cbd6', borderRadius: [3, 3, 0, 0] }
      }
    ]
  }
}

const loadOption = computed(() => {
  const load = scales.map((scale) => avg(scale, 'song_store_load_csv'))
  const memory = scales.map((scale) => {
    const row = rowsOf(scale).find((item) => item.operation === 'song_store_load_csv')
    return row ? row.memoryKb / 1024 : 0
  })
  return {
    backgroundColor: 'transparent',
    grid: { left: 52, right: 52, top: 40, bottom: 28 },
    tooltip: {
      trigger: 'axis',
      backgroundColor: '#ffffff',
      borderColor: '#e6e8ec',
      textStyle: { color: '#15181d', fontSize: 12 }
    },
    legend: { top: 4, right: 8, itemWidth: 10, itemHeight: 10, textStyle: { color: '#495260', fontSize: 11 } },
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
        lineStyle: { color: '#2563eb' },
        itemStyle: { color: '#2563eb' }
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

const benchBars = computed(() =>
  (bench.value?.results ?? []).map((item, index) => ({
    label: item.label,
    ms: item.avgMs,
    tone: index === 0 ? ('primary' as const) : ('gray' as const)
  }))
)

const benchNote = computed(() => {
  const list = bench.value?.results ?? []
  if (list.length < 2) {
    return ''
  }
  return `${speedupText(list[0].avgMs, list[1].avgMs)} · 命中 ${formatNumber(list[0].items)} 条`
})

async function loadPerf() {
  loading.value = true
  try {
    const results = await Promise.all(scales.map((scale) => api.perf(scale)))
    const next: Record<string, PerfResult> = {}
    scales.forEach((scale, index) => {
      next[scale] = results[index]
    })
    perf.value = next
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '加载失败', 'error')
  } finally {
    loading.value = false
  }
}

async function runBench(type: 'lookup' | 'range' | 'prefix' | 'topn') {
  benchType.value = type
  benchLoading.value = true
  try {
    bench.value = await api.bench(type)
  } catch (err) {
    bench.value = null
    ui.push(err instanceof ApiError ? err.message : '执行失败', 'error')
  } finally {
    benchLoading.value = false
  }
}

onMounted(async () => {
  await loadPerf()
  await runBench('lookup')
})
</script>

<template>
  <div class="page">
    <div class="row">
      <div class="segmented">
        <button
          v-for="scale in scales"
          :key="scale"
          class="seg"
          :class="{ active: activeScale === scale }"
          @click="activeScale = scale"
        >
          {{ labels[scale] }}
        </button>
      </div>
      <button class="btn small ghost" :disabled="loading" @click="loadPerf">重新读取</button>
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

    <div class="chart-grid">
      <PanelBox :title="`${labels[activeScale]}：索引与线性基线`" hint="对数纵轴">
        <EChart :option="barOption(activeScale)" :height="280" />
      </PanelBox>
      <PanelBox title="加载耗时与内存" hint="三档规模">
        <EChart :option="loadOption" :height="280" />
      </PanelBox>
    </div>

    <PanelBox title="实测记录" :hint="`results/perf_${activeScale}.csv`">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th>用例</th>
              <th>操作</th>
              <th class="right">平均耗时</th>
              <th class="right">内存</th>
              <th class="right">重复</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="row in activeRows" :key="`${row.case}-${row.operation}`">
              <td class="mono dim">{{ row.case }}</td>
              <td class="mono">{{ row.operation }}</td>
              <td class="right mono">{{ formatMs(row.avgMs) }}</td>
              <td class="right mono dim">
                {{ row.memoryKb >= 1024 ? `${(row.memoryKb / 1024).toFixed(1)} MB` : `${row.memoryKb.toFixed(1)} KB` }}
              </td>
              <td class="right mono dim">{{ row.repeat }}</td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>

    <PanelBox title="实时基准" hint="当前曲库现场执行">
      <div class="toolbar">
        <button
          v-for="item in [
            { type: 'lookup', label: '编号查找' },
            { type: 'range', label: '区间筛选' },
            { type: 'prefix', label: '前缀检索' },
            { type: 'topn', label: 'Top-N' }
          ]"
          :key="item.type"
          class="btn small"
          :class="{ primary: benchType === item.type }"
          :disabled="benchLoading"
          @click="runBench(item.type as 'lookup' | 'range' | 'prefix' | 'topn')"
        >
          {{ item.label }}
        </button>
      </div>
      <TimingBars v-if="benchBars.length" class="bench-bars" :items="benchBars" :note="benchNote" />
    </PanelBox>
  </div>
</template>

<style scoped>
.row {
  display: flex;
  align-items: center;
  gap: 12px;
}

.chart-grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 16px;
}

.bench-bars {
  margin-top: 16px;
}

@media (max-width: 1100px) {
  .chart-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}
</style>
