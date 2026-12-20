<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatNumber } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

const idInput = ref('')
const stack = computed(() => [...player.history].reverse())
const current = computed(() => player.current)

onMounted(() => {
  void player.refreshHistory()
})

async function playById() {
  const id = Number(idInput.value)
  if (!Number.isInteger(id) || id <= 0) {
    ui.push('请输入正整数编号', 'error')
    return
  }
  await player.play(id)
  idInput.value = ''
}

async function randomPlay() {
  try {
    const result = await api.songs({ limit: 1, offset: Math.floor(Math.random() * 500) })
    const song = result.items[0]
    if (song) {
      await player.play(song.id)
    }
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '播放失败', 'error')
  }
}
</script>

<template>
  <div class="page">
    <PanelBox title="当前播放" :hint="`栈深 ${formatNumber(player.history.length)}`">
      <template #actions>
        <button class="btn small" :disabled="player.busy" @click="randomPlay">随机播放</button>
        <button
          class="btn small danger"
          :disabled="player.busy || player.history.length === 0"
          @click="player.back()"
        >
          <AppIcon name="back" :size="12" />
          回退
        </button>
      </template>

      <div class="now">
        <div v-if="current" class="now-main">
          <strong class="now-title">{{ current.title }}</strong>
          <span class="now-meta">
            {{ current.artist }} · {{ formatDate(current.releaseDate) }} ·
            {{ formatDuration(current.durationSec) }} · #{{ current.id }}
          </span>
        </div>
        <div v-else class="muted">没有播放记录</div>

        <div class="now-actions">
          <div class="play-input">
            <input
              v-model="idInput"
              class="input mono"
              placeholder="歌曲编号"
              @keyup.enter="playById"
            />
            <button class="btn primary" :disabled="player.busy" @click="playById">播放</button>
          </div>
          <button
            v-if="current"
            class="btn"
            :disabled="player.busy"
            @click="player.addToPlaylist(current.id)"
          >
            <AppIcon name="plus" :size="13" />
            加入播放列表
          </button>
        </div>
      </div>
    </PanelBox>

    <PanelBox title="播放轨迹" :hint="`${formatNumber(player.history.length)} 层`">
      <template #actions>
        <button
          class="btn small danger"
          :disabled="player.busy || player.history.length === 0"
          @click="player.backAll()"
        >
          全部回退
        </button>
      </template>

      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th class="col-depth">层</th>
              <th>歌曲</th>
              <th class="right">时长</th>
              <th class="col-actions"></th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="(song, index) in stack" :key="`${song.id}-${index}`">
              <td class="col-depth mono">
                {{ stack.length - index }}
                <span v-if="index === 0" class="tag blue">栈顶</span>
              </td>
              <td>
                <span class="cell-title">{{ song.title }}</span>
                <span class="cell-sub">{{ song.artist }}</span>
              </td>
              <td class="right mono">{{ formatDuration(song.durationSec) }}</td>
              <td class="col-actions">
                <div class="row-actions">
                  <button class="btn small" @click="player.play(song.id)">重播</button>
                </div>
              </td>
            </tr>
            <tr v-if="stack.length === 0">
              <td colspan="4"><div class="empty">播放历史为空</div></td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.now {
  display: flex;
  align-items: center;
  gap: 20px;
  flex-wrap: wrap;
}

.now-main {
  display: flex;
  flex-direction: column;
  gap: 3px;
  min-width: 0;
}

.now-title {
  font-size: 16px;
  font-weight: 600;
}

.now-meta {
  font-size: 12.5px;
  color: var(--text-2);
}

.now-actions {
  margin-left: auto;
  display: flex;
  align-items: center;
  gap: 8px;
  flex-wrap: wrap;
}

.play-input {
  display: flex;
  gap: 8px;
}

.play-input .input {
  width: 140px;
}

.col-depth {
  width: 96px;
  color: var(--muted);
}

.col-depth .tag {
  margin-left: 6px;
}

.col-actions {
  width: 84px;
}
</style>
