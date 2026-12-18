<script setup lang="ts">
import { ref } from 'vue'

import PanelBox from '@/components/PanelBox.vue'
import ExactPanel from '@/components/search/ExactPanel.vue'
import PrefixPanel from '@/components/search/PrefixPanel.vue'
import RangePanel from '@/components/search/RangePanel.vue'

type Tab = 'prefix' | 'range' | 'exact'

const activeTab = ref<Tab>('prefix')

const tabs: Array<{ id: Tab; label: string; hint: string }> = [
  { id: 'prefix', label: '前缀检索', hint: 'Trie' },
  { id: 'range', label: '区间筛选', hint: 'AVL' },
  { id: 'exact', label: '复合键', hint: 'AVL' }
]
</script>

<template>
  <div class="page">
    <div class="segmented">
      <button
        v-for="tab in tabs"
        :key="tab.id"
        class="seg"
        :class="{ active: activeTab === tab.id }"
        @click="activeTab = tab.id"
      >
        {{ tab.label }}
      </button>
    </div>

    <PanelBox :hint="tabs.find((tab) => tab.id === activeTab)?.hint">
      <PrefixPanel v-if="activeTab === 'prefix'" />
      <RangePanel v-else-if="activeTab === 'range'" />
      <ExactPanel v-else />
    </PanelBox>
  </div>
</template>
