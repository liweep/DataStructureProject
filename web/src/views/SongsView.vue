<script setup lang="ts">
import { computed, onMounted, ref, watch } from 'vue'

import { api, ApiError } from '@/api/client'
import type { Song, SongPage } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import SongTable from '@/components/SongTable.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatMs, formatNumber, sortKeyLabel } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

const keyword = ref('')
const sort = ref('id')
const order = ref<'asc' | 'desc'>('asc')
const pageSize = ref(20)
const page = ref(1)
const data = ref<SongPage | null>(null)
const loading = ref(false)
const selected = ref<Song | null>(null)
const verify = ref<{ ok: boolean; text: string; ms?: number } | null>(null)
const probe = ref<string>('')
const idInput = ref('')

let keywordTimer = 0

const totalPages = computed(() => {
  const total = data.value?.total ?? 0
  return Math.max(1, Math.ceil(total / pageSize.value))
})

const rangeText = computed(() => {
  if (!data.value || data.value.total === 0) {
    return '0 条'
  }
  const from = data.value.offset + 1
  const to = Math.min(data.value.offset + data.value.items.length, data.value.total)
  return `${formatNumber(from)}–${formatNumber(to)} / ${formatNumber(data.value.total)}`
})

async function load(resetPage = false) {
  if (resetPage) {
    page.value = 1
  }
  loading.value = true
  try {
    data.value = await api.songs({
      offset: (page.value - 1) * pageSize.value,
      limit: pageSize.value,
      keyword: keyword.value.trim() || undefined,
      sort: sort.value,
      order: order.value
    })
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '曲库加载失败', 'error')
  } finally {
    loading.value = false
  }
}

function onKeywordInput() {
  window.clearTimeout(keywordTimer)
  keywordTimer = window.setTimeout(() => load(true), 320)
}

function changePage(delta: number) {
  const next = page.value + delta
  if (next < 1 || next > totalPages.value) {
    return
  }
  page.value = next
  void load()
}

function selectSong(song: Song) {
  selected.value = song
  verify.value = null
  probe.value = ''
  idInput.value = String(song.id)
}

async function lookupById() {
  const id = Number(idInput.value)
  if (!Number.isInteger(id) || id <= 0) {
    ui.push('请输入正整数编号', 'error')
    return
  }
  try {
    const result = await api.song(id)
    selected.value = result.song
    verify.value = {
      ok: true,
      text: `哈希表命中，单次 ${formatMs(result.tookMs)}`,
      ms: result.tookMs
    }
    ui.push(`编号 ${id} 命中《${result.song.title}》`)
  } catch (err) {
    selected.value = null
    verify.value = {
      ok: false,
      text: err instanceof ApiError ? err.message : '查询失败'
    }
  }
}

async function verifyAvl() {
  if (!selected.value) {
    return
  }
  try {
    const result = await api.avlFind(
      'release_date',
      selected.value.releaseDate,
      selected.value.id
    )
    verify.value = {
      ok: true,
      text: `AVL 复合键 (日期, 编号) 命中，单次 ${formatMs(result.tookMs)}`,
      ms: result.tookMs
    }
  } catch (err) {
    verify.value = {
      ok: false,
      text: err instanceof ApiError ? err.message : 'AVL 未命中'
    }
  }
}

async function runHashProbe() {
  if (!selected.value) {
    return
  }
  probe.value = '探针执行中…'
  try {
    const result = await api.hashProbe(selected.value.id)
    probe.value =
      `hash_remove ${formatMs(result.removeMs)} + hash_insert ${formatMs(result.insertMs)}` +
      `，规模 ${result.sizeBefore} → ${result.sizeAfter}` +
      `${result.ok ? '，索引一致' : '，索引不一致'}`
    ui.push(result.ok ? '哈希探针通过，索引规模未变' : '探针后规模异常', result.ok ? 'success' : 'error')
  } catch (err) {
    probe.value = err instanceof ApiError ? err.message : '探针失败'
  }
}

