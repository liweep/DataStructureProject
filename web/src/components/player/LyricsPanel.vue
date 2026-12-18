<script setup lang="ts">
import type { LyricLine } from '@/utils/lrc'

defineProps<{
  lines: LyricLine[]
  activeIndex: number
  loading: boolean
  status: 'idle' | 'ok' | 'none'
  title: string
  artist: string
  timed: boolean
}>()
</script>

<template>
  <div class="lyrics">
    <div v-if="loading" class="lyrics-hint">歌词加载中…</div>

    <div v-else-if="status === 'none' || lines.length === 0" class="lyrics-hint">
      <strong>暂无歌词</strong>
      <span class="muted">{{ title }} · {{ artist }}</span>
      <span class="muted">可在 QQ 音乐查看完整歌词</span>
    </div>

    <div v-else-if="timed" class="lyrics-viewport">
      <div
        class="lyrics-track"
        :style="{ transform: `translateY(${-Math.max(0, activeIndex) * 34}px)` }"
      >
        <p
          v-for="(line, index) in lines"
          :key="`${line.time}-${index}`"
          class="lyrics-line"
          :class="{ active: index === activeIndex }"
        >
          {{ line.text }}
        </p>
      </div>
    </div>

    <div v-else class="lyrics-plain">
      <p v-for="(line, index) in lines" :key="index" class="lyrics-line">{{ line.text }}</p>
    </div>
  </div>
</template>
