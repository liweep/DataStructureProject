<script setup lang="ts">
import { useUiStore } from '@/stores/ui'

const ui = useUiStore()
</script>

<template>
  <div class="toast-stack">
    <div
      v-for="toast in ui.toasts"
      :key="toast.id"
      class="toast"
      :class="toast.type"
      @click="ui.dismiss(toast.id)"
    >
      <span class="toast-dot" />
      <span>{{ toast.message }}</span>
    </div>
  </div>
</template>