watch([sort, order, pageSize], () => load(true))

onMounted(() => {
  void load()
})
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>曲库浏览</h1>
        <p>
          分页浏览全库，支持按歌名/歌手关键词线性过滤与多字段排序；右侧可直接按编号走哈希表精确查询，
          并用 AVL 复合键复核同一条记录。
        </p>
      </div>
      <div class="head-actions">
        <span class="tag mono">查询 {{ formatMs(data?.tookMs) }}</span>
      </div>
    </div>

    <div class="songs-grid">
      <PanelBox title="全部歌曲" :hint="keyword ? `关键词「${keyword}」` : '按编号升序默认排列'">
        <template #actions>
          <span class="tag mono">{{ rangeText }}</span>
        </template>

        <div class="toolbar">
          <div class="field grow">
            <label>关键词（歌名 / 歌手）</label>
            <input
              v-model="keyword"
              class="input"
              placeholder="例如：周杰伦、爱情、Happy"
              @input="onKeywordInput"
            />
          </div>
          <div class="field">
            <label>排序字段</label>
            <select v-model="sort" class="select">
              <option value="id">歌曲编号</option>
              <option value="release_date">发行日期</option>
              <option value="duration">时长</option>
            </select>
          </div>
          <div class="field">
            <label>方向</label>
            <select v-model="order" class="select">
              <option value="asc">升序</option>
              <option value="desc">降序</option>
            </select>
          </div>
          <div class="field">
            <label>每页</label>
            <select v-model.number="pageSize" class="select">
              <option :value="20">20</option>
              <option :value="50">50</option>
              <option :value="100">100</option>
            </select>
          </div>
          <button class="btn" :disabled="loading" @click="load()">
            <AppIcon name="refresh" :size="14" />
            刷新
          </button>
        </div>

        <div class="table-shell">
          <div v-if="loading" class="loading-layer">
            <div class="skeleton" style="width: 60%" />
            <div class="skeleton" style="width: 82%" />
            <div class="skeleton" style="width: 74%" />
            <div class="skeleton" style="width: 88%" />
          </div>
          <SongTable
            v-else
            :songs="data?.items ?? []"
            :active-id="selected?.id ?? null"
            empty-text="没有匹配的歌曲"
            @select="selectSong"
            @add="(song) => player.addToPlaylist(song.id)"
            @play="(song) => player.play(song.id)"
          />
        </div>

        <div class="pager">
          <button class="btn small" :disabled="page <= 1" @click="changePage(-1)">上一页</button>
          <span class="pager-text mono">{{ page }} / {{ totalPages }}</span>
          <button class="btn small" :disabled="page >= totalPages" @click="changePage(1)">
            下一页
          </button>
          <span class="pager-sort muted">按 {{ sortKeyLabel(sort) }} {{ order === 'asc' ? '升序' : '降序' }}</span>
        </div>
      </PanelBox>

      <div class="detail-stack">
        <PanelBox title="按编号精确查询" hint="哈希表 O(1)">
          <div class="lookup">
            <input
              v-model="idInput"
              class="input mono"
              placeholder="歌曲编号，例如 12122"
              @keyup.enter="lookupById"
            />
            <button class="btn primary" @click="lookupById">
              <AppIcon name="search" :size="14" />
              查询
            </button>
          </div>
          <div v-if="verify" class="verify" :class="verify.ok ? 'ok' : 'fail'">
            <AppIcon :name="verify.ok ? 'bolt' : 'close'" :size="13" />
            <span>{{ verify.text }}</span>
          </div>
        </PanelBox>

        <PanelBox title="歌曲详情" hint="点击左侧行可切换">
          <div v-if="selected" class="detail">
            <div class="detail-head">
              <span class="detail-id mono">#{{ selected.id }}</span>
              <span class="tag">{{ formatDuration(selected.durationSec) }}</span>
            </div>
            <h3>{{ selected.title }}</h3>
            <p class="detail-artist">{{ selected.artist }}</p>
            <dl class="detail-meta">
              <div>
                <dt>发行日期</dt>
                <dd class="mono">{{ formatDate(selected.releaseDate) }}</dd>
              </div>
              <div>
                <dt>时长</dt>
                <dd class="mono">{{ selected.durationSec }} 秒</dd>
              </div>
              <div>
                <dt>AVL 复合键</dt>
                <dd class="mono">({{ selected.releaseDate }}, {{ selected.id }})</dd>
              </div>
            </dl>
            <div class="detail-actions">
              <button class="btn primary" @click="player.play(selected.id)">
                <AppIcon name="play" :size="14" />
                播放
              </button>
              <button class="btn" @click="player.addToPlaylist(selected.id)">
                <AppIcon name="plus" :size="14" />
                加入列表
              </button>
              <button class="btn ghost" @click="verifyAvl">AVL 复核</button>
              <button class="btn ghost" @click="runHashProbe">哈希探针</button>
            </div>
            <p v-if="probe" class="probe-note mono">{{ probe }}</p>
          </div>
          <div v-else class="empty">
            <strong>还没有选中歌曲</strong>
            <span>点左侧任意一行，或直接按编号查询</span>
          </div>
        </PanelBox>
      </div>
    </div>
  </div>
