<script setup lang="ts">
import { ref } from 'vue'
import { RouterLink } from 'vue-router'

import { api } from '@/api/client'
import type { SongDetail } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import CoverArt from '@/components/ui/CoverArt.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatMs } from '@/utils/format'

const ui = useUiStore()
const { play, add } = useSongActions()
const { loading, run } = useAsyncTask('未找到')

const key = ref<'release_date' | 'duration'>('release_date')
const value = ref('19911201')
const id = ref('1')
const result = ref<SongDetail | null>(null)
const message = ref('')

async function search() {
  const fieldValue = Number(value.value)
  const songId = Number(id.value)

  if (!Number.isFinite(fieldValue) || !Number.isFinite(songId) || fieldValue <= 0 || songId <= 0) {
    ui.push('字段值与编号必须是正整数', 'error')
    return
  }

  result.value = null
  message.value = ''
  const data = await run(() => api.avlFind(key.value, fieldValue, songId))

  if (data) {
    result.value = data
  } else {
    message.value = '该字段值与编号的组合不存在'
  }
}

/* 接口抛错时 run 已经把文案转成 toast，这里只补一条页内提示 */
/* 接口抛错时 run 已经把文案转成 toast，这里只补一条页内提示 */
</script>

<template>
  <div class="search-panel">
    <div class="toolbar">
      <div class="field">
        <label>字段</label>
        <select v-model="key" class="select">
          <option value="release_date">发行日期</option>
          <option value="duration">时长</option>
        </select>
      </div>
      <div class="field">
        <label>字段值</label>
        <input v-model="value" class="input mono" />
      </div>
      <div class="field">
        <label>编号</label>
        <input v-model="id" class="input mono" />
      </div>
      <button class="btn primary" :disabled="loading" @click="search">
        <AppIcon name="search" :size="14" />
        查找
      </button>
    </div>

    <div v-if="result" class="exact-card">
      <CoverArt :title="result.song.title" :artist="result.song.artist" :size="64" :rounded="false" />
      <div class="exact-main">
        <span class="detail-title">{{ result.song.title }}</span>
        <div class="detail-meta">
          <span>{{ result.song.artist }}</span>
          <span class="mono">{{ formatDate(result.song.releaseDate) }}</span>
          <span class="mono">{{ formatDuration(result.song.durationSec) }}</span>
          <span class="mono">#{{ result.song.id }}</span>
        </div>
        <div class="detail-actions">
          <span class="tag blue">{{ formatMs(result.tookMs) }}</span>
          <button class="btn small primary" @click="play(result.song)">
            <AppIcon name="play" :size="12" />
            播放
          </button>
          <button class="btn small" @click="add(result.song)">
            <AppIcon name="plus" :size="12" />
            加入列表
          </button>
          <RouterLink to="/now-playing" class="btn small ghost">播放页</RouterLink>
        </div>
      </div>
    </div>

    <div v-else-if="message" class="exact-miss">{{ message }}</div>
    <EmptyState
      v-else-if="!loading"
      title="输入字段值与编号后查找"
      hint="AVL 以（字段值, 编号）为复合键，O(log n)"
      icon="search"
    />
  </div>
</template>

<style scoped>
.exact-card {
  display: flex;
  gap: 14px;
  align-items: center;
  margin-top: 16px;
  padding: 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  background: var(--surface-2);
}

.exact-main {
  display: flex;
  flex-direction: column;
  gap: 6px;
  min-width: 0;
}

.exact-miss {
  margin-top: 16px;
  font-size: 12.5px;
  color: var(--danger);
}
</style>
