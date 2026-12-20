<script setup lang="ts">
import { formatDate, formatDuration } from '@/utils/format'
import type { Song } from '@/api/types'
import AppIcon from './AppIcon.vue'
import CoverArt from './ui/CoverArt.vue'

withDefaults(
  defineProps<{
    songs: Song[]
    showIndex?: boolean
    activeId?: number | null
    emptyText?: string
    showId?: boolean
  }>(),
  { showIndex: false, activeId: null, emptyText: '暂无数据', showId: true }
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
          <th v-if="showIndex" class="col-index">#</th>
          <th>歌曲</th>
          <th class="col-artist">歌手</th>
          <th class="right col-date">发行日期</th>
          <th class="right">时长</th>
          <th v-if="showId" class="right col-id">编号</th>
          <th class="col-actions"></th>
        </tr>
      </thead>
      <tbody>
        <tr
          v-for="(song, index) in songs"
          :key="`${song.id}-${index}`"
          :class="{ active: activeId === song.id }"
          @click="emit('select', song)"
        >
          <td v-if="showIndex" class="col-index mono">{{ index + 1 }}</td>
          <td class="cell-song">
            <CoverArt :title="song.title" :artist="song.artist" :size="34" />
            <span class="cell-title">{{ song.title }}</span>
          </td>
          <td class="dim col-artist">{{ song.artist }}</td>
          <td class="right mono dim col-date">{{ formatDate(song.releaseDate) }}</td>
          <td class="right mono">{{ formatDuration(song.durationSec) }}</td>
          <td v-if="showId" class="right mono dim col-id">{{ song.id }}</td>
          <td class="col-actions">
            <div class="row-actions">
              <button class="btn icon small" title="加入播放列表" @click.stop="emit('add', song)">
                <AppIcon name="plus" :size="13" />
              </button>
              <button class="btn icon small" title="播放" @click.stop="emit('play', song)">
                <AppIcon name="play" :size="13" />
              </button>
            </div>
          </td>
        </tr>
        <tr v-if="songs.length === 0">
          <td :colspan="showId ? 7 : 6">
            <div class="empty">{{ emptyText }}</div>
          </td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped>
.col-index {
  width: 50px;
  color: var(--muted);
}

.col-actions {
  width: 84px;
}

.cell-song {
  display: flex;
  align-items: center;
  gap: 10px;
  min-width: 0;
}

.table tbody tr {
  cursor: pointer;
}

@media (max-width: 860px) {
  .col-artist,
  .col-date,
  .col-id {
    display: none;
  }

  .col-actions {
    width: 70px;
  }

  .table td.col-actions {
    padding: 8px 6px;
  }

  .row-actions {
    gap: 4px;
  }

  .cell-song {
    max-width: 190px;
  }
}
</style>
