<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'
import { RouterLink } from 'vue-router'

import { api } from '@/api/client'
import type { Song } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import CoverArt from '@/components/ui/CoverArt.vue'
import EmptyState from '@/components/ui/EmptyState.vue'
import SectionHeader from '@/components/ui/SectionHeader.vue'
import { useAsyncTask } from '@/composables/useAsyncTask'
import { useSongActions } from '@/composables/useSongActions'
import { useLibraryStore } from '@/stores/library'
import { formatMs, formatNumber } from '@/utils/format'

const library = useLibraryStore()
const { player, play } = useSongActions()
const { loading, run } = useAsyncTask('推荐加载失败')

const recommended = ref<Song[]>([])
const shuffling = ref(false)

const meta = computed(() => library.meta)

const rows = computed(() => {
  if (!meta.value) {
    return []
  }
  const index = meta.value.indexes

  return [
    { name: '哈希表', file: 'hash_table.c', size: `${formatNumber(index.hash)} 键`, cost: '查找 O(1)' },
    {
      name: 'AVL 树',
      file: 'avl.c',
      size: `${formatNumber(index.avlDate)} / ${formatNumber(index.avlDuration)}`,
      cost: '区间 O(log n + k)'
    },
    {
      name: 'Trie 树',
      file: 'trie.c',
      size: `${formatNumber(index.trieTitleNodes)} / ${formatNumber(index.trieArtistNodes)} 节点`,
      cost: '前缀 O(m + k)'
    },
    {
      name: '二叉堆',
      file: 'heap.c',
      size: `${formatNumber(meta.value.count)} 候选`,
      cost: 'Top-N O(n log K)'
    },
    {
      name: '播放列表',
      file: 'playlist.c',
      size: `${formatNumber(index.playlist)} 首`,
      cost: '追加 / 删除 O(1)'
    },
    {
      name: '播放历史',
      file: 'history.c',
      size: `${formatNumber(index.history)} 层`,
      cost: '压栈 / 弹栈 O(1)'
    }
  ]
})

/* 数据集末尾 400 首是后来补充的流行曲目，推荐与随机播放都从这里挑 */
const POPULAR_WINDOW = 400
/* 推荐里优先展示录音室版本，现场版/伴奏排到后面 */
const ODD_TITLE = /live|现场|伴奏|remix|纯音乐|instrumental/i

/* 固定 5 批推荐：打开是第 1 批，换一批循环，第 5 批之后回到第 1 批 */
const BATCHES = 5
const BATCH_SIZE = 16
const FETCH_SIZE = 20
const batch = ref(0)

function windowSize(size: number): number {
  return Math.max(1, Math.min(POPULAR_WINDOW, library.songCount) - size + 1)
}

async function loadRecommend() {
  if (library.songCount === 0) {
    return
  }
  const offset = batch.value * FETCH_SIZE
  const result = await run(() =>
    api.songs({ offset, limit: FETCH_SIZE, sort: 'id', order: 'desc' })
  )

  if (result) {
    const studio = result.items.filter((song) => !ODD_TITLE.test(song.title))
    const others = result.items.filter((song) => ODD_TITLE.test(song.title))

    recommended.value = [...studio, ...others].slice(0, BATCH_SIZE)
  }
}

function nextBatch() {
  batch.value = (batch.value + 1) % BATCHES
  void loadRecommend()
}

/* 点推荐卡片：先把整批推荐并入播放队列，再从这首开始播 */
async function playFromRecommend(song: Song) {
  if (recommended.value.length > 0) {
    await player.addManyToPlaylist(recommended.value.map((item) => item.id))
  }
  play(song)
}

async function shufflePlay() {
  if (library.songCount === 0 || shuffling.value) {
    return
  }
  shuffling.value = true
  try {
    const offset = Math.floor(Math.random() * windowSize(1))
    const page = await api.songs({ offset, limit: 1, sort: 'id', order: 'desc' })

    if (page.items[0]) {
      play(page.items[0])
    }
  } finally {
    shuffling.value = false
  }
}

onMounted(() => {
  void loadRecommend()
})
</script>

