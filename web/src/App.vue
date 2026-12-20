<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'
import { RouterLink, RouterView, useRoute } from 'vue-router'

import AppIcon from '@/components/AppIcon.vue'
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

interface NavGroup {
  label: string
  items: NavItem[]
}

const navGroups: NavGroup[] = [
  {
    label: '工作台',
    items: [
      { to: '/', label: '概览', icon: 'overview' },
      { to: '/songs', label: '曲库', icon: 'library' }
    ]
  },
  {
    label: '检索与排序',
    items: [
      { to: '/search', label: '检索实验室', icon: 'search' },
      { to: '/topn', label: 'Top-N 榜单', icon: 'trophy' }
    ]
  },
  {
    label: '播放',
    items: [
      { to: '/playlist', label: '播放列表', icon: 'queue', badge: 'playlist' },
      { to: '/history', label: '播放历史', icon: 'history', badge: 'history' }
    ]
  },
  {
    label: '工程',
    items: [
      { to: '/perf', label: '性能实证', icon: 'chart' },
      { to: '/api', label: '接口文档', icon: 'plug' }
    ]
  }
]

const activeDataset = ref('')
const online = computed(() => Boolean(library.meta))
const title = computed(() => (route.meta.title as string) ?? '概览')
const subtitle = computed(() => (route.meta.subtitle as string) ?? '')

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
  const target = event.target as HTMLSelectElement
  const name = target.value
  const ok = await library.activate(name)
  if (ok) {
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
        <div class="brand-mark">♪</div>
        <div class="brand-text">
          <strong>MusicBox</strong>
          <span>Data Structure OS</span>
        </div>
      </div>

      <nav class="nav">
        <template v-for="group in navGroups" :key="group.label">
          <div class="nav-group">{{ group.label }}</div>
          <RouterLink
            v-for="item in group.items"
            :key="item.to"
            :to="item.to"
            class="nav-item"
          >
            <AppIcon :name="item.icon" :size="16" />
            <span>{{ item.label }}</span>
            <span v-if="item.badge" class="badge">{{ badgeValue(item.badge) }}</span>
          </RouterLink>
        </template>
      </nav>

      <div class="sidebar-foot">
        <div>第 2 期 · Web 前端</div>
        <div><code>Vue 3 · Vite · TypeScript</code></div>
        <div>后端 <code>C11</code> · 六个手写结构</div>
      </div>
    </aside>

    <main class="main">
      <header class="topbar">
        <div class="topbar-title">
          <strong>{{ title }}</strong>
          <span>{{ subtitle }}</span>
        </div>
        <div class="topbar-tools">
          <span class="tag" :class="online ? 'mint' : 'rose'">
            <span class="dot" :class="{ off: !online }" />
            {{ online ? '服务在线' : '服务离线' }}
          </span>
          <span class="tag mono">{{ formatNumber(library.songCount) }} 首</span>
          <select
            class="select dataset-select"
            :value="activeDataset"
            :disabled="library.switching || library.datasetsBySize.length === 0"
            @change="onDatasetChange"
          >
            <option v-if="!activeDataset" value="">选择数据集</option>
            <option v-for="item in library.datasetsBySize" :key="item.name" :value="item.name">
              {{ item.name }} · {{ formatNumber(item.rows) }}
            </option>
          </select>
          <button class="btn icon" title="刷新数据" @click="library.refresh()">
            <AppIcon name="refresh" :size="15" />
          </button>
        </div>
      </header>

      <RouterView v-slot="{ Component }">
        <Transition name="page" mode="out-in">
          <component :is="Component" />
        </Transition>
      </RouterView>
    </main>

    <ToastStack />
  </div>
</template>

<style scoped>
.dataset-select {
  width: 218px;
}
</style>
