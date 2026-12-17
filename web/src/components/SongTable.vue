<script setup lang="ts">
import { formatDate, formatDuration } from '@/utils/format'
import type { Song } from '@/api/types'
import AppIcon from './AppIcon.vue'

withDefaults(
  defineProps<{
    songs: Song[]
    showIndex?: boolean
    activeId?: number | null
    compact?: boolean
    emptyText?: string
  }>(),
  { showIndex: false, activeId: null, compact: false, emptyText: '暂无数据' }
)

const emit = defineEmits<{
  (event: 'select', song: Song): void
  (event: 'play', song: Song): void
  (event: 'add', song: Song): void
}>()
</script>

<template>
  <div class="table-wrap">
    <table class="table">
      <thead>
        <tr>
          <th v-if="showIndex" class="index-col">#</th>
          <th>歌曲</th>
          <th class="hide-sm">歌手</th>
          <th class="right hide-sm">发行日期</th>
          <th class="right">时长</th>
          <th class="right id-col">编号</th>
          <th class="actions-col"></th>
        </tr>
      </thead>
      <tbody>
        <tr
          v-for="(song, index) in songs"
          :key="`${song.id}-${index}`"
          :class="{ active: activeId === song.id }"
          @click="emit('select', song)"
        >
          <td v-if="showIndex" class="index-col mono">{{ index + 1 }}</td>
          <td>
            <span class="cell-title">{{ song.title }}</span>
            <span v-if="compact" class="cell-sub">{{ song.artist }}</span>
          </td>
          <td class="hide-sm dim">{{ song.artist }}</td>
          <td class="right hide-sm mono dim">{{ formatDate(song.releaseDate) }}</td>
          <td class="right mono">{{ formatDuration(song.durationSec) }}</td>
          <td class="right mono id-col">{{ song.id }}</td>
          <td class="actions-col">
            <div class="row-actions">
              <button
                class="btn icon small"
                title="加入播放列表"
                @click.stop="emit('add', song)"
              >
                <AppIcon name="plus" :size="13" />
              </button>
              <button class="btn icon small" title="播放" @click.stop="emit('play', song)">
                <AppIcon name="play" :size="13" />
              </button>
            </div>
          </td>
        </tr>
        <tr v-if="songs.length === 0">
          <td :colspan="showIndex ? 7 : 6">
            <div class="empty">
              <strong>{{ emptyText }}</strong>
              <span>调整筛选条件或换一个关键词试试</span>
            </div>
          </td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped>
.index-col {
  width: 52px;
  color: var(--muted);
}

.id-col {
  width: 86px;
  color: var(--muted);
}

.actions-col {
  width: 92px;
}

.row-actions {
  display: flex;
  gap: 6px;
  justify-content: flex-end;
  opacity: 0;
  transition: opacity 0.16s ease;
}

tr:hover .row-actions {
  opacity: 1;
}

.table tbody tr {
  cursor: pointer;
}

@media (max-width: 860px) {
  .hide-sm {
    display: none;
  }
}
</style>
