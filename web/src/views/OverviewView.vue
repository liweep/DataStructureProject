<script setup lang="ts">
import { computed } from 'vue'
import { RouterLink } from 'vue-router'

import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import StatCard from '@/components/StatCard.vue'
import { useLibraryStore } from '@/stores/library'
import { usePlayerStore } from '@/stores/player'
import { formatDate, formatDuration, formatMs, formatNumber } from '@/utils/format'

const library = useLibraryStore()
const player = usePlayerStore()

const meta = computed(() => library.meta)

const totalTrieNodes = computed(
  () => (meta.value?.indexes.trieTitleNodes ?? 0) + (meta.value?.indexes.trieArtistNodes ?? 0)
)

const structureRows = computed(() => {
  if (!meta.value) {
    return []
  }
  const count = meta.value.count
  const indexes = meta.value.indexes
  return [
    {
      id: 'M2',
      name: '链地址法哈希表',
      detail: `${formatNumber(indexes.hash)} 键`,
      ratio: indexes.hash / count,
      note: '按编号精确查找 · 平均 O(1)',
      owner: '白意帆'
    },
    {
      id: 'M1',
      name: 'AVL 平衡树',
      detail: `${formatNumber(indexes.avlDate)} / ${formatNumber(indexes.avlDuration)} 节点`,
      ratio: (indexes.avlDate + indexes.avlDuration) / (count * 2),
      note: '日期与时长双索引 · 区间查询 O(log n + k)',
      owner: '利亿林'
    },
    {
      id: 'M3',
      name: 'Trie 前缀树',
      detail: `${formatNumber(totalTrieNodes.value)} 节点`,
      ratio: Math.min(1, totalTrieNodes.value / (count * 12)),
      note: '歌名与歌手双树 · 前缀检索 O(m + k)',
      owner: '王傲寒'
    },
    {
      id: 'M4',
      name: '二叉堆 Top-N',
      detail: `${formatNumber(count)} 候选`,
      ratio: 1,
      note: '小顶堆维护 N 个候选 · O(n log N)',
      owner: '黎微微'
    },
    {
      id: 'M5',
      name: '双向链表播放列表',
      detail: `${formatNumber(indexes.playlist)} 首`,
      ratio: indexes.playlist / Math.max(1, count),
      note: '头尾 O(1) 追加与删除',
      owner: '马铭彗'
    },
    {
      id: 'M6',
      name: '顺序栈播放历史',
      detail: `${formatNumber(indexes.history)} 层`,
      ratio: indexes.history / Math.max(1, count),
      note: '压栈 / 弹栈摊还 O(1)',
      owner: '黄红艳'
    }
  ]
})

const recentHistory = computed(() => [...player.history].reverse().slice(0, 6))

async function activate(name: string) {
  if (name === meta.value?.dataset) {
    return
  }
  const ok = await library.activate(name)
  if (ok) {
    await player.refreshAll()
  }
}
</script>

