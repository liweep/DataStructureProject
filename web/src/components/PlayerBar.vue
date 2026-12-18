<script setup lang="ts">
import { computed } from 'vue'
import { RouterLink } from 'vue-router'

import AppIcon from './AppIcon.vue'
import { usePlayerStore } from '@/stores/player'
import { qqSearchUrl } from '@/utils/format'

const player = usePlayerStore()

const qqUrl = computed(() =>
  player.current ? qqSearchUrl(player.current.title, player.current.artist) : '#'
)

function clock(seconds: number): string {
  const total = Math.max(0, Math.floor(seconds))
  return `${Math.floor(total / 60)}:${String(total % 60).padStart(2, '0')}`
}

const timeText = computed(() => clock(player.elapsed))
const totalText = computed(() => clock(player.duration))

const seekStyle = computed(() => ({
  background: `linear-gradient(to right, var(--primary) ${player.progress}%, #e9ecf1 ${player.progress}%)`
}))

function onSeek(event: Event) {
  const value = Number((event.target as HTMLInputElement).value)
  player.seek(value)
}
</script>

<template>
  <div v-if="player.current" class="player-bar">
    <div class="now">
      <span class="now-title">{{ player.current.title }}</span>
      <span class="now-artist">{{ player.current.artist }}</span>
    </div>

    <div class="controls">
      <button class="ctrl" title="上一首" @click="player.prev()">
        <AppIcon name="back" :size="15" />
      </button>
      <button class="ctrl play" :title="player.playing ? '暂停' : '播放'" @click="player.toggle()">
        <AppIcon :name="player.playing ? 'pause' : 'play'" :size="15" />
      </button>
      <button class="ctrl" title="下一首" @click="player.next()">
        <AppIcon name="arrow" :size="15" />
      </button>
    </div>

    <div class="progress">
      <span class="time mono">{{ timeText }}</span>
      <input
        class="seek"
        type="range"
        min="0"
        :max="player.duration"
        step="0.25"
        :value="player.elapsed"
        :style="seekStyle"
        aria-label="播放进度"
        @input="onSeek"
      />
      <span class="time mono">{{ totalText }}</span>
    </div>

    <div class="bar-actions">
      <a
        class="btn small"
        :href="qqUrl"
        target="_blank"
        rel="noreferrer"
        title="在 QQ 音乐中搜索并播放"
      >
        QQ音乐
      </a>
      <RouterLink to="/playlist" class="btn small ghost">队列 {{ player.playlist.length }}</RouterLink>
      <button class="ctrl" title="关闭播放器" @click="player.reset()">
        <AppIcon name="close" :size="14" />
      </button>
    </div>
  </div>
</template>

<style scoped>
.player-bar {
  position: fixed;
  left: var(--sidebar-width);
  right: 0;
  bottom: 0;
  z-index: 60;
  display: flex;
  align-items: center;
  gap: 18px;
  padding: 10px 24px;
  background: var(--surface);
  border-top: 1px solid var(--line);
  box-shadow: 0 -4px 16px rgba(16, 24, 40, 0.06);
}

.now {
  display: flex;
  flex-direction: column;
  min-width: 0;
  width: 200px;
}

.now-title {
  font-size: 13.5px;
  font-weight: 600;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.now-artist {
  font-size: 11.5px;
  color: var(--muted);
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.controls {
  display: flex;
  align-items: center;
  gap: 6px;
}

.ctrl {
  display: grid;
  place-items: center;
  width: 30px;
  height: 30px;
  border-radius: 50%;
  border: 1px solid transparent;
  background: transparent;
  color: var(--text-2);
  cursor: pointer;
}

.ctrl:hover {
  background: var(--surface-2);
  color: var(--text);
}

.ctrl.play {
  width: 34px;
  height: 34px;
  background: var(--primary);
  color: #fff;
}

.ctrl.play:hover {
  background: var(--primary-hover);
  color: #fff;
}

.progress {
  flex: 1;
  min-width: 120px;
  display: flex;
  align-items: center;
  gap: 10px;
}

.time {
  font-size: 11.5px;
  color: var(--muted);
  width: 40px;
  text-align: center;
}

.seek {
  flex: 1;
  height: 4px;
  appearance: none;
  background: #e9ecf1;
  border-radius: 999px;
  outline: none;
  cursor: pointer;
}

.seek::-webkit-slider-thumb {
  appearance: none;
  width: 12px;
  height: 12px;
  border-radius: 50%;
  background: var(--primary);
  border: 2px solid #fff;
  box-shadow: 0 1px 3px rgba(16, 24, 40, 0.25);
}

.seek::-moz-range-thumb {
  width: 12px;
  height: 12px;
  border-radius: 50%;
  background: var(--primary);
  border: 2px solid #fff;
}

.bar-actions {
  display: flex;
  align-items: center;
  gap: 8px;
}

@media (max-width: 860px) {
  .player-bar {
    left: 0;
    flex-wrap: wrap;
    gap: 8px 12px;
    padding: 8px 12px;
  }

  .now {
    width: auto;
    flex: 1;
  }

  .progress {
    order: 4;
    flex-basis: 100%;
  }

  .bar-actions {
    margin-left: auto;
  }
}
</style>
