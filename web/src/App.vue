<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'
import { RouterView, useRoute } from 'vue-router'

import AppSidebar from '@/components/layout/AppSidebar.vue'
import AppTopbar from '@/components/layout/AppTopbar.vue'
import PlayerBar from '@/components/PlayerBar.vue'
import ToastStack from '@/components/ToastStack.vue'
import { useLibraryStore } from '@/stores/library'
import { usePlayerStore } from '@/stores/player'

const route = useRoute()
const library = useLibraryStore()
const player = usePlayerStore()

const activeDataset = ref('')
const title = computed(() => (route.meta.title as string) ?? '发现')

async function onDatasetChange(name: string) {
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
    <AppSidebar />
    <div class="app-body">
      <AppTopbar
        :title="title"
        :dataset="activeDataset"
        @change="onDatasetChange"
        @refresh="library.refresh()"
      />
      <main class="main">
        <RouterView />
      </main>
      <PlayerBar />
      <ToastStack />
    </div>
  </div>
</template>
