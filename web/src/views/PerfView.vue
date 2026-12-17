<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { BenchResult, PerfResult, PerfRow } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import EChart from '@/components/EChart.vue'
import PanelBox from '@/components/PanelBox.vue'
import TimingBars from '@/components/TimingBars.vue'
import { useUiStore } from '@/stores/ui'
import { formatMs, formatNumber, speedupText } from '@/utils/format'

const ui = useUiStore()

const scales = ['1k', '10k', '100k'] as const
type Scale = (typeof scales)[number]

const perf = ref<Record<string, PerfResult>>({})
const activeScale = ref<Scale>('10k')
const loading = ref(false)

const bench = ref<BenchResult | null>(null)
const benchType = ref<'lookup' | 'range' | 'prefix' | 'topn'>('lookup')
const benchLoading = ref(false)

const scaleLabels: Record<Scale, string> = {
  '1k': '1 千',
  '10k': '1 万',
  '100k': '10 万'
}

const AXIS_COLOR = '#6d7687'
const SPLIT_COLOR = 'rgba(255,255,255,0.06)'

function rowsOf(scale: Scale): PerfRow[] {
  return perf.value[scale]?.items ?? []
}

const activeRows = computed(() => rowsOf(activeScale.value))

function findAvg(scale: Scale, operation: string): number {
  const hit = rowsOf(scale).find((row) => row.operation === operation)
  return hit ? hit.avgMs : 0
}

const comparisonCards = computed(() => {
  const scale = activeScale.value
  const cards = [
    {
      label: '哈希 vs 线性',
      fast: findAvg(scale, 'hash_find'),
      slow: findAvg(scale, 'linear_search'),
      note: '按编号查找'
    },
    {
      label: 'Trie vs 线性',
      fast: findAvg(scale, 'trie_prefix_search'),
      slow: findAvg(scale, 'linear_prefix_match'),
      note: '前缀检索'
    },
    {
      label: 'AVL vs 线性',
      fast: findAvg(scale, 'avl_range_query'),
      slow: findAvg(scale, 'linear_filter'),
      note: '窄区间筛选'
    },
    {
      label: '堆 vs 全排序',
      fast: findAvg(scale, 'heap_top_n_n10'),
      slow: findAvg(scale, 'full_sort_top_n_n10'),
      note: 'Top-10'
    }
  ]
  return cards.map((card) => ({ ...card, text: speedupText(card.fast, card.slow) }))
})

const queryChart = computed(() => {
  const scale = activeScale.value
  const pairs = [
    ['哈希查找', 'hash_find', '线性查找', 'linear_search'],
    ['Trie 前缀', 'trie_prefix_search', '线性匹配', 'linear_prefix_match'],
    ['AVL 区间', 'avl_range_query', '线性过滤', 'linear_filter'],
    ['堆 Top-10', 'heap_top_n_n10', '全排序', 'full_sort_top_n_n10']
  ]
  return {
    backgroundColor: 'transparent',
    grid: { left: 52, right: 20, top: 46, bottom: 34 },
    tooltip: {
      trigger: 'axis',
      backgroundColor: 'rgba(20,24,33,0.96)',
      borderColor: 'rgba(255,255,255,0.12)',
      textStyle: { color: '#eef1f6', fontSize: 12 },
      valueFormatter: (value: number) => formatMs(value)
    },
    legend: {
      top: 8,
      right: 10,
      itemWidth: 10,
      itemHeight: 10,
      textStyle: { color: '#a9b1c0', fontSize: 11 }
    },
    xAxis: {
      type: 'category',
      data: pairs.map((pair) => pair[0]),
      axisLine: { lineStyle: { color: SPLIT_COLOR } },
      axisLabel: { color: AXIS_COLOR, fontSize: 11 },
      axisTick: { show: false }
    },
    yAxis: {
      type: 'log',
      name: 'ms',
      nameTextStyle: { color: AXIS_COLOR, fontSize: 10 },
      min: 0.0001,
      axisLine: { show: false },
      axisLabel: { color: AXIS_COLOR, fontSize: 10 },
      splitLine: { lineStyle: { color: SPLIT_COLOR } }
    },
    series: [
      {
        name: '索引结构',
        type: 'bar',
        data: pairs.map((pair) => findAvg(scale, pair[1] as string)),
        barWidth: 18,
        itemStyle: {
          borderRadius: [4, 4, 0, 0],
          color: {
            type: 'linear',
            x: 0,
            y: 0,
            x2: 0,
            y2: 1,
            colorStops: [
              { offset: 0, color: '#f0c065' },
              { offset: 1, color: 'rgba(233,180,76,0.35)' }
            ]
          }
        }
      },
      {
        name: '线性基线',
        type: 'bar',
        data: pairs.map((pair) => findAvg(scale, pair[3] as string)),
        barWidth: 18,
        itemStyle: {
          borderRadius: [4, 4, 0, 0],
          color: {
            type: 'linear',
            x: 0,
            y: 0,
            x2: 0,
            y2: 1,
            colorStops: [
              { offset: 0, color: '#9296ff' },
              { offset: 1, color: 'rgba(146,150,255,0.35)' }
            ]
          }
        }
      }
    ]
  }
})

