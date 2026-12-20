<script setup lang="ts">
import { computed, onMounted, ref, watch } from 'vue'

import { api, ApiError } from '@/api/client'
import type { Song, SongPage } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import SongTable from '@/components/SongTable.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, qqSearchUrl } from '@/utils/format'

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
const idInput = ref('')

let keywordTimer = 0

const totalPages = computed(() => Math.max(1, Math.ceil((data.value?.total ?? 0) / pageSize.value)))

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
    ui.push(err instanceof ApiError ? err.message : '加载失败', 'error')
  } finally {
    loading.value = false
  }
}

function onKeywordInput() {
  window.clearTimeout(keywordTimer)
  keywordTimer = window.setTimeout(() => load(true), 300)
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
    ui.push(`编号 ${id}：${result.song.title}`)
  } catch (err) {
    selected.value = null
    ui.push(err instanceof ApiError ? err.message : '查询失败', 'error')
  }
}

watch([sort, order, pageSize], () => load(true))

onMounted(() => {
  void load()
})
</script>

<template>
  <div class="page">
    <PanelBox>
      <div class="toolbar">
        <div class="field grow">
          <label>关键词</label>
          <input v-model="keyword" class="input" placeholder="歌名或歌手" @input="onKeywordInput" />
        </div>
        <div class="field">
          <label>排序</label>
          <select v-model="sort" class="select">
            <option value="id">编号</option>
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
        <button class="btn icon" title="刷新" @click="load()">
          <AppIcon name="refresh" :size="14" />
        </button>
      </div>

      <div class="table-shell">
        <div v-if="loading" class="loading">
          <div class="skeleton" style="width: 55%" />
          <div class="skeleton" style="width: 78%" />
          <div class="skeleton" style="width: 66%" />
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
        <span class="pager-info mono">{{ page }} / {{ totalPages }}</span>
        <button class="btn small" :disabled="page >= totalPages" @click="changePage(1)">下一页</button>
      </div>
    </PanelBox>

    <PanelBox title="歌曲详情">
      <template #actions>
        <input
          v-model="idInput"
          class="input mono lookup-input"
          placeholder="按编号查询"
          @keyup.enter="lookupById"
        />
        <button class="btn small" @click="lookupById">查询</button>
      </template>
      <div v-if="selected" class="detail">
        <div class="detail-head">
          <strong>{{ selected.title }}</strong>
          <span class="tag">{{ formatDuration(selected.durationSec) }}</span>
        </div>
        <div class="detail-meta">
          <span>{{ selected.artist }}</span>
          <span class="mono">{{ formatDate(selected.releaseDate) }}</span>
          <span class="mono">#{{ selected.id }}</span>
        </div>
        <div class="detail-actions">
          <button class="btn primary" @click="player.play(selected.id)">
            <AppIcon name="play" :size="13" />
            播放
          </button>
          <button class="btn" @click="player.addToPlaylist(selected.id)">
            <AppIcon name="plus" :size="13" />
            加入播放列表
          </button>
          <a
            class="btn"
            :href="qqSearchUrl(selected.title, selected.artist)"
            target="_blank"
            rel="noreferrer"
          >
            QQ音乐
          </a>
        </div>
      </div>
      <div v-else class="empty">点击表格中的歌曲或按编号查询</div>
    </PanelBox>
  </div>
</template>

<style scoped>
.table-shell {
  position: relative;
  margin-top: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  overflow: hidden;
}

.loading {
  display: flex;
  flex-direction: column;
  gap: 12px;
  padding: 20px;
}

.pager {
  border-top: none;
  padding: 10px 0 0;
}

.lookup-input {
  width: 150px;
}

.detail {
  display: flex;
  flex-direction: column;
  gap: 8px;
}

.detail-head {
  display: flex;
  align-items: center;
  gap: 10px;
}

.detail-head strong {
  font-size: 15px;
  font-weight: 600;
}

.detail-meta {
  display: flex;
  gap: 14px;
  flex-wrap: wrap;
  font-size: 12.5px;
  color: var(--text-2);
}

.detail-actions {
  display: flex;
  gap: 8px;
  margin-top: 2px;
}
</style>
