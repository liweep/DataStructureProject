<script setup lang="ts">
import { computed, watch } from 'vue'
import { RouterLink, useRouter } from 'vue-router'

import AppIcon from '@/components/AppIcon.vue'
import LyricsPanel from '@/components/player/LyricsPanel.vue'
import VinylDisc from '@/components/player/VinylDisc.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import { coverUrl } from '@/composables/useCover'
import { useLyrics } from '@/composables/useLyrics'
import { usePlayerStore } from '@/stores/player'
import { qqSearchUrl } from '@/utils/format'
import { gradientOf } from '@/utils/palette'

const player = usePlayerStore()
const router = useRouter()
const { lines, timed, activeIndex, loading, status, load } = useLyrics()

const cover = computed(() =>
  player.current ? coverUrl(player.current.title, player.current.artist) : ''
)
const palette = computed(() =>
  player.current ? gradientOf(player.current.title + player.current.artist) : 'var(--primary)'
)
const qqUrl = computed(() =>
  player.current ? qqSearchUrl(player.current.title, player.current.artist) : '#'
)

function clock(seconds: number): string {
  const total = Math.max(0, Math.floor(seconds))

  return `${Math.floor(total / 60)}:${String(total % 60).padStart(2, '0')}`
}

const seekStyle = computed(() => ({
  background: `linear-gradient(90deg, var(--primary) 0%, var(--accent) ${player.progress}%, rgba(18, 21, 26, 0.14) ${player.progress}%)`
}))

function onSeek(event: Event) {
  player.seek(Number((event.target as HTMLInputElement).value))
}

watch(
  () => player.current?.id,
  () => {
    if (player.current) {
      void load(player.current.title, player.current.artist)
    }
  },
  { immediate: true }
)
</script>

<template>
  <div class="np" :style="{ background: palette }">
    <div class="np-backdrop" :style="{ backgroundImage: cover ? `url(${cover})` : 'none' }" />

    <header class="np-head">
      <button class="np-icon" title="返回" @click="router.back()">
        <AppIcon name="chevron-down" :size="18" />
      </button>
      <span class="np-head-title">正在播放</span>
      <a class="np-icon" :href="qqUrl" target="_blank" rel="noreferrer" title="在 QQ 音乐打开">
        <AppIcon name="arrow" :size="16" />
      </a>
    </header>

    <div v-if="player.current" class="np-body">
      <div class="np-left">
        <VinylDisc
          :title="player.current.title"
          :artist="player.current.artist"
          :cover="cover"
          :playing="player.playing"
        />
      </div>

      <div class="np-right">
        <div class="np-song">
          <h2>{{ player.current.title }}</h2>
          <span class="np-artist">{{ player.current.artist }}</span>
        </div>
        <LyricsPanel
          :lines="lines"
          :active-index="activeIndex"
          :loading="loading"
          :status="status"
          :title="player.current.title"
          :artist="player.current.artist"
          :timed="timed"
        />
      </div>
    </div>

    <EmptyState
      v-else
      title="还没有在播放的歌曲"
      hint="先去曲库挑一首，再回到这里看黑胶与歌词"
      icon="disc"
    />

    <footer class="np-foot">
      <div class="np-progress">
        <span class="np-time mono">{{ clock(player.elapsed) }}</span>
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
        <span class="np-time mono">{{ clock(player.duration) }}</span>
      </div>

      <div class="np-controls">
        <button class="np-ctrl" title="上一首" @click="player.prev()">
          <AppIcon name="back" :size="18" />
        </button>
        <button
          class="np-ctrl primary"
          :title="player.playing ? '暂停' : '播放'"
          @click="player.toggle()"
        >
          <AppIcon :name="player.playing ? 'pause' : 'play'" :size="22" />
        </button>
        <button class="np-ctrl" title="下一首" @click="player.next()">
          <AppIcon name="arrow" :size="18" />
        </button>
        <RouterLink to="/playlist" class="np-ctrl" title="播放队列">
          <AppIcon name="list" :size="18" />
        </RouterLink>
      </div>
    </footer>
  </div>
</template>
