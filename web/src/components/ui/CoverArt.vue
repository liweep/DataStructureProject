<script setup lang="ts">
import { computed, onMounted, ref, watch } from 'vue'

import { ensureCover, coverUrl } from '@/composables/useCover'
import { gradientOf, initialOf } from '@/utils/palette'

const props = withDefaults(
  defineProps<{
    title: string
    artist?: string
    src?: string
    size?: number
    rounded?: boolean
    spinning?: boolean
  }>(),
  { artist: '', src: '', size: 44, rounded: false, spinning: false }
)

const broken = ref(false)

const resolved = computed(() => props.src || coverUrl(props.title, props.artist))
const showImage = computed(() => Boolean(resolved.value) && !broken.value)

const style = computed(() => {
  const base: Record<string, string> = {
    background: showImage.value ? 'var(--surface-3)' : gradientOf(props.title + props.artist)
  }

  /* size 为 0 时交给父级决定宽度：撑满并保持 1:1（卡片、黑胶都适用） */
  if (props.size > 0) {
    base.width = `${props.size}px`
    base.height = `${props.size}px`
  } else {
    base.width = '100%'
    base.aspectRatio = '1'
  }
  return base
})

function request() {
  if (!props.src) {
    void ensureCover(props.title, props.artist)
  }
}

onMounted(request)
watch(
  () => [props.title, props.artist, props.src],
  () => {
    broken.value = false
    request()
  }
)
</script>

<template>
  <div class="cover" :class="{ round: rounded, spinning }" :style="style">
    <img v-if="showImage" :src="resolved" :alt="title" loading="lazy" @error="broken = true" />
    <span v-else class="cover-initial">{{ initialOf(title) }}</span>
  </div>
</template>

<style scoped>
.cover {
  position: relative;
  display: grid;
  place-items: center;
  flex: none;
  overflow: hidden;
  border-radius: 6px;
  color: #fff;
  font-weight: 600;
  user-select: none;
}

.cover.round {
  border-radius: 50%;
}

.cover img {
  width: 100%;
  height: 100%;
  object-fit: cover;
  display: block;
}

.cover-initial {
  font-size: 0.42em;
  letter-spacing: 0.5px;
  opacity: 0.95;
}

.cover.spinning {
  animation: cover-spin 18s linear infinite;
}

@keyframes cover-spin {
  to {
    transform: rotate(360deg);
  }
}
</style>
