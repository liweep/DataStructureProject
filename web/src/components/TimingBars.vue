<script setup lang="ts">
import { computed } from 'vue'

import { formatMs, speedupText } from '@/utils/format'

interface BarItem {
  label: string
  ms: number
  tone?: 'primary' | 'gray'
}

const props = defineProps<{ items: BarItem[]; note?: string }>()

const maxValue = computed(() => Math.max(...props.items.map((item) => item.ms), 0.0001))

function width(item: BarItem): string {
  if (!item.ms || item.ms <= 0) {
    return '2%'
  }
  const ratio = Math.log10(1 + item.ms) / Math.log10(1 + maxValue.value)
  return `${Math.max(4, Math.min(100, ratio * 100))}%`
}

const speedup = computed(() => {
  if (props.items.length < 2) {
    return ''
  }
  const [first, second] = props.items
  return speedupText(first.ms, second.ms)
})
</script>

<template>
  <div class="bars">
    <div v-for="item in items" :key="item.label" class="bar-row">
      <span class="bar-label">{{ item.label }}</span>
      <div class="bar-track">
        <div class="bar-fill" :class="item.tone === 'gray' ? 'gray' : ''" :style="{ width: width(item) }" />
      </div>
      <span class="bar-value">{{ formatMs(item.ms) }}</span>
    </div>
    <div v-if="speedup || note" class="bar-note">
      <span v-if="speedup" class="tag blue">{{ items[0].label }} {{ speedup }}</span>
      <span v-if="note">{{ note }}</span>
    </div>
  </div>
</template>
