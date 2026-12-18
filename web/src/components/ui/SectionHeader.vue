<script setup lang="ts">
withDefaults(
  defineProps<{
    title: string
    hint?: string
  }>(),
  { hint: '' }
)
</script>

<template>
  <div class="section-head">
    <h2 class="section-title">{{ title }}</h2>
    <span v-if="hint" class="section-hint">{{ hint }}</span>
    <div class="section-actions">
      <slot name="actions" />
    </div>
  </div>
</template>
