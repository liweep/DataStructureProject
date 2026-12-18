<script setup lang="ts">
import { computed } from 'vue'
import { RouterLink } from 'vue-router'

import AppIcon from './AppIcon.vue'
import CoverArt from './ui/CoverArt.vue'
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
  background: `linear-gradient(90deg, var(--primary) 0%, var(--accent) ${player.progress}%, var(--line) ${player.progress}%)`
}))

function onSeek(event: Event) {
  player.seek(Number((event.target as HTMLInputElement).value))
}
</script>

<template>
  <div v-if="player.current" class="player-bar">
    <RouterLink to="/now-playing" class="pb-track" title="打开播放页">
      <CoverArt :title="player.current.title" :artist="player.current.artist" :size="44" />
      <span class="pb-meta">
        <span class="pb-title">{{ player.current.title }}</span>
        <span class="pb-artist">{{ player.current.artist }}</span>
      </span>
      <span v-if="player.realAudio" class="tag blue tiny">在线</span>
    </RouterLink>

    <div class="pb-controls">
      <button class="ctrl" title="上一首" @click="player.prev()">
        <AppIcon name="back" :size="15" />
      </button>
      <button
        class="ctrl play"
        :title="player.playing ? '暂停' : '播放'"
        @click="player.toggle()"
      >
        <AppIcon :name="player.playing ? 'pause' : 'play'" :size="15" />
      </button>
      <button class="ctrl" title="下一首" @click="player.next()">
        <AppIcon name="arrow" :size="15" />
      </button>
    </div>

    <div class="pb-progress">
      <span class="pb-time mono">{{ timeText }}</span>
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
      <span class="pb-time mono">{{ totalText }}</span>
    </div>

    <div class="pb-actions">
      <RouterLink to="/playlist" class="pb-queue" title="播放队列">
        <AppIcon name="list" :size="15" />
        <span class="mono">{{ player.playlist.length }}</span>
      </RouterLink>
      <a class="pb-link" :href="qqUrl" target="_blank" rel="noreferrer">QQ 音乐</a>
      <button class="ctrl" title="关闭播放器" @click="player.reset()">
        <AppIcon name="close" :size="14" />
      </button>
    </div>
  </div>
</template>
