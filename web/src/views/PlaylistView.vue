<script setup lang="ts">
import { onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { Song } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

const idInput = ref('')
const positionInput = ref('0')
const keyword = ref('')
const candidates = ref<Song[]>([])
const searching = ref(false)

onMounted(() => {
  void player.refreshPlaylist()
})

async function addById(position?: number) {
  const id = Number(idInput.value)
  if (!Number.isInteger(id) || id <= 0) {
    ui.push('请输入正整数编号', 'error')
    return
  }
  await player.addToPlaylist(id, position)
  idInput.value = ''
}

async function insertAt() {
  const position = Number(positionInput.value)
  if (!Number.isInteger(position) || position < 0) {
    ui.push('位置必须是不小于 0 的整数', 'error')
    return
  }
  await addById(position)
}

async function search() {
  const text = keyword.value.trim()
  if (!text) {
    candidates.value = []
    return
  }
  searching.value = true
  try {
    const result = await api.songs({ keyword: text, limit: 8, sort: 'id' })
    candidates.value = result.items
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '搜索失败', 'error')
  } finally {
    searching.value = false
  }
}

function totalDuration(songs: Song[]): string {
  const seconds = songs.reduce((sum, song) => sum + song.durationSec, 0)
  const minutes = Math.floor(seconds / 60)
  if (minutes < 60) {
    return `${minutes} 分 ${seconds % 60} 秒`
  }
  return `${Math.floor(minutes / 60)} 时 ${minutes % 60} 分`
}
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>播放列表</h1>
        <p>
          双向链表维护的播放队列：头尾追加与已知节点删除都是 O(1)，同一首歌允许重复加入。
          每个节点只借用歌曲指针，不复制数据。
        </p>
      </div>
      <div class="head-actions">
        <button class="btn" :disabled="player.busy || player.playlist.length === 0" @click="player.playAll(player.playlist)">
          <AppIcon name="play" :size="14" />
          全部播放
        </button>
        <button
          class="btn danger"
          :disabled="player.busy || player.playlist.length === 0"
          @click="player.clearPlaylist()"
        >
          <AppIcon name="trash" :size="14" />
          清空
        </button>
      </div>
    </div>

    <div class="playlist-grid">
      <PanelBox title="队列内容" :hint="`${player.playlist.length} 首 · ${totalDuration(player.playlist)}`">
        <div v-if="player.playlist.length" class="queue">
          <div v-for="(song, index) in player.playlist" :key="`${song.id}-${index}`" class="queue-item">
            <span class="queue-index mono">{{ index + 1 }}</span>
            <div class="queue-main">
              <span class="queue-title">{{ song.title }}</span>
              <span class="queue-sub">
                {{ song.artist }} · {{ formatDate(song.releaseDate) }} ·
                {{ formatDuration(song.durationSec) }}
              </span>
            </div>
            <span class="queue-id mono">#{{ song.id }}</span>
            <div class="queue-actions">
              <button class="btn icon small" title="播放" @click="player.play(song.id)">
                <AppIcon name="play" :size="13" />
              </button>
              <button
                class="btn icon small"
                title="从列表移除"
                @click="player.removeFromPlaylist(song.id)"
              >
                <AppIcon name="trash" :size="13" />
              </button>
            </div>
          </div>
        </div>
        <div v-else class="empty">
          <strong>播放列表还是空的</strong>
          <span>在右侧按编号添加，或从曲库/榜单点「+」加入</span>
        </div>
      </PanelBox>

      <div class="side-stack">
        <PanelBox title="按编号加入" hint="append / insert">
          <div class="stack-form">
            <div class="field">
              <label>歌曲编号</label>
              <input
                v-model="idInput"
                class="input mono"
                placeholder="例如 12122"
                @keyup.enter="addById()"
              />
            </div>
            <button class="btn primary" :disabled="player.busy" @click="addById()">
              <AppIcon name="plus" :size="14" />
              追加到末尾
            </button>
            <div class="insert-row">
              <div class="field">
                <label>插入位置（0 起）</label>
                <input v-model="positionInput" class="input mono" />
              </div>
              <button class="btn" :disabled="player.busy" @click="insertAt">
                插入
              </button>
            </div>
          </div>
        </PanelBox>

        <PanelBox title="搜索并加入" hint="线性关键词过滤">
          <div class="search-row">
            <input
              v-model="keyword"
              class="input"
              placeholder="歌名或歌手关键词"
              @keyup.enter="search"
            />
            <button class="btn" :disabled="searching" @click="search">搜索</button>
          </div>
          <div v-if="candidates.length" class="candidates">
            <div v-for="song in candidates" :key="song.id" class="candidate">
              <div class="candidate-main">
                <span class="candidate-title">{{ song.title }}</span>
                <span class="candidate-sub mono">#{{ song.id }} · {{ formatDuration(song.durationSec) }}</span>
              </div>
              <button class="btn small" @click="player.addToPlaylist(song.id)">加入</button>
            </div>
          </div>
          <div v-else class="muted small-note">输入关键词检索，最多返回 8 条结果。</div>
        </PanelBox>
      </div>
    </div>
  </div>
</template>

<style scoped>
.playlist-grid {
  display: grid;
  grid-template-columns: minmax(0, 1fr) 320px;
  gap: 16px;
  align-items: start;
}

.side-stack {
  display: flex;
  flex-direction: column;
  gap: 16px;
}

.queue {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.queue-item {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 9px 10px;
  border-radius: 10px;
  transition: background 0.16s ease;
}

.queue-item:hover {
  background: rgba(255, 255, 255, 0.035);
}

.queue-index {
  width: 26px;
  flex: none;
  font-size: 11.5px;
  color: var(--muted);
  text-align: right;
}

.queue-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
}

.queue-title {
  font-size: 13.5px;
  font-weight: 550;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.queue-sub {
  font-size: 11.5px;
  color: var(--muted);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.queue-id {
  font-size: 11.5px;
  color: var(--muted);
}

.queue-actions {
  display: flex;
  gap: 6px;
  opacity: 0;
  transition: opacity 0.16s ease;
}

.queue-item:hover .queue-actions {
  opacity: 1;
}

.stack-form {
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.insert-row {
  display: flex;
  gap: 8px;
  align-items: flex-end;
}

.insert-row .field {
  flex: 1;
}

.search-row {
  display: flex;
  gap: 8px;
}

.search-row .input {
  flex: 1;
}

.candidates {
  display: flex;
  flex-direction: column;
  gap: 2px;
  margin-top: 12px;
}

.candidate {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 7px 8px;
  border-radius: 9px;
}

.candidate:hover {
  background: rgba(255, 255, 255, 0.035);
}

.candidate-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
}

.candidate-title {
  font-size: 12.5px;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.candidate-sub {
  font-size: 11px;
  color: var(--muted);
}

.small-note {
  margin-top: 10px;
  font-size: 11.5px;
}

@media (max-width: 1180px) {
  .playlist-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}
</style>
