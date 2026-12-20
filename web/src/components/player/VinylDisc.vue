<script setup lang="ts">
import CoverArt from '@/components/ui/CoverArt.vue'

defineProps<{
  title: string
  artist: string
  cover?: string
  playing: boolean
}>()
</script>

<template>
  <div class="vinyl-stage" :class="{ playing }">
    <div class="vinyl">
      <span class="vinyl-grooves" />
      <div class="vinyl-cover">
        <CoverArt :title="title" :artist="artist" :src="cover" :size="0" :rounded="true" />
      </div>
      <span class="vinyl-hole" />
    </div>

    <div class="tonearm" aria-hidden="true">
      <span class="arm-pivot" />
      <span class="arm-bar" />
      <span class="arm-head" />
    </div>
  </div>
</template>
