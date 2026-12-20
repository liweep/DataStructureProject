<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api } from '@/api/client'
import type { Song } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import TrackRow from '@/components/ui/TrackRow.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useUiStore } from '@/stores/ui'
import { formatDuration, formatNumber } from '@/utils/format'

const ui = useUiStore()
const { player, play, add, playAll } = useSongActions()
const { loading: searching, run } = useAsyncTask('搜索失败')

const idInput = ref('')
const positionInput = ref('0')
const keyword = ref('')
const candidates = ref<Song[]>([])

const totalSeconds = computed(() =>
  player.playlist.reduce((sum, song) => sum + song.durationSec, 0)
)

const summary = computed(
  () => `${formatNumber(player.playlist.length)} 首 · 约 ${formatDuration(totalSeconds.value)}`
)

onMounted(() => {
  void player.refreshPlaylist()
})

async function addById(position?: number) {
  const id = Number(idInput.value)

  if (!Number.isInteger(id) || id <= 0) {
    ui.push('请输入正整数编号', 'error')
    return
  }
  await player.addToPlaylist(id, position)
  idInput.value = ''
}

async function insertAt() {
  const position = Number(positionInput.value)

  if (!Number.isInteger(position) || position < 0) {
    ui.push('位置必须是不小于 0 的整数', 'error')
    return
  }
  await addById(position)
}

async function search() {
  const text = keyword.value.trim()

  if (!text) {
    candidates.value = []
    return
  }
  const result = await run(() => api.songs({ keyword: text, limit: 8, sort: 'id' }))

  candidates.value = result?.items ?? []
}
</script>

<template>
  <div class="page">
    <div class="split">
      <PanelBox :hint="summary">
        <template #actions>
          <button
            class="btn small"
            :disabled="player.busy || player.playlist.length === 0"
            @click="playAll(player.playlist)"
          >
            <AppIcon name="play" :size="12" />
            全部播放
          </button>
          <button
            class="btn small danger"
            :disabled="player.busy || player.playlist.length === 0"
            @click="player.clearPlaylist()"
          >
            清空
          </button>
        </template>

        <div v-if="player.playlist.length > 0" class="track-list">
          <TrackRow
            v-for="(song, index) in player.playlist"
            :key="`${song.id}-${index}`"
            :song="song"
            :index="index"
            show-index
            :show-actions="false"
            @play="play"
          >
            <template #trailing>
              <button class="btn icon small" title="移除" @click.stop="player.removeFromPlaylist(song.id)">
                <AppIcon name="trash" :size="13" />
              </button>
            </template>
          </TrackRow>
        </div>
        <EmptyState
          v-else
          title="播放列表还是空的"
          hint="在曲库点「+」，或用右侧的编号 / 搜索添加"
          icon="queue"
        />
      </PanelBox>

      <div class="stack-col">
        <PanelBox title="按编号添加">
          <div class="form">
            <div class="field">
              <label>歌曲编号</label>
              <input
                v-model="idInput"
                class="input mono"
                placeholder="例如 12122"
                @keyup.enter="addById()"
              />
            </div>
            <button class="btn primary" :disabled="player.busy" @click="addById()">
              <AppIcon name="plus" :size="13" />
              追加到末尾
            </button>
            <div class="insert">
              <div class="field">
                <label>位置（0 起）</label>
                <input v-model="positionInput" class="input mono" />
              </div>
              <button class="btn" :disabled="player.busy" @click="insertAt">插入</button>
            </div>
          </div>
        </PanelBox>

        <PanelBox title="搜索添加">
          <div class="search">
            <input v-model="keyword" class="input" placeholder="歌名或歌手" @keyup.enter="search" />
            <button class="btn" :disabled="searching" @click="search">搜索</button>
          </div>
          <div v-if="candidates.length" class="candidates">
            <div v-for="song in candidates" :key="song.id" class="candidate">
              <div class="candidate-main">
                <span class="track-title">{{ song.title }}</span>
                <span class="track-artist">{{ song.artist }} · {{ formatDuration(song.durationSec) }}</span>
              </div>
              <button class="btn small" @click="add(song)">加入</button>
            </div>
          </div>
          <EmptyState
            v-else-if="!searching"
            title="搜索后可直接加入"
            hint="最多返回 8 条匹配"
            icon="search"
          />
        </PanelBox>
      </div>
    </div>
  </div>
</template>

<style scoped>
.form {
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.insert {
  display: flex;
  gap: 8px;
  align-items: flex-end;
}

.insert .field {
  flex: 1;
}

.search {
  display: flex;
  gap: 8px;
}

.search .input {
  flex: 1;
}

.candidates {
  display: flex;
  flex-direction: column;
  gap: 2px;
  margin-top: 10px;
}

.candidate {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 6px 4px;
  border-bottom: 1px solid #f3f4f6;
}

.candidate:last-child {
  border-bottom: none;
}

.candidate-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
}
</style>
