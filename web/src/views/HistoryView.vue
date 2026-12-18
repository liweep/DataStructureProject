<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api } from '@/api/client'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import CoverArt from '@/components/ui/CoverArt.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import TrackRow from '@/components/ui/TrackRow.vue'
import { useSongActions } from '@/composables/useSongActions'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatNumber } from '@/utils/format'

const ui = useUiStore()
const { player, play } = useSongActions()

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
  } catch {
    ui.push('播放失败', 'error')
  }
}
</script>

<template>
  <div class="page">
    <PanelBox title="当前播放" :hint="`栈深 ${formatNumber(player.history.length)}`">
      <template #actions>
        <button class="btn small" :disabled="player.busy" @click="randomPlay">
          <AppIcon name="shuffle" :size="12" />
          随机一首
        </button>
        <button
          class="btn small danger"
          :disabled="player.busy || player.history.length === 0"
          @click="player.back()"
        >
          <AppIcon name="back" :size="12" />
          回退
        </button>
      </template>

      <div v-if="current" class="now">
        <div class="now-main">
          <CoverArt :title="current.title" :artist="current.artist" :size="56" :rounded="false" />
          <div class="now-info">
            <span class="detail-title">{{ current.title }}</span>
            <span class="detail-meta">
              <span>{{ current.artist }}</span>
              <span class="mono">{{ formatDate(current.releaseDate) }}</span>
              <span class="mono">{{ formatDuration(current.durationSec) }}</span>
              <span class="mono">#{{ current.id }}</span>
            </span>
          </div>
        </div>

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
            class="btn"
            :disabled="player.busy"
            @click="player.addToPlaylist(current.id)"
          >
            <AppIcon name="plus" :size="13" />
            加入播放列表
          </button>
        </div>
      </div>

      <div v-else class="empty">
        <span>{{ stack.length > 0 ? '当前没有在播放，可以继续播放栈顶歌曲' : '还没有播放记录' }}</span>
        <div class="play-input" style="margin-top: 12px">
          <input
            v-model="idInput"
            class="input mono"
            placeholder="歌曲编号"
            @keyup.enter="playById"
          />
          <button class="btn primary" :disabled="player.busy" @click="playById">播放</button>
          <button v-if="stack.length > 0" class="btn" :disabled="player.busy" @click="play(stack[0])">
            继续栈顶
          </button>
        </div>
      </div>
    </PanelBox>

    <PanelBox title="播放轨迹" :hint="`${formatNumber(player.history.length)} 层 · 栈顶在上`">
      <template #actions>
        <button
          class="btn small danger"
          :disabled="player.busy || player.history.length === 0"
          @click="player.backAll()"
        >
          全部回退
        </button>
      </template>

      <div v-if="stack.length > 0" class="track-list">
        <TrackRow
          v-for="(song, index) in stack"
          :key="`${song.id}-${index}`"
          :song="song"
          :index="index"
          show-index
          :show-actions="false"
          @play="play"
        >
          <template #trailing>
            <span v-if="index === 0" class="tag blue tiny">栈顶</span>
            <button class="btn icon small" title="播放" @click.stop="play(song)">
              <AppIcon name="play" :size="13" />
            </button>
          </template>
        </TrackRow>
      </div>
      <EmptyState v-else title="栈是空的" hint="播放任意歌曲后会压入栈中" icon="history" />
    </PanelBox>
  </div>
</template>

<style scoped>
.now {
  display: flex;
  flex-direction: column;
  gap: 14px;
}

.now-main {
  display: flex;
  align-items: center;
  gap: 14px;
  min-width: 0;
}

.now-info {
  display: flex;
  flex-direction: column;
  gap: 4px;
  min-width: 0;
}

.now-actions {
  display: flex;
  align-items: center;
  gap: 10px;
  flex-wrap: wrap;
}

.play-input {
  display: flex;
  gap: 8px;
}

.play-input .input {
  width: 150px;
}
</style>