const scaleChart = computed(() => {
  const load = scales.map((scale) => findAvg(scale, 'song_store_load_csv'))
  const memory = scales.map((scale) => {
    const row = rowsOf(scale).find((item) => item.operation === 'song_store_load_csv')
    return row ? row.memoryKb / 1024 : 0
  })
  return {
    backgroundColor: 'transparent',
    grid: { left: 52, right: 54, top: 46, bottom: 34 },
    tooltip: {
      trigger: 'axis',
      backgroundColor: 'rgba(20,24,33,0.96)',
      borderColor: 'rgba(255,255,255,0.12)',
      textStyle: { color: '#eef1f6', fontSize: 12 }
    },
    legend: {
      top: 8,
      right: 10,
      itemWidth: 10,
      itemHeight: 10,
      textStyle: { color: '#a9b1c0', fontSize: 11 }
    },
    xAxis: {
      type: 'category',
      data: scales.map((scale) => scaleLabels[scale]),
      axisLine: { lineStyle: { color: SPLIT_COLOR } },
      axisLabel: { color: AXIS_COLOR, fontSize: 11 },
      axisTick: { show: false }
    },
    yAxis: [
      {
        type: 'log',
        name: '加载 ms',
        nameTextStyle: { color: AXIS_COLOR, fontSize: 10 },
        min: 0.1,
        axisLine: { show: false },
        axisLabel: { color: AXIS_COLOR, fontSize: 10 },
        splitLine: { lineStyle: { color: SPLIT_COLOR } }
      },
      {
        type: 'log',
        name: '内存 MB',
        nameTextStyle: { color: AXIS_COLOR, fontSize: 10 },
        min: 0.01,
        axisLine: { show: false },
        axisLabel: { color: AXIS_COLOR, fontSize: 10 },
        splitLine: { show: false }
      }
    ],
    series: [
      {
        name: '加载耗时',
        type: 'line',
        smooth: true,
        symbolSize: 7,
        data: load,
        lineStyle: { width: 2, color: '#e9b44c' },
        itemStyle: { color: '#e9b44c' },
        areaStyle: {
          color: {
            type: 'linear',
            x: 0,
            y: 0,
            x2: 0,
            y2: 1,
            colorStops: [
              { offset: 0, color: 'rgba(233,180,76,0.22)' },
              { offset: 1, color: 'rgba(233,180,76,0)' }
            ]
          }
        }
      },
      {
        name: '常驻内存',
        type: 'line',
        yAxisIndex: 1,
        smooth: true,
        symbolSize: 7,
        data: memory,
        lineStyle: { width: 2, color: '#59d3a5' },
        itemStyle: { color: '#59d3a5' }
      }
    ]
  }
})

const benchBars = computed(() => {
  if (!bench.value) {
    return []
  }
  return bench.value.results.map((item, index) => ({
    label: item.label,
    ms: item.avgMs,
    tone: index === 0 ? ('gold' as const) : ('violet' as const)
  }))
})

const benchNote = computed(() => {
  const first = bench.value?.results[0]
  const second = bench.value?.results[1]
  if (!first || !second) {
    return ''
  }
  return `${first.label} ${speedupText(first.avgMs, second.avgMs)}（命中 ${formatNumber(first.items)} 条）`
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
    ui.push(err instanceof ApiError ? err.message : '性能数据加载失败', 'error')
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
    ui.push(err instanceof ApiError ? err.message : '基准执行失败', 'error')
  } finally {
    benchLoading.value = false
  }
}

function selectScale(scale: Scale) {
  activeScale.value = scale
}