<template>
  <div class="page">
    <section class="hero">
      <div class="hero-text">
        <h2 class="hero-title">今晚，听点什么</h2>
        <p class="hero-sub">
          六种手写数据结构支撑 {{ formatNumber(library.songCount) }} 首曲目，检索、推荐、播放全部真实可用
        </p>
        <div class="hero-actions">
          <button class="btn light" :disabled="shuffling" @click="shufflePlay">
            <AppIcon name="play" :size="13" />
            随机播放
          </button>
          <RouterLink to="/search" class="btn outline">
            <AppIcon name="search" :size="13" />
            去检索
          </RouterLink>
        </div>
      </div>

      <div class="hero-side">
        <div class="hero-metric">
          <strong>{{ formatNumber(library.songCount) }}</strong>
          <span>曲库规模</span>
        </div>
        <div class="hero-metric">
          <strong>{{ formatNumber(meta?.indexes.trieTitleNodes ?? 0) }}</strong>
          <span>Trie 节点</span>
        </div>
        <div class="hero-metric">
          <strong>{{ formatMs(meta?.loadMs) }}</strong>
          <span>索引构建</span>
        </div>
      </div>
    </section>

    <section>
      <SectionHeader
        title="为你推荐"
        :hint="`第 ${batch + 1} / ${BATCHES} 批`"
      >
        <template #actions>
          <button class="btn small ghost" :disabled="loading" @click="nextBatch">
            <AppIcon name="refresh" :size="12" />
            换一批
          </button>
          <RouterLink to="/songs" class="btn small ghost">去曲库</RouterLink>
        </template>
      </SectionHeader>

      <div v-if="loading" class="card-grid" style="margin-top: 12px">
        <div v-for="i in 4" :key="i" class="skeleton" style="aspect-ratio: 3 / 4" />
      </div>
      <div v-else-if="recommended.length > 0" class="card-grid recommend-grid" style="margin-top: 12px">
        <article
          v-for="(song, index) in recommended"
          :key="song.id"
          class="music-card"
          :style="{ animationDelay: `${index * 22}ms` }"
          @click="playFromRecommend(song)"
        >
          <div class="music-card-cover">
            <CoverArt :title="song.title" :artist="song.artist" :size="0" />
            <button class="music-card-play" title="播放" @click.stop="playFromRecommend(song)">
              <AppIcon name="play" :size="14" />
            </button>
          </div>
          <span class="music-card-title">{{ song.title }}</span>
          <span class="music-card-artist">{{ song.artist }}</span>
        </article>
      </div>
      <EmptyState v-else title="还没有推荐数据" hint="确认服务已启动并加载了数据集" icon="music" />
    </section>

    <PanelBox title="索引状态" hint="六个模块的实时规模">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th>结构</th>
              <th class="col-file">文件</th>
              <th class="right">规模</th>
              <th class="right">复杂度</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="row in rows" :key="row.name">
              <td class="cell-title">{{ row.name }}</td>
              <td class="mono dim col-file">{{ row.file }}</td>
              <td class="right mono">{{ row.size }}</td>
              <td class="right dim">{{ row.cost }}</td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>

    <PanelBox title="运行信息">
      <div class="meta-grid">
        <div>
          <span class="muted">数据集</span>
          <strong class="mono">{{ meta?.dataset ?? '—' }}</strong>
        </div>
        <div>
          <span class="muted">加载耗时</span>
          <strong class="mono">{{ formatMs(meta?.loadMs) }}</strong>
        </div>
        <div>
          <span class="muted">内存</span>
          <strong class="mono">{{ meta?.memoryMb ?? '—' }} MB</strong>
        </div>
        <div>
          <span class="muted">服务时间</span>
          <strong class="mono">{{ meta?.serverTime ?? '—' }}</strong>
        </div>
        <div>
          <span class="muted">队列 / 历史</span>
          <strong class="mono">{{ player.playlist.length }} / {{ player.history.length }}</strong>
        </div>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.recommend-grid {
  grid-template-columns: repeat(8, minmax(0, 1fr));
  gap: 10px;
}

@media (max-width: 1180px) {
  .recommend-grid {
    grid-template-columns: repeat(6, minmax(0, 1fr));
  }
}

@media (max-width: 860px) {
  .recommend-grid {
    grid-template-columns: repeat(4, minmax(0, 1fr));
  }
}

@media (max-width: 560px) {
  .recommend-grid {
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: 8px;
  }
}

.recommend-grid .music-card {
  gap: 6px;
  padding: 8px;
}

.recommend-grid .music-card-title {
  font-size: 12.5px;
}

.recommend-grid .music-card-artist {
  font-size: 11px;
}

.recommend-grid .music-card-play {
  right: 6px;
  bottom: 6px;
  width: 28px;
  height: 28px;
}

.meta-grid {
  display: grid;
  grid-template-columns: repeat(5, minmax(0, 1fr));
  gap: 16px;
}

.meta-grid div {
  display: flex;
  flex-direction: column;
  gap: 3px;
  font-size: 12.5px;
}

.meta-grid strong {
  font-size: 13.5px;
  font-weight: 550;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

@media (max-width: 860px) {
  .meta-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }

  .col-file {
    display: none;
  }
}
</style>
