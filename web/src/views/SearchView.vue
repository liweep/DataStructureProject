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
import { formatDate, formatDuration, formatMs, formatNumber, sortKeyLabel } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

type Tab = 'prefix' | 'range' | 'exact'
const activeTab = ref<Tab>('prefix')

/* ---------- 前缀检索 ---------- */
const prefixText = ref('爱情')
const prefixLoading = ref(false)
const prefixResult = ref<PrefixResult | null>(null)

const prefixBars = computed(() => {
  if (!prefixResult.value) {
    return []
  }
  return [
    { label: 'Trie 前缀检索', ms: prefixResult.value.tookMs, tone: 'gold' as const },
    {
      label: '线性前缀匹配',
      ms: prefixResult.value.baselineMs ?? 0,
      tone: 'violet' as const
    }
  ]
})

async function runPrefix(text?: string) {
  const q = (text ?? prefixText.value).trim()
  if (!q) {
    ui.push('前缀不能为空', 'error')
    return
  }
  prefixText.value = q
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

/* ---------- 区间筛选 ---------- */
const rangeKey = ref<'release_date' | 'duration'>('release_date')
const rangeLow = ref('20250101')
const rangeHigh = ref('20250131')
const rangeLoading = ref(false)
const rangeResult = ref<RangeResult | null>(null)

const rangeBars = computed(() => {
  if (!rangeResult.value) {
    return []
  }
  return [
    { label: 'AVL 区间查询', ms: rangeResult.value.tookMs, tone: 'gold' as const },
    { label: '线性区间过滤', ms: rangeResult.value.baselineMs ?? 0, tone: 'violet' as const }
  ]
})

const rangeUnit = computed(() => (rangeKey.value === 'duration' ? '秒' : 'YYYYMMDD'))

function applyRangeKey() {
  if (rangeKey.value === 'duration') {
    rangeLow.value = '240'
    rangeHigh.value = '300'
  } else {
    rangeLow.value = '20250101'
    rangeHigh.value = '20250131'
  }
  rangeResult.value = null
}

function setRangePreset(preset: 'month' | 'half' | 'decade' | 'song') {
  if (preset === 'song') {
    rangeKey.value = 'duration'
    rangeLow.value = '240'
    rangeHigh.value = '300'
  } else {
    rangeKey.value = 'release_date'
    if (preset === 'month') {
      rangeLow.value = '20250101'
      rangeHigh.value = '20250131'
    } else if (preset === 'half') {
      rangeLow.value = '20250701'
      rangeHigh.value = '20251231'
    } else {
      rangeLow.value = '20000101'
      rangeHigh.value = '20091231'
    }
  }
  void runRange()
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

/* ---------- 复合键精确定位 ---------- */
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
    exactError.value = err instanceof ApiError ? err.message : '查询失败'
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

runPrefix()
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>检索实验室</h1>
        <p>
          三种索引用同一份曲库：Trie 沿前缀下推、AVL 用区间剪枝、复合键把「字段值 + 编号」作为唯一键。
          每次查询同时跑一遍线性基线，结果与耗时并列展示。
        </p>
      </div>
    </div>

    <div class="tabs">
      <button
        class="tab"
        :class="{ active: activeTab === 'prefix' }"
        @click="activeTab = 'prefix'"
      >
        <AppIcon name="search" :size="15" />
        前缀检索
        <span class="tab-sub">Trie</span>
      </button>
      <button class="tab" :class="{ active: activeTab === 'range' }" @click="activeTab = 'range'">
        <AppIcon name="chart" :size="15" />
        区间筛选
        <span class="tab-sub">AVL</span>
      </button>
      <button class="tab" :class="{ active: activeTab === 'exact' }" @click="activeTab = 'exact'">
        <AppIcon name="bolt" :size="15" />
        复合键定位
        <span class="tab-sub">AVL</span>
      </button>
    </div>

    <template v-if="activeTab === 'prefix'">
      <PanelBox title="按歌名 / 歌手前缀检索" hint="Trie：O(m + k)">
        <div class="form-row">
          <div class="field grow">
            <label>前缀</label>
            <input
              v-model="prefixText"
              class="input"
              placeholder="输入歌名或歌手前缀，例如 爱情、周杰伦"
              @keyup.enter="runPrefix()"
            />
          </div>
          <button class="btn primary" :disabled="prefixLoading" @click="runPrefix()">
            <AppIcon name="search" :size="14" />
            检索
          </button>
        </div>
        <div class="chips">
          <button
            v-for="word in ['爱情', '周杰伦', '爱你', '爱', 'Happy']"
            :key="word"
            class="chip"
            @click="runPrefix(word)"
          >
            {{ word }}
          </button>
        </div>

        <div v-if="prefixResult" class="result-head">
          <span class="tag gold">命中 {{ formatNumber(prefixResult.total) }} 首</span>
          <span v-if="prefixResult.truncated" class="tag">仅显示前 100 条</span>
          <span class="muted">歌名树与歌手树分别检索后按编号去重合并</span>
        </div>

        <div v-if="prefixBars.length" class="compare">
          <TimingBars
            :items="prefixBars"
            note="前缀越具体，Trie 需要遍历的子树越小；短前缀时输出成本占主导，优势会被摊薄。"
          />
        </div>

        <div class="table-shell">
          <SongTable
            :songs="prefixResult?.items ?? []"
            empty-text="没有匹配的前缀"
            @select="() => undefined"
            @add="add"
            @play="play"
          />
        </div>
      </PanelBox>
    </template>

    <template v-else-if="activeTab === 'range'">
      <PanelBox title="闭区间筛选" hint="AVL：O(log n + k)">
        <div class="form-row">
          <div class="field">
            <label>字段</label>
            <select v-model="rangeKey" class="select" @change="applyRangeKey">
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
            <AppIcon name="chart" :size="14" />
            筛选
          </button>
        </div>
        <div class="chips">
          <button class="chip" @click="setRangePreset('month')">2025 年 1 月</button>
          <button class="chip" @click="setRangePreset('half')">2025 下半年</button>
          <button class="chip" @click="setRangePreset('decade')">2000–2009</button>
          <button class="chip" @click="setRangePreset('song')">时长 4–5 分钟</button>
        </div>

        <div v-if="rangeResult" class="result-head">
          <span class="tag gold">命中 {{ formatNumber(rangeResult.total) }} 首</span>
          <span class="tag">按 {{ sortKeyLabel(rangeResult.key) }} 升序</span>
          <span v-if="rangeResult.truncated" class="tag">仅显示前 100 条</span>
        </div>

        <div v-if="rangeBars.length" class="compare">
          <TimingBars
            :items="rangeBars"
            note="命中量接近全库时，AVL 的有序输出与链表扩容成本会抵消剪枝收益；窄区间才是它的主场。"
          />
        </div>

        <div class="table-shell">
          <SongTable
            :songs="rangeResult?.items ?? []"
            empty-text="区间内没有歌曲"
            @select="() => undefined"
            @add="add"
            @play="play"
          />
        </div>
      </PanelBox>
    </template>

    <template v-else>
      <div class="exact-grid">
        <PanelBox title="复合键精确查找" hint="(字段值, 编号)">
          <div class="form-row">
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
              <label>歌曲编号</label>
              <input v-model="exactId" class="input mono" />
            </div>
            <button class="btn primary" :disabled="exactLoading" @click="runExact">
              <AppIcon name="bolt" :size="14" />
              查找
            </button>
          </div>
          <p class="hint">
            AVL 的键不是单一字段值：发行日期相同的歌曲往往很多，必须把歌曲编号作为第二关键字，
            才能保证每个键唯一，并在旋转后仍能正确比较。
          </p>

          <div v-if="exactResult" class="exact-result">
            <div class="exact-title">
              <span class="num">{{ exactResult.song.title }}</span>
              <span class="tag gold">{{ formatMs(exactResult.tookMs) }}</span>
            </div>
            <div class="exact-meta">
              <span>#{{ exactResult.song.id }}</span>
              <span>{{ exactResult.song.artist }}</span>
              <span class="mono">{{ formatDate(exactResult.song.releaseDate) }}</span>
              <span class="mono">{{ formatDuration(exactResult.song.durationSec) }}</span>
            </div>
            <div class="exact-actions">
              <button class="btn primary" @click="play(exactResult.song)">
                <AppIcon name="play" :size="13" />
                播放
              </button>
              <button class="btn" @click="add(exactResult.song)">
                <AppIcon name="plus" :size="13" />
                加入列表
              </button>
            </div>
          </div>
          <div v-else-if="exactError" class="exact-error">
            <AppIcon name="close" :size="13" />
            {{ exactError }}
          </div>
          <div v-else class="empty">
            <strong>输入字段值与编号后查找</strong>
            <span>例如 发行日期 19911201 + 编号 1</span>
          </div>
        </PanelBox>

        <PanelBox title="为什么需要复合键" hint="设计要点">
          <ul class="notes">
            <li>单一字段值在曲库中大量重复（同一天发行、同一时长），无法唯一定位一首歌。</li>
            <li>把编号作为第二关键字后，键值全序唯一，旋转与查找的比较方向才稳定。</li>
            <li>区间查询因此可以只用一个字段做上下界剪枝，同时输出天然按字段值升序。</li>
            <li>哈希表用编号做键，适合「已知编号」的场景；AVL 用复合键，适合「已知字段值」的场景。</li>
          </ul>
        </PanelBox>
      </div>
    </template>
  </div>
</template>

<style scoped>
.tabs {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  padding: 6px;
  border: 1px solid var(--line);
  border-radius: 14px;
  background: rgba(255, 255, 255, 0.02);
  width: fit-content;
}

.tab {
  display: inline-flex;
  align-items: center;
  gap: 8px;
  padding: 9px 16px;
  border-radius: 10px;
  border: none;
  background: transparent;
  color: var(--text-dim);
  font-size: 13px;
  cursor: pointer;
  transition: background 0.16s ease, color 0.16s ease;
}

.tab:hover {
  color: var(--text);
  background: rgba(255, 255, 255, 0.04);
}

.tab.active {
  background: var(--gold-soft);
  color: var(--gold);
  box-shadow: inset 0 0 0 1px rgba(233, 180, 76, 0.28);
}

.tab-sub {
  font-family: var(--font-mono);
  font-size: 10.5px;
  padding: 1px 6px;
  border-radius: 999px;
  background: rgba(255, 255, 255, 0.06);
  color: var(--muted);
}

.tab.active .tab-sub {
  background: rgba(233, 180, 76, 0.16);
  color: var(--gold);
}

.field.grow {
  flex: 1;
  min-width: 220px;
}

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

.result-head {
  display: flex;
  align-items: center;
  gap: 10px;
  flex-wrap: wrap;
  margin: 16px 0 12px;
  font-size: 12px;
}

.compare {
  padding: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  background: rgba(255, 255, 255, 0.02);
  margin-bottom: 14px;
}

.table-shell {
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  overflow: hidden;
}

.exact-grid {
  display: grid;
  grid-template-columns: minmax(0, 1fr) 340px;
  gap: 16px;
  align-items: start;
}

.hint {
  margin-top: 14px;
  font-size: 12px;
  color: var(--muted);
  line-height: 1.8;
}

.exact-result {
  margin-top: 16px;
  padding: 16px;
  border-radius: var(--radius-sm);
  border: 1px solid rgba(233, 180, 76, 0.24);
  background: linear-gradient(160deg, rgba(233, 180, 76, 0.09), rgba(255, 255, 255, 0.01));
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.exact-title {
  display: flex;
  align-items: center;
  gap: 10px;
  font-size: 18px;
  font-weight: 600;
}

.exact-meta {
  display: flex;
  gap: 14px;
  flex-wrap: wrap;
  font-size: 12px;
  color: var(--text-dim);
}

.exact-actions {
  display: flex;
  gap: 8px;
  margin-top: 4px;
}

.exact-error {
  display: flex;
  align-items: center;
  gap: 8px;
  margin-top: 16px;
  padding: 10px 12px;
  border-radius: 9px;
  font-size: 12px;
  color: var(--rose);
  border: 1px solid rgba(240, 120, 140, 0.3);
  background: var(--rose-soft);
}

.notes {
  margin: 0;
  padding-left: 18px;
  display: flex;
  flex-direction: column;
  gap: 10px;
  font-size: 12.5px;
  color: var(--text-dim);
  line-height: 1.75;
}

.notes li::marker {
  color: var(--gold);
}

@media (max-width: 1180px) {
  .exact-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}
</style>