onMounted(async () => {
  await loadPerf()
  await runBench('lookup')
})
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>性能实证</h1>
        <p>
          三档规模（1 千 / 1 万 / 10 万）的实测数据来自 results/perf_*.csv，与报告中的图表同源；
          实时基准则由服务端现场跑一遍索引与线性基线，结果随数据规模变化。
        </p>
      </div>
      <div class="head-actions">
        <button class="btn" :disabled="loading" @click="loadPerf">
          <AppIcon name="refresh" :size="14" />
          重新读取
        </button>
      </div>
    </div>

    <div class="scale-tabs">
      <button
        v-for="scale in scales"
        :key="scale"
        class="scale-tab"
        :class="{ active: activeScale === scale }"
        @click="selectScale(scale)"
      >
        <span>{{ scaleLabels[scale] }}</span>
        <span class="scale-sub mono">{{ scale }}</span>
      </button>
    </div>

    <div class="compare-grid">
      <div v-for="card in comparisonCards" :key="card.label" class="compare-card">
        <span class="compare-label">{{ card.label }}</span>
        <strong class="compare-value">{{ card.text }}</strong>
        <span class="compare-note">
          {{ card.note }} · {{ formatMs(card.fast) }} vs {{ formatMs(card.slow) }}
        </span>
      </div>
    </div>

    <div class="chart-grid">
      <PanelBox :title="`${scaleLabels[activeScale]}规模：索引 vs 线性基线`" hint="对数纵轴">
        <EChart :option="queryChart" :height="300" />
      </PanelBox>
      <PanelBox title="加载耗时与内存" hint="三档规模">
        <EChart :option="scaleChart" :height="300" />
      </PanelBox>
    </div>

    <PanelBox title="原始实测记录" :hint="`perf_${activeScale}.csv`">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th>用例</th>
              <th>操作</th>
              <th class="right">平均耗时</th>
              <th class="right">内存 / 附加</th>
              <th class="right">重复次数</th>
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

    <PanelBox title="实时基准" hint="服务端现场执行，含当前数据集规模">
      <div class="bench-actions">
        <button
          v-for="item in [
            { type: 'lookup', label: '编号查找' },
            { type: 'range', label: '区间筛选' },
            { type: 'prefix', label: '前缀检索' },
            { type: 'topn', label: 'Top-N' }
          ]"
          :key="item.type"
          class="btn"
          :class="{ primary: benchType === item.type }"
          :disabled="benchLoading"
          @click="runBench(item.type as 'lookup' | 'range' | 'prefix' | 'topn')"
        >
          <AppIcon name="bolt" :size="14" />
          {{ item.label }}
        </button>
      </div>

      <div v-if="benchBars.length" class="bench-result">
        <TimingBars :items="benchBars" :note="benchNote" />
        <p class="bench-hint">
          基准样本来自当前曲库：查找按均匀抽样取 200 个编号，区间取 2025 年 1 月，前缀取「爱情」，
          Top-N 取前 10。数值会随机器负载波动，看数量级即可。
        </p>
      </div>
      <div v-else class="empty">
        <strong>选择一个基准开始</strong>
        <span>服务端会同时执行索引与线性基线</span>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.scale-tabs {
  display: inline-flex;
  gap: 6px;
  padding: 5px;
  border: 1px solid var(--line);
  border-radius: 12px;
  background: rgba(255, 255, 255, 0.02);
  width: fit-content;
}

.scale-tab {
  display: flex;
  flex-direction: column;
  gap: 1px;
  align-items: flex-start;
  padding: 7px 16px;
  border-radius: 9px;
  border: none;
  background: transparent;
  color: var(--text-dim);
  cursor: pointer;
  font-size: 13px;
  transition: background 0.16s ease, color 0.16s ease;
}

.scale-tab.active {
  background: var(--gold-soft);
  color: var(--gold);
}

.scale-sub {
  font-size: 10px;
  color: var(--muted);
}

.compare-grid {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 12px;
}

.compare-card {
  display: flex;
  flex-direction: column;
  gap: 4px;
  padding: 14px 16px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: linear-gradient(165deg, rgba(255, 255, 255, 0.03), rgba(255, 255, 255, 0.01));
}

.compare-label {
  font-size: 11px;
  letter-spacing: 0.8px;
  text-transform: uppercase;
  color: var(--muted);
}

.compare-value {
  font-size: 18px;
  font-weight: 620;
  color: var(--gold);
}

.compare-note {
  font-size: 11px;
  color: var(--text-dim);
}

.chart-grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 16px;
}

.bench-actions {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  margin-bottom: 16px;
}

.bench-result {
  display: flex;
  flex-direction: column;
  gap: 12px;
}

.bench-hint {
  font-size: 11.5px;
  color: var(--muted);
  line-height: 1.8;
}

@media (max-width: 1180px) {
  .compare-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }

  .chart-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}

@media (max-width: 620px) {
  .compare-grid {
    grid-template-columns: 1fr;
  }
}
</style>