<template>
  <div class="page">
    <section class="hero panel">
      <div class="hero-main">
        <span class="tag gold">第 2 期 · Web 控制台</span>
        <h1>
          用六种手写数据结构，<br />
          索引 <span class="num">{{ formatNumber(library.songCount) }}</span> 首歌曲
        </h1>
        <p>
          同一份曲库同时建立 AVL、哈希表、Trie、堆、双向链表与顺序栈：不同查询走各自最合适的结构，
          每次请求都带回真实耗时，便于把课堂复杂度结论和工程实测放在一起看。
        </p>
        <div class="hero-actions">
          <RouterLink to="/search" class="btn primary">
            <AppIcon name="search" :size="15" />
            进入检索实验室
          </RouterLink>
          <RouterLink to="/topn" class="btn">
            <AppIcon name="trophy" :size="15" />
            生成 Top-N 榜单
          </RouterLink>
          <RouterLink to="/perf" class="btn ghost">
            <AppIcon name="chart" :size="15" />
            查看性能实证
          </RouterLink>
        </div>
      </div>
      <div class="hero-side">
        <div class="hero-metric">
          <span class="muted">当前数据集</span>
          <strong class="mono">{{ meta?.dataset ?? '加载中…' }}</strong>
        </div>
        <div class="hero-metric">
          <span class="muted">加载耗时</span>
          <strong class="num">{{ formatMs(meta?.loadMs) }}</strong>
        </div>
        <div class="hero-metric">
          <span class="muted">常驻估算</span>
          <strong class="num">{{ meta?.memoryMb ?? '—' }} MB</strong>
        </div>
        <div class="hero-metric">
          <span class="muted">服务时间</span>
          <strong class="mono small">{{ meta?.serverTime ?? '—' }}</strong>
        </div>
      </div>
    </section>

    <div class="stat-grid">
      <StatCard
        label="曲库规模"
        :value="formatNumber(library.songCount)"
        unit="首"
        :hint="`数据集 ${meta?.dataset ?? '—'}`"
        tone="gold"
      />
      <StatCard
        label="索引总数"
        :value="formatNumber(
          (meta?.indexes.hash ?? 0) + (meta?.indexes.avlDate ?? 0) + totalTrieNodes
        )"
        unit="条/节点"
        hint="哈希 + AVL + Trie 合计"
        tone="violet"
      />
      <StatCard
        label="播放队列"
        :value="formatNumber(meta?.indexes.playlist ?? 0)"
        unit="首"
        hint="双向链表 · 允许重复"
        tone="mint"
      />
      <StatCard
        label="播放历史"
        :value="formatNumber(meta?.indexes.history ?? 0)"
        unit="层"
        hint="顺序栈 · 后进先出"
      />
    </div>

    <div class="overview-grid">
      <PanelBox title="索引健康度" hint="六个模块的实时规模">
        <div class="structure-list">
          <div v-for="row in structureRows" :key="row.id" class="structure-row">
            <span class="structure-id mono">{{ row.id }}</span>
            <div class="structure-main">
              <div class="structure-head">
                <span class="structure-name">{{ row.name }}</span>
                <span class="structure-owner">{{ row.owner }}</span>
                <span class="structure-detail mono">{{ row.detail }}</span>
              </div>
              <div class="structure-track">
                <div
                  class="structure-fill"
                  :style="{ width: `${Math.max(4, Math.min(100, row.ratio * 100))}%` }"
                />
              </div>
              <span class="structure-note">{{ row.note }}</span>
            </div>
          </div>
        </div>
      </PanelBox>

      <div class="side-stack">
        <PanelBox title="数据源切换" hint="重建全部索引">
          <div class="dataset-list">
            <button
              v-for="item in library.datasetsBySize"
              :key="item.name"
              class="dataset-item"
              :class="{ active: item.name === meta?.dataset }"
              :disabled="library.switching"
              @click="activate(item.name)"
            >
              <span class="dataset-name mono">{{ item.name }}</span>
              <span class="dataset-rows num">{{ formatNumber(item.rows) }} 行</span>
              <span v-if="item.name === meta?.dataset" class="tag gold">使用中</span>
            </button>
          </div>
          <p class="dataset-hint">
            切换会重新加载 CSV 并重建六个索引，播放列表与历史会被清空。
          </p>
        </PanelBox>

        <PanelBox title="最近播放" hint="栈顶最新">
          <template #actions>
            <RouterLink to="/history" class="btn small ghost">全部历史</RouterLink>
          </template>
          <div v-if="recentHistory.length" class="recent-list">
            <button
              v-for="song in recentHistory"
              :key="song.id"
              class="recent-item"
              @click="player.play(song.id)"
            >
              <span class="recent-play"><AppIcon name="play" :size="12" /></span>
              <span class="recent-title">{{ song.title }}</span>
              <span class="recent-meta mono">
                {{ formatDuration(song.durationSec) }} · {{ formatDate(song.releaseDate) }}
              </span>
            </button>
          </div>
          <div v-else class="empty">
            <strong>还没有播放记录</strong>
            <span>在曲库或检索结果里点「播放」即可压栈</span>
          </div>
        </PanelBox>
      </div>
    </div>
  </div>
</template>

<style scoped>
.hero {
  display: grid;
  grid-template-columns: minmax(0, 1fr) 268px;
  gap: 26px;
  padding: 30px 32px;
  overflow: hidden;
  position: relative;
}

.hero::before {
  content: '';
  position: absolute;
  inset: -40% 42% 40% -18%;
  background: radial-gradient(closest-side, rgba(233, 180, 76, 0.16), transparent);
  pointer-events: none;
}

.hero-main {
  display: flex;
  flex-direction: column;
  gap: 14px;
  align-items: flex-start;
  min-width: 0;
  max-width: 100%;
}

.hero-main h1 {
  font-size: 30px;
  line-height: 1.3;
  font-weight: 620;
  letter-spacing: -0.4px;
}

.hero-main h1 .num {
  color: var(--gold);
}

.hero-main p {
  color: var(--text-dim);
  font-size: 13.5px;
  max-width: 620px;
}

.hero-actions {
  display: flex;
  gap: 10px;
  flex-wrap: wrap;
  margin-top: 4px;
}

