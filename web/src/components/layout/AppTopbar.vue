<script setup lang="ts">
import AppIcon from '@/components/AppIcon.vue'
import { useLibraryStore } from '@/stores/library'
import { formatNumber } from '@/utils/format'

defineProps<{
  title: string
  dataset: string
}>()

const emit = defineEmits<{
  (event: 'change', name: string): void
  (event: 'refresh'): void
}>()

const library = useLibraryStore()

function onChange(event: Event) {
  emit('change', (event.target as HTMLSelectElement).value)
}
</script>

<template>
  <header class="topbar">
    <div class="topbar-title">
      <h1>{{ title }}</h1>
      <span class="topbar-count">{{ formatNumber(library.songCount) }} 首</span>
    </div>

    <div class="topbar-tools">
      <span v-if="!library.meta" class="meta-text">服务未连接</span>
      <select
        v-else
        class="select dataset-select"
        :value="dataset"
        :disabled="library.switching"
        @change="onChange"
      >
        <option v-for="item in library.datasetsBySize" :key="item.name" :value="item.name">
          {{ item.name }}
        </option>
      </select>
      <button class="btn icon" title="刷新" @click="emit('refresh')">
        <AppIcon name="refresh" :size="15" />
      </button>
    </div>
  </header>
</template>
