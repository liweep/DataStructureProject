<script setup lang="ts">
import { computed, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { PrefixResult, RangeResult, Song, SongDetail } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import SongTable from '@/components/SongTable.vue'
import TimingBars from '@/components/TimingBars.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatMs, formatNumber } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

type Tab = 'prefix' | 'range' | 'exact'
const activeTab = ref<Tab>('prefix')

const prefixText = ref('爱情')
const prefixLoading = ref(false)
const prefixResult = ref<PrefixResult | null>(null)

const prefixBars = computed(() =>
  prefixResult.value
    ? [
        { label: 'Trie', ms: prefixResult.value.tookMs, tone: 'primary' as const },
        { label: '线性', ms: prefixResult.value.baselineMs ?? 0, tone: 'gray' as const }
      ]
    : []
)

async function runPrefix() {
  const q = prefixText.value.trim()
  if (!q) {
    ui.push('请输入前缀', 'error')
    return
  }
  prefixLoading.value = true
  try {
    prefixResult.value = await api.prefix({ q, algo: 'trie', compare: true, limit: 100 })
  } catch (err) {
    prefixResult.value = null
    ui.push(err instanceof ApiError ? err.message : '检索失败', 'error')
  } finally {
    prefixLoading.value = false
  }
}

const rangeKey = ref<'release_date' | 'duration'>('release_date')
const rangeLow = ref('20250101')
const rangeHigh = ref('20251231')
const rangeLoading = ref(false)
const rangeResult = ref<RangeResult | null>(null)

const rangeBars = computed(() =>
  rangeResult.value
    ? [
        { label: 'AVL', ms: rangeResult.value.tookMs, tone: 'primary' as const },
        { label: '线性', ms: rangeResult.value.baselineMs ?? 0, tone: 'gray' as const }
      ]
    : []
)

const rangeUnit = computed(() => (rangeKey.value === 'duration' ? '秒' : 'YYYYMMDD'))

function onRangeKeyChange() {
  if (rangeKey.value === 'duration') {
    rangeLow.value = '240'
    rangeHigh.value = '300'
  } else {
    rangeLow.value = '20250101'
    rangeHigh.value = '20251231'
  }
  rangeResult.value = null
}

async function runRange() {
  const low = Number(rangeLow.value)
  const high = Number(rangeHigh.value)
  if (!Number.isFinite(low) || !Number.isFinite(high) || low <= 0 || high <= 0) {
    ui.push('上下界必须是正整数', 'error')
    return
  }
  if (low > high) {
    ui.push('下界不能大于上界', 'error')
    return
  }
  rangeLoading.value = true
  try {
    rangeResult.value = await api.range({
      key: rangeKey.value,
      low,
      high,
      algo: 'avl',
      compare: true,
      limit: 100
    })
  } catch (err) {
    rangeResult.value = null
    ui.push(err instanceof ApiError ? err.message : '筛选失败', 'error')
  } finally {
    rangeLoading.value = false
  }
}

const exactKey = ref<'release_date' | 'duration'>('release_date')
const exactValue = ref('19911201')
const exactId = ref('1')
const exactLoading = ref(false)
const exactResult = ref<SongDetail | null>(null)
const exactError = ref('')

async function runExact() {
  const value = Number(exactValue.value)
  const id = Number(exactId.value)
  if (!Number.isFinite(value) || !Number.isFinite(id) || value <= 0 || id <= 0) {
    ui.push('字段值与编号必须是正整数', 'error')
    return
  }
  exactLoading.value = true
  exactError.value = ''
  try {
    exactResult.value = await api.avlFind(exactKey.value, value, id)
  } catch (err) {
    exactResult.value = null
    exactError.value = err instanceof ApiError ? err.message : '未找到'
  } finally {
    exactLoading.value = false
  }
}

function play(song: Song) {
  void player.play(song.id)
}

function add(song: Song) {
  void player.addToPlaylist(song.id)
}

void runPrefix()
</script>

<template>
  <div class="page">
    <div class="segmented">
      <button class="seg" :class="{ active: activeTab === 'prefix' }" @click="activeTab = 'prefix'">
        前缀检索
      </button>
      <button class="seg" :class="{ active: activeTab === 'range' }" @click="activeTab = 'range'">
        区间筛选
      </button>
      <button class="seg" :class="{ active: activeTab === 'exact' }" @click="activeTab = 'exact'">
        复合键
      </button>
    </div>

    <PanelBox v-if="activeTab === 'prefix'">
      <div class="toolbar">
        <div class="field grow">
          <label>前缀</label>
          <input v-model="prefixText" class="input" placeholder="歌名或歌手前缀" @keyup.enter="runPrefix" />
        </div>
        <button class="btn primary" :disabled="prefixLoading" @click="runPrefix">
          <AppIcon name="search" :size="14" />
          检索
        </button>
      </div>

      <template v-if="prefixResult">
        <div class="result-row">
          <span class="tag blue">命中 {{ formatNumber(prefixResult.total) }} 首</span>
          <span v-if="prefixResult.truncated" class="tag">显示前 100 条</span>
        </div>
        <TimingBars v-if="prefixResult.total > 0" :items="prefixBars" />
        <div class="table-shell">
          <SongTable
            :songs="prefixResult.items"
            empty-text="没有匹配结果"
            @select="() => undefined"
            @add="add"
            @play="play"
          />
        </div>
      </template>
      <div v-else class="empty">输入前缀后检索</div>
    </PanelBox>

    <PanelBox v-else-if="activeTab === 'range'">
      <div class="toolbar">
        <div class="field">
          <label>字段</label>
          <select v-model="rangeKey" class="select" @change="onRangeKeyChange">
            <option value="release_date">发行日期</option>
            <option value="duration">时长</option>
          </select>
        </div>
        <div class="field">
          <label>下界（{{ rangeUnit }}）</label>
          <input v-model="rangeLow" class="input mono" />
        </div>
        <div class="field">
          <label>上界（{{ rangeUnit }}）</label>
          <input v-model="rangeHigh" class="input mono" />
        </div>
        <button class="btn primary" :disabled="rangeLoading" @click="runRange">
          <AppIcon name="search" :size="14" />
          筛选
        </button>
      </div>

      <template v-if="rangeResult">
        <div class="result-row">
          <span class="tag blue">命中 {{ formatNumber(rangeResult.total) }} 首</span>
          <span v-if="rangeResult.truncated" class="tag">显示前 100 条</span>
        </div>
        <TimingBars v-if="rangeResult.total > 0" :items="rangeBars" />
        <div class="table-shell">
          <SongTable
            :songs="rangeResult.items"
            empty-text="区间内没有歌曲"
            @select="() => undefined"
            @add="add"
            @play="play"
          />
        </div>
      </template>
      <div v-else class="empty">设置上下界后筛选</div>
    </PanelBox>

    <template v-else>
      <PanelBox>
        <div class="toolbar">
          <div class="field">
            <label>字段</label>
            <select v-model="exactKey" class="select">
              <option value="release_date">发行日期</option>
              <option value="duration">时长</option>
            </select>
          </div>
          <div class="field">
            <label>字段值</label>
            <input v-model="exactValue" class="input mono" />
          </div>
          <div class="field">
            <label>编号</label>
            <input v-model="exactId" class="input mono" />
          </div>
          <button class="btn primary" :disabled="exactLoading" @click="runExact">
            <AppIcon name="search" :size="14" />
            查找
          </button>
        </div>

        <div v-if="exactResult" class="exact">
          <div class="exact-head">
            <strong>{{ exactResult.song.title }}</strong>
            <span class="tag blue">{{ formatMs(exactResult.tookMs) }}</span>
          </div>
          <div class="exact-meta">
            <span>{{ exactResult.song.artist }}</span>
            <span class="mono">{{ formatDate(exactResult.song.releaseDate) }}</span>
            <span class="mono">{{ formatDuration(exactResult.song.durationSec) }}</span>
            <span class="mono">#{{ exactResult.song.id }}</span>
          </div>
          <div class="exact-actions">
            <button class="btn primary" @click="play(exactResult.song)">
              <AppIcon name="play" :size="13" />
              播放
            </button>
            <button class="btn" @click="add(exactResult.song)">
              <AppIcon name="plus" :size="13" />
              加入播放列表
            </button>
          </div>
        </div>
        <div v-else-if="exactError" class="error-text">{{ exactError }}</div>
        <div v-else class="empty">输入字段值与编号后查找</div>
      </PanelBox>
    </template>
  </div>
</template>

<style scoped>
.result-row {
  display: flex;
  align-items: center;
  gap: 8px;
  margin: 14px 0 10px;
  font-size: 12px;
}

.result-row + :deep(.bars) {
  margin-bottom: 14px;
}

.table-shell {
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  overflow: hidden;
  margin-top: 12px;
}

.exact {
  display: flex;
  flex-direction: column;
  gap: 8px;
  margin-top: 16px;
  padding: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  background: var(--surface-2);
}

.exact-head {
  display: flex;
  align-items: center;
  gap: 10px;
}

.exact-head strong {
  font-size: 15px;
  font-weight: 600;
}

.exact-meta {
  display: flex;
  gap: 14px;
  flex-wrap: wrap;
  font-size: 12.5px;
  color: var(--text-2);
}

.exact-actions {
  display: flex;
  gap: 8px;
  margin-top: 2px;
}

.error-text {
  margin-top: 14px;
  font-size: 12.5px;
  color: var(--danger);
}
</style>
