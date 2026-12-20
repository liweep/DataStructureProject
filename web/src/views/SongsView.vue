<script setup lang="ts">
import { computed, onMounted, ref, watch } from 'vue'
import { RouterLink } from 'vue-router'

import { api } from '@/api/client'
import type { Song, SongPage } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import SongTable from '@/components/SongTable.vue'
import CoverArt from '@/components/ui/CoverArt.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatNumber, qqSearchUrl } from '@/utils/format'

const { player, play, add } = useSongActions()
const ui = useUiStore()
const { loading, run } = useAsyncTask('加载失败')

const keyword = ref('')
const sort = ref('id')
const order = ref<'asc' | 'desc'>('asc')
const pageSize = ref(20)
const page = ref(1)
const data = ref<SongPage | null>(null)
const selected = ref<Song | null>(null)
const idInput = ref('')

let keywordTimer = 0

const totalPages = computed(() => Math.max(1, Math.ceil((data.value?.total ?? 0) / pageSize.value)))

async function load(resetPage = false) {
  if (resetPage) {
    page.value = 1
  }
  const result = await run(() =>
    api.songs({
      offset: (page.value - 1) * pageSize.value,
      limit: pageSize.value,
      keyword: keyword.value.trim() || undefined,
      sort: sort.value,
      order: order.value
    })
  )

  if (result) {
    data.value = result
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
  } catch {
    selected.value = null
    ui.push('没有找到该编号的歌曲', 'error')
  }
}

watch([sort, order, pageSize], () => load(true))

onMounted(() => {
  void load()
})
</script>

<template>
  <div class="page">
    <div class="split">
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
            @add="add"
            @play="play"
          />
        </div>

        <div class="pager">
          <button class="btn small" :disabled="page <= 1" @click="changePage(-1)">上一页</button>
          <span class="pager-info mono">{{ page }} / {{ totalPages }}</span>
          <button class="btn small" :disabled="page >= totalPages" @click="changePage(1)">下一页</button>
          <span class="pager-spacer" />
          <span class="pager-info">共 {{ formatNumber(data?.total ?? 0) }} 首</span>
        </div>
      </PanelBox>

      <div class="stack-col">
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

          <div v-if="selected" class="detail-card">
            <div class="detail-head">
              <CoverArt
                :title="selected.title"
                :artist="selected.artist"
                :size="76"
                :rounded="false"
              />
              <div class="detail-info">
                <span class="detail-title">{{ selected.title }}</span>
                <span class="muted">{{ selected.artist }}</span>
              </div>
            </div>

            <div class="detail-meta">
              <span class="tag">{{ formatDuration(selected.durationSec) }}</span>
              <span class="mono">{{ formatDate(selected.releaseDate) }}</span>
              <span class="mono">#{{ selected.id }}</span>
            </div>

            <div class="detail-actions">
              <button class="btn primary" @click="play(selected)">
                <AppIcon name="play" :size="13" />
                播放
              </button>
              <button class="btn" @click="add(selected)">
                <AppIcon name="plus" :size="13" />
                加入列表
              </button>
            </div>

            <div class="detail-actions">
              <RouterLink to="/now-playing" class="btn small ghost">打开播放页</RouterLink>
              <a
                class="btn small ghost"
                :href="qqSearchUrl(selected.title, selected.artist)"
                target="_blank"
                rel="noreferrer"
              >
                QQ 音乐
              </a>
            </div>
          </div>

          <EmptyState v-else title="还没有选中歌曲" hint="点表格里的任意一行，或按编号查询" icon="music" />
        </PanelBox>

        <PanelBox title="队列" :hint="`${player.playlist.length} 首`">
          <div v-if="player.playlist.length > 0" class="queue-list">
            <div v-for="(song, index) in player.playlist.slice(0, 6)" :key="`${song.id}-${index}`" class="queue-item">
              <span class="mono muted">{{ index + 1 }}</span>
              <span class="queue-title">{{ song.title }}</span>
              <button class="btn icon small" title="播放" @click="play(song)">
                <AppIcon name="play" :size="12" />
              </button>
            </div>
            <RouterLink to="/playlist" class="btn small ghost queue-more">查看全部</RouterLink>
          </div>
          <EmptyState v-else title="播放列表为空" hint="从曲库加入几首歌" icon="queue" />
        </PanelBox>
      </div>
    </div>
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
  width: 140px;
}

.detail-info {
  display: flex;
  flex-direction: column;
  min-width: 0;
}

.queue-list {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.queue-item {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 6px 4px;
  border-bottom: 1px solid #f3f4f6;
  font-size: 12.5px;
}

.queue-item:last-of-type {
  border-bottom: none;
}

.queue-title {
  flex: 1;
  min-width: 0;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.queue-more {
  margin-top: 8px;
  align-self: flex-start;
}
</style>
