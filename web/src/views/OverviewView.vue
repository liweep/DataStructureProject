<script setup lang="ts">
import { computed } from 'vue'

import PanelBox from '@/components/PanelBox.vue'
import StatCard from '@/components/StatCard.vue'
import { useLibraryStore } from '@/stores/library'
import { formatMs, formatNumber } from '@/utils/format'

const library = useLibraryStore()

const meta = computed(() => library.meta)

const rows = computed(() => {
  if (!meta.value) {
    return []
  }
  const index = meta.value.indexes
  return [
    { name: '哈希表', file: 'hash_table.c', size: `${formatNumber(index.hash)} 键`, cost: '查找 O(1)' },
    {
      name: 'AVL 树',
      file: 'avl.c',
      size: `${formatNumber(index.avlDate)} / ${formatNumber(index.avlDuration)}`,
      cost: '区间 O(log n + k)'
    },
    {
      name: 'Trie 树',
      file: 'trie.c',
      size: `${formatNumber(index.trieTitleNodes)} / ${formatNumber(index.trieArtistNodes)} 节点`,
      cost: '前缀 O(m + k)'
    },
    { name: '二叉堆', file: 'heap.c', size: `${formatNumber(meta.value.count)} 候选`, cost: 'Top-N O(n log K)' },
    { name: '播放列表', file: 'playlist.c', size: `${formatNumber(index.playlist)} 首`, cost: '追加 / 删除 O(1)' },
    { name: '播放历史', file: 'history.c', size: `${formatNumber(index.history)} 层`, cost: '压栈 / 弹栈 O(1)' }
  ]
})
</script>

<template>
  <div class="page">
    <div class="stat-grid">
      <StatCard
        label="曲库规模"
        :value="formatNumber(library.songCount)"
        unit="首"
        :hint="meta?.dataset ?? '—'"
      />
      <StatCard
        label="索引条目"
        :value="
          formatNumber(
            (meta?.indexes.hash ?? 0) +
              (meta?.indexes.avlDate ?? 0) +
              (meta?.indexes.avlDuration ?? 0) +
              (meta?.indexes.trieTitleNodes ?? 0) +
              (meta?.indexes.trieArtistNodes ?? 0)
          )
        "
        unit="条"
        hint="哈希 + AVL + Trie"
      />
      <StatCard
        label="播放列表"
        :value="formatNumber(meta?.indexes.playlist ?? 0)"
        unit="首"
        hint="双向链表"
      />
      <StatCard
        label="播放历史"
        :value="formatNumber(meta?.indexes.history ?? 0)"
        unit="层"
        hint="顺序栈"
      />
    </div>

    <PanelBox title="索引状态">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th>结构</th>
              <th class="col-file">文件</th>
              <th class="right">规模</th>
              <th class="right">复杂度</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="row in rows" :key="row.name">
              <td class="cell-title">{{ row.name }}</td>
              <td class="mono dim col-file">{{ row.file }}</td>
              <td class="right mono">{{ row.size }}</td>
              <td class="right dim">{{ row.cost }}</td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>

    <PanelBox title="运行信息">
      <div class="meta-grid">
        <div>
          <span class="muted">数据集</span>
          <strong class="mono">{{ meta?.dataset ?? '—' }}</strong>
        </div>
        <div>
          <span class="muted">加载耗时</span>
          <strong class="mono">{{ formatMs(meta?.loadMs) }}</strong>
        </div>
        <div>
          <span class="muted">内存</span>
          <strong class="mono">{{ meta?.memoryMb ?? '—' }} MB</strong>
        </div>
        <div>
          <span class="muted">服务时间</span>
          <strong class="mono">{{ meta?.serverTime ?? '—' }}</strong>
        </div>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.meta-grid {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 16px;
}

.meta-grid div {
  display: flex;
  flex-direction: column;
  gap: 3px;
  font-size: 12.5px;
}

.meta-grid strong {
  font-size: 13.5px;
  font-weight: 550;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

@media (max-width: 860px) {
  .meta-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }

  .col-file {
    display: none;
  }
}
</style>