.hero-side {
  display: flex;
  flex-direction: column;
  gap: 14px;
  padding: 18px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: rgba(255, 255, 255, 0.02);
}

.hero-metric {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.hero-metric span {
  font-size: 11px;
  letter-spacing: 0.8px;
  text-transform: uppercase;
}

.hero-metric strong {
  font-size: 15px;
  font-weight: 550;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

.hero-metric strong.small {
  font-size: 12px;
  color: var(--text-dim);
}

.stat-grid {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 14px;
}

.overview-grid {
  display: grid;
  grid-template-columns: minmax(0, 1.35fr) minmax(0, 1fr);
  gap: 16px;
  align-items: start;
}

.side-stack {
  display: flex;
  flex-direction: column;
  gap: 16px;
}

.structure-list {
  display: flex;
  flex-direction: column;
  gap: 16px;
}

.structure-row {
  display: flex;
  gap: 12px;
}

.structure-id {
  width: 30px;
  height: 30px;
  flex: none;
  display: grid;
  place-items: center;
  border-radius: 9px;
  border: 1px solid var(--line);
  background: rgba(255, 255, 255, 0.03);
  font-size: 11px;
  color: var(--gold);
}

.structure-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
  gap: 6px;
}

.structure-head {
  display: flex;
  align-items: baseline;
  gap: 10px;
  flex-wrap: wrap;
}

.structure-name {
  font-size: 13.5px;
  font-weight: 550;
}

.structure-owner {
  font-size: 11px;
  color: var(--muted);
}

.structure-detail {
  margin-left: auto;
  font-size: 11.5px;
  color: var(--text-dim);
}

.structure-track {
  height: 5px;
  border-radius: 999px;
  background: rgba(255, 255, 255, 0.05);
  overflow: hidden;
}

.structure-fill {
  height: 100%;
  border-radius: 999px;
  background: linear-gradient(90deg, var(--gold), rgba(233, 180, 76, 0.35));
  transition: width 0.6s cubic-bezier(0.22, 1, 0.36, 1);
}

.structure-note {
  font-size: 11.5px;
  color: var(--muted);
}

.dataset-list {
  display: flex;
  flex-direction: column;
  gap: 6px;
}

.dataset-item {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 9px 11px;
  border-radius: 10px;
  border: 1px solid transparent;
  background: rgba(255, 255, 255, 0.02);
  color: var(--text-dim);
  cursor: pointer;
  font-size: 12.5px;
  text-align: left;
  transition: border-color 0.16s ease, background 0.16s ease;
}

.dataset-item:hover:not(:disabled) {
  border-color: var(--line-strong);
  background: rgba(255, 255, 255, 0.04);
}

.dataset-item.active {
  border-color: rgba(233, 180, 76, 0.35);
  background: var(--gold-soft);
  color: var(--text);
}

.dataset-name {
  font-size: 12px;
}

.dataset-rows {
  margin-left: auto;
  font-size: 11.5px;
  color: var(--muted);
}

.dataset-hint {
  margin-top: 10px;
  font-size: 11.5px;
  color: var(--muted);
  line-height: 1.7;
}

.recent-list {
  display: flex;
  flex-direction: column;
  gap: 4px;
}

.recent-item {
  display: flex;
  align-items: center;
  gap: 10px;
  padding: 8px 10px;
  border-radius: 9px;
  border: 1px solid transparent;
  background: transparent;
  color: var(--text);
  cursor: pointer;
  font-size: 12.5px;
  text-align: left;
  transition: background 0.16s ease;
}

.recent-item:hover {
  background: rgba(255, 255, 255, 0.04);
}

.recent-play {
  width: 22px;
  height: 22px;
  flex: none;
  display: grid;
  place-items: center;
  border-radius: 50%;
  background: var(--gold-soft);
  color: var(--gold);
}

.recent-title {
  flex: 1;
  min-width: 0;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.recent-meta {
  font-size: 11px;
  color: var(--muted);
  white-space: nowrap;
}

@media (max-width: 1180px) {
  .hero {
    grid-template-columns: 1fr;
  }

  .hero-side {
    flex-direction: row;
    flex-wrap: wrap;
    gap: 18px 28px;
  }

  .stat-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }

  .overview-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}

@media (max-width: 620px) {
  .hero {
    padding: 22px 18px;
  }

  .hero-main h1 {
    font-size: 24px;
  }

  .hero-side {
    flex-direction: column;
    gap: 12px;
  }

  .stat-grid {
    grid-template-columns: 1fr;
  }
}
</style>
