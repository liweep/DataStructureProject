<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'
import { RouterLink, RouterView, useRoute } from 'vue-router'

import AppIcon from '@/components/AppIcon.vue'
import PlayerBar from '@/components/PlayerBar.vue'
import ToastStack from '@/components/ToastStack.vue'
import type { IconName } from '@/components/icons'
import { useLibraryStore } from '@/stores/library'
import { usePlayerStore } from '@/stores/player'
import { formatNumber } from '@/utils/format'

const route = useRoute()
const library = useLibraryStore()
const player = usePlayerStore()

interface NavItem {
  to: string
  label: string
  icon: IconName
  badge?: 'playlist' | 'history'
}

const nav: NavItem[] = [
  { to: '/', label: '概览', icon: 'overview' },
  { to: '/songs', label: '曲库', icon: 'library' },
  { to: '/search', label: '检索', icon: 'search' },
  { to: '/topn', label: 'Top-N', icon: 'trophy' },
  { to: '/playlist', label: '播放列表', icon: 'queue', badge: 'playlist' },
  { to: '/history', label: '播放历史', icon: 'history', badge: 'history' },
  { to: '/perf', label: '性能', icon: 'chart' },
  { to: '/api', label: '接口', icon: 'plug' }
]

const activeDataset = ref('')
const title = computed(() => (route.meta.title as string) ?? '概览')

function badgeValue(kind?: 'playlist' | 'history'): string {
  if (kind === 'playlist') {
    return String(library.playlistCount)
  }
  if (kind === 'history') {
    return String(library.historyCount)
  }
  return ''
}

async function onDatasetChange(event: Event) {
  const name = (event.target as HTMLSelectElement).value
  const ok = await library.activate(name)
  if (ok) {
    player.reset()
    await player.refreshAll()
    activeDataset.value = name
  }
}

let timer = 0

onMounted(async () => {
  await library.refresh()
  await player.refreshAll()
  activeDataset.value = library.meta?.dataset ?? ''
  timer = window.setInterval(() => {
    void library.refresh(true)
  }, 30000)
})

onBeforeUnmount(() => {
  window.clearInterval(timer)
})
</script>

<template>
  <div class="app-shell">
    <aside class="sidebar">
      <div class="brand">
        <span class="brand-mark">♪</span>
        <span class="brand-name">MusicBox</span>
      </div>
      <nav class="nav">
        <RouterLink v-for="item in nav" :key="item.to" :to="item.to" class="nav-item">
          <AppIcon :name="item.icon" :size="16" />
          <span>{{ item.label }}</span>
          <span v-if="item.badge" class="nav-count">{{ badgeValue(item.badge) }}</span>
        </RouterLink>
      </nav>
    </aside>

    <main class="main">
      <header class="topbar">
        <h1>{{ title }}</h1>
        <div class="topbar-tools">
          <span v-if="!library.meta" class="meta-text">服务未连接</span>
          <select
            v-else
            class="select dataset-select"
            :value="activeDataset"
            :disabled="library.switching"
            @change="onDatasetChange"
          >
            <option v-for="item in library.datasetsBySize" :key="item.name" :value="item.name">
              {{ item.name }}
            </option>
          </select>
          <span class="meta-text">{{ formatNumber(library.songCount) }} 首</span>
          <button class="btn icon" title="刷新" @click="library.refresh()">
            <AppIcon name="refresh" :size="15" />
          </button>
        </div>
      </header>

      <RouterView />

      <PlayerBar />
    </main>

    <ToastStack />
  </div>
</template>

<style scoped>
.dataset-select {
  width: 200px;
}
</style>
