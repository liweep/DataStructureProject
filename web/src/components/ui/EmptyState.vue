<script setup lang="ts">
import AppIcon from '@/components/AppIcon.vue'
import type { IconName } from '@/components/icons'

withDefaults(
  defineProps<{
    title: string
    hint?: string
    icon?: IconName
  }>(),
  { hint: '', icon: 'music' }
)
</script>

<template>
  <div class="empty-state">
    <span class="empty-icon">
      <AppIcon :name="icon" :size="18" />
    </span>
    <strong>{{ title }}</strong>
    <span v-if="hint" class="empty-hint">{{ hint }}</span>
  </div>
</template>
