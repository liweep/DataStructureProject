<script setup lang="ts">
interface Props {
  title?: string
  hint?: string
  tight?: boolean
  flush?: boolean
}

withDefaults(defineProps<Props>(), { title: '', hint: '', tight: false, flush: false })
</script>

<template>
  <section class="panel">
    <header v-if="title || $slots.actions" class="panel-head">
      <span class="panel-title">{{ title }}</span>
      <span v-if="hint" class="panel-hint">{{ hint }}</span>
      <div v-if="$slots.actions" class="panel-actions">
        <slot name="actions" />
      </div>
    </header>
    <div class="panel-body" :class="{ tight, flush }">
      <slot />
    </div>
  </section>
</template>