</template>

<style scoped>
.songs-grid {
  display: grid;
  grid-template-columns: minmax(0, 1fr) 320px;
  gap: 16px;
  align-items: start;
}

.detail-stack {
  display: flex;
  flex-direction: column;
  gap: 16px;
}

.toolbar {
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
  align-items: flex-end;
  margin-bottom: 14px;
}

.toolbar .field.grow {
  flex: 1;
  min-width: 200px;
}

.toolbar .field {
  min-width: 112px;
}

.table-shell {
  position: relative;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  overflow: hidden;
}

.loading-layer {
  display: flex;
  flex-direction: column;
  gap: 14px;
  padding: 22px;
}

.pager {
  display: flex;
  align-items: center;
  gap: 10px;
  margin-top: 14px;
}

.pager-text {
  font-size: 12px;
  color: var(--text-dim);
}

.pager-sort {
  margin-left: auto;
  font-size: 11.5px;
}

.lookup {
  display: flex;
  gap: 8px;
}

.lookup .input {
  flex: 1;
}

.verify {
  display: flex;
  align-items: center;
  gap: 8px;
  margin-top: 12px;
  padding: 9px 11px;
  border-radius: 9px;
  font-size: 12px;
  border: 1px solid var(--line);
}

.verify.ok {
  color: var(--mint);
  border-color: rgba(89, 211, 165, 0.3);
  background: var(--mint-soft);
}

.verify.fail {
  color: var(--rose);
  border-color: rgba(240, 120, 140, 0.3);
  background: var(--rose-soft);
}

.detail {
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.detail-head {
  display: flex;
  align-items: center;
  gap: 8px;
}

.detail-id {
  font-size: 11.5px;
  color: var(--gold);
}

.detail h3 {
  font-size: 19px;
  font-weight: 600;
  line-height: 1.35;
}

.detail-artist {
  font-size: 12.5px;
  color: var(--text-dim);
}

.detail-meta {
  display: flex;
  flex-direction: column;
  gap: 8px;
  margin: 6px 0 0;
  padding-top: 12px;
  border-top: 1px dashed var(--line);
}

.detail-meta div {
  display: flex;
  justify-content: space-between;
  gap: 12px;
  font-size: 12px;
}

.detail-meta dt {
  color: var(--muted);
}

.detail-meta dd {
  margin: 0;
  color: var(--text-dim);
}

.detail-actions {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  margin-top: 8px;
}

.probe-note {
  font-size: 10.5px;
  color: var(--mint);
  line-height: 1.6;
  word-break: break-all;
}

@media (max-width: 1180px) {
  .songs-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}
</style>
