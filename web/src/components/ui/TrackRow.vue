<script setup lang="ts">
import type { Song } from '@/api/types'
import { formatDuration } from '@/utils/format'
import CoverArt from './CoverArt.vue'
import AppIcon from '@/components/AppIcon.vue'

withDefaults(
  defineProps<{
    song: Song
    index?: number
    active?: boolean
    showIndex?: boolean
    showActions?: boolean
  }>(),
  { index: 0, active: false, showIndex: false, showActions: true }
)

const emit = defineEmits<{
  (event: 'play', song: Song): void
  (event: 'add', song: Song): void
  (event: 'select', song: Song): void
}>()
</script>

<template>
  <div class="track-row" :class="{ active }" @click="emit('select', song)">
    <span v-if="showIndex" class="track-index mono">{{ index + 1 }}</span>

    <button class="track-cover" type="button" title="播放" @click.stop="emit('play', song)">
      <CoverArt :title="song.title" :artist="song.artist" :size="44" />
      <span class="track-play">
        <AppIcon name="play" :size="12" />
      </span>
    </button>

    <div class="track-main">
      <span class="track-title">{{ song.title }}</span>
      <span class="track-artist">{{ song.artist }}</span>
    </div>

    <span class="track-duration mono">{{ formatDuration(song.durationSec) }}</span>

    <div v-if="showActions || $slots.trailing" class="track-actions">
      <slot name="trailing" />
      <template v-if="showActions">
        <button class="btn icon small" title="加入播放列表" @click.stop="emit('add', song)">
          <AppIcon name="plus" :size="13" />
        </button>
        <button class="btn icon small" title="播放" @click.stop="emit('play', song)">
          <AppIcon name="play" :size="13" />
        </button>
      </template>
    </div>
  </div>
</template>
