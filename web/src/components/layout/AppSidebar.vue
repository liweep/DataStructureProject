<script setup lang="ts">
import { RouterLink } from 'vue-router'

import AppIcon from '@/components/AppIcon.vue'
import type { IconName } from '@/components/icons'
import { useLibraryStore } from '@/stores/library'
import { formatNumber } from '@/utils/format'

interface NavItem {
  to: string
  label: string
  icon: IconName
  badge?: 'playlist' | 'history'
}

const library = useLibraryStore()

const nav: NavItem[] = [
  { to: '/', label: '发现', icon: 'overview' },
  { to: '/songs', label: '曲库', icon: 'library' },
  { to: '/search', label: '检索', icon: 'search' },
  { to: '/topn', label: '榜单', icon: 'trophy' },
  { to: '/playlist', label: '播放列表', icon: 'queue', badge: 'playlist' },
  { to: '/history', label: '播放历史', icon: 'history', badge: 'history' },
  { to: '/perf', label: '性能', icon: 'chart' },
  { to: '/api', label: '接口', icon: 'plug' }
]

function badgeValue(kind?: 'playlist' | 'history'): string {
  if (kind === 'playlist') {
    return String(library.playlistCount)
  }
  if (kind === 'history') {
    return String(library.historyCount)
  }
  return ''
}
</script>

<template>
  <aside class="sidebar">
    <RouterLink to="/" class="brand">
      <span class="brand-mark">
        <AppIcon name="music" :size="15" />
      </span>
      <span class="brand-text">
        <span class="brand-name">MusicBox</span>
        <span class="brand-sub">数据结构曲库</span>
      </span>
    </RouterLink>

    <nav class="nav">
      <RouterLink v-for="item in nav" :key="item.to" :to="item.to" class="nav-item">
        <AppIcon :name="item.icon" :size="16" />
        <span class="nav-label">{{ item.label }}</span>
        <span v-if="item.badge" class="nav-count">{{ badgeValue(item.badge) }}</span>
      </RouterLink>
    </nav>

    <div class="sidebar-foot">
      <div class="status-line">
        <span class="dot" :class="{ off: !library.meta }" />
        <span>{{ library.meta ? '服务在线' : '服务未连接' }}</span>
      </div>
      <div class="foot-meta mono">{{ library.meta?.dataset ?? '—' }}</div>
      <div class="foot-meta">{{ formatNumber(library.songCount) }} 首 · 6 种结构</div>
    </div>
  </aside>
</template>
