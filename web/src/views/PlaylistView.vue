<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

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

const totalMinutes = computed(() => {
  const seconds = player.playlist.reduce((sum, song) => sum + song.durationSec, 0)
  return `${Math.floor(seconds / 60)} 分 ${seconds % 60} 秒`
})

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
</script>

<template>
  <div class="page">
    <div class="split">
      <PanelBox :hint="`${player.playlist.length} 首 · ${totalMinutes}`">
        <template #actions>
          <button
            class="btn small"
            :disabled="player.busy || player.playlist.length === 0"
            @click="player.playAll(player.playlist)"
          >
            全部播放
          </button>
          <button
            class="btn small danger"
            :disabled="player.busy || player.playlist.length === 0"
            @click="player.clearPlaylist()"
          >
            清空
          </button>
        </template>

        <div class="table-wrap">
          <table class="table">
            <thead>
              <tr>
                <th class="col-rank">#</th>
                <th>歌曲</th>
                <th class="right">时长</th>
                <th class="right">编号</th>
                <th class="col-actions"></th>
              </tr>
            </thead>
            <tbody>
              <tr v-for="(song, index) in player.playlist" :key="`${song.id}-${index}`">
                <td class="col-rank mono">{{ index + 1 }}</td>
                <td>
                  <span class="cell-title">{{ song.title }}</span>
                  <span class="cell-sub">{{ song.artist }} · {{ formatDate(song.releaseDate) }}</span>
                </td>
                <td class="right mono">{{ formatDuration(song.durationSec) }}</td>
                <td class="right mono dim">{{ song.id }}</td>
                <td class="col-actions">
                  <div class="row-actions">
                    <button class="btn icon small" title="播放" @click="player.play(song.id)">
                      <AppIcon name="play" :size="13" />
                    </button>
                    <button
                      class="btn icon small"
                      title="移除"
                      @click="player.removeFromPlaylist(song.id)"
                    >
                      <AppIcon name="trash" :size="13" />
                    </button>
                  </div>
                </td>
              </tr>
              <tr v-if="player.playlist.length === 0">
                <td colspan="5"><div class="empty">播放列表为空</div></td>
              </tr>
            </tbody>
          </table>
        </div>
      </PanelBox>

      <div class="stack-col">
        <PanelBox title="按编号添加">
          <div class="form">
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
              <AppIcon name="plus" :size="13" />
              追加到末尾
            </button>
            <div class="insert">
              <div class="field">
                <label>位置（0 起）</label>
                <input v-model="positionInput" class="input mono" />
              </div>
              <button class="btn" :disabled="player.busy" @click="insertAt">插入</button>
            </div>
          </div>
        </PanelBox>

        <PanelBox title="搜索添加">
          <div class="search">
            <input
              v-model="keyword"
              class="input"
              placeholder="歌名或歌手"
              @keyup.enter="search"
            />
            <button class="btn" :disabled="searching" @click="search">搜索</button>
          </div>
          <div v-if="candidates.length" class="candidates">
            <div v-for="song in candidates" :key="song.id" class="candidate">
              <div class="candidate-main">
                <span class="cell-title">{{ song.title }}</span>
                <span class="cell-sub">{{ song.artist }} · {{ formatDuration(song.durationSec) }}</span>
              </div>
              <button class="btn small" @click="player.addToPlaylist(song.id)">加入</button>
            </div>
          </div>
        </PanelBox>
      </div>
    </div>
  </div>
</template>

<style scoped>
.col-rank {
  width: 50px;
  color: var(--muted);
}

.col-actions {
  width: 84px;
}

.form {
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.insert {
  display: flex;
  gap: 8px;
  align-items: flex-end;
}

.insert .field {
  flex: 1;
}

.search {
  display: flex;
  gap: 8px;
}

.search .input {
  flex: 1;
}

.candidates {
  display: flex;
  flex-direction: column;
  gap: 2px;
  margin-top: 10px;
}

.candidate {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 6px 4px;
  border-bottom: 1px solid #f1f2f4;
}

.candidate:last-child {
  border-bottom: none;
}

.candidate-main {
  flex: 1;
  min-width: 0;
}
</style>
