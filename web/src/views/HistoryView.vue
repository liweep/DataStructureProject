<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import { usePlayerStore } from '@/stores/player'
import { useUiStore } from '@/stores/ui'
import { formatDate, formatDuration, formatNumber } from '@/utils/format'

const player = usePlayerStore()
const ui = useUiStore()

const idInput = ref('')
const stack = computed(() => [...player.history].reverse())
const current = computed(() => player.current)

onMounted(() => {
  void player.refreshHistory()
})

async function playById() {
  const id = Number(idInput.value)
  if (!Number.isInteger(id) || id <= 0) {
    ui.push('请输入正整数编号', 'error')
    return
  }
  await player.play(id)
  idInput.value = ''
}

async function quickPlay() {
  try {
    const result = await api.songs({ limit: 1, offset: Math.floor(Math.random() * 500) })
    const song = result.items[0]
    if (song) {
      await player.play(song.id)
    }
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '随机播放失败', 'error')
  }
}
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>播放历史</h1>
        <p>
          顺序栈维护播放轨迹：播一首压栈，回退时弹栈，新栈顶就是上一首。只有一首时回退后栈为空，
          系统提示「播放历史已空」。
        </p>
      </div>
      <div class="head-actions">
        <button class="btn" :disabled="player.busy" @click="quickPlay">
          <AppIcon name="bolt" :size="14" />
          随机播放一首
        </button>
        <button class="btn" :disabled="player.busy" @click="player.refreshHistory()">
          <AppIcon name="refresh" :size="14" />
          刷新
        </button>
      </div>
    </div>

    <div class="history-grid">
      <PanelBox title="当前播放" hint="栈顶元素">
        <div v-if="current" class="now-playing">
          <div class="vinyl">
            <span class="vinyl-hole" />
          </div>
          <div class="now-main">
            <span class="tag gold">正在播放</span>
            <h2>{{ current.title }}</h2>
            <p>{{ current.artist }}</p>
            <div class="now-meta">
              <span class="mono">#{{ current.id }}</span>
              <span class="mono">{{ formatDate(current.releaseDate) }}</span>
              <span class="mono">{{ formatDuration(current.durationSec) }}</span>
            </div>
            <div class="now-actions">
              <button class="btn" :disabled="player.busy" @click="player.addToPlaylist(current.id)">
                <AppIcon name="plus" :size="13" />
                加入播放列表
              </button>
              <button class="btn ghost" :disabled="player.busy" @click="player.back()">
                <AppIcon name="back" :size="13" />
                回退上一首
              </button>
            </div>
          </div>
        </div>
        <div v-else class="empty">
          <strong>还没有播放记录</strong>
          <span>右侧按编号播放，或从曲库、榜单、播放列表点「播放」</span>
        </div>
      </PanelBox>

      <PanelBox title="压栈一首" hint="history_push">
        <div class="stack-form">
          <div class="field">
            <label>歌曲编号</label>
            <input
              v-model="idInput"
              class="input mono"
              placeholder="例如 12122"
              @keyup.enter="playById"
            />
          </div>
          <button class="btn primary" :disabled="player.busy" @click="playById">
            <AppIcon name="play" :size="14" />
            播放（压栈）
          </button>
          <div class="stack-stats">
            <div>
              <span class="muted">栈深</span>
              <strong class="num">{{ formatNumber(player.history.length) }}</strong>
            </div>
            <div>
              <span class="muted">回退</span>
              <strong class="num">LIFO</strong>
            </div>
          </div>
          <button
            class="btn danger"
            :disabled="player.busy || player.history.length === 0"
            @click="player.backAll()"
          >
            <AppIcon name="trash" :size="13" />
            连续回退全部
          </button>
        </div>
      </PanelBox>
    </div>

    <PanelBox title="播放轨迹" hint="栈底 → 栈顶（最新在上）">
      <template #actions>
        <span class="tag mono">{{ player.history.length }} 层</span>
      </template>
      <div v-if="stack.length" class="stack-visual">
        <div
          v-for="(song, index) in stack"
          :key="`${song.id}-${index}`"
          class="stack-card"
          :class="{ top: index === 0 }"
          :style="{ marginLeft: `${Math.min(index, 8) * 6}px` }"
        >
          <span class="stack-depth mono">{{ stack.length - index }}</span>
          <div class="stack-main">
            <span class="stack-title">{{ song.title }}</span>
            <span class="stack-sub">{{ song.artist }} · {{ formatDuration(song.durationSec) }}</span>
          </div>
          <span v-if="index === 0" class="tag gold">栈顶</span>
          <button class="btn small ghost" @click="player.play(song.id)">重播</button>
        </div>
      </div>
      <div v-else class="empty">
        <strong>栈是空的</strong>
        <span>每播放一首就会压入一层</span>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.history-grid {
  display: grid;
  grid-template-columns: minmax(0, 1.4fr) minmax(0, 1fr);
  gap: 16px;
  align-items: start;
}

.now-playing {
  display: flex;
  gap: 20px;
  align-items: center;
}

.vinyl {
  width: 132px;
  height: 132px;
  flex: none;
  border-radius: 50%;
  background:
    radial-gradient(circle at 50% 50%, #2a2f3c 0 18%, #101319 19% 24%, #1b1f28 25% 100%),
    repeating-radial-gradient(circle at 50% 50%, rgba(255, 255, 255, 0.05) 0 1px, transparent 1px 6px);
  border: 1px solid var(--line-strong);
  display: grid;
  place-items: center;
  box-shadow: 0 18px 40px rgba(0, 0, 0, 0.5);
  position: relative;
}

.vinyl::after {
  content: '';
  position: absolute;
  inset: 10%;
  border-radius: 50%;
  border: 1px dashed rgba(233, 180, 76, 0.28);
  animation: spin 14s linear infinite;
}

.vinyl-hole {
  width: 34px;
  height: 34px;
  border-radius: 50%;
  background: linear-gradient(145deg, var(--gold), #a97c25);
}

@keyframes spin {
  to {
    transform: rotate(360deg);
  }
}

.now-main {
  display: flex;
  flex-direction: column;
  gap: 7px;
  min-width: 0;
}

.now-main h2 {
  font-size: 21px;
  font-weight: 620;
  line-height: 1.35;
}

.now-main p {
  color: var(--text-dim);
  font-size: 12.5px;
}

.now-meta {
  display: flex;
  gap: 14px;
  flex-wrap: wrap;
  font-size: 11.5px;
  color: var(--muted);
}

.now-actions {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
  margin-top: 4px;
}

.stack-form {
  display: flex;
  flex-direction: column;
  gap: 10px;
}

.stack-stats {
  display: flex;
  gap: 26px;
  padding: 12px 14px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: rgba(255, 255, 255, 0.02);
}

.stack-stats div {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.stack-stats span {
  font-size: 11px;
  letter-spacing: 0.6px;
  text-transform: uppercase;
}

.stack-stats strong {
  font-size: 16px;
}

.stack-visual {
  display: flex;
  flex-direction: column;
  gap: 6px;
}

.stack-card {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 10px 12px;
  border-radius: 10px;
  border: 1px solid var(--line);
  background: rgba(255, 255, 255, 0.02);
  transition: border-color 0.16s ease, background 0.16s ease;
}

.stack-card.top {
  border-color: rgba(233, 180, 76, 0.35);
  background: linear-gradient(90deg, var(--gold-soft), rgba(255, 255, 255, 0.01));
}

.stack-depth {
  width: 26px;
  flex: none;
  font-size: 11.5px;
  color: var(--muted);
  text-align: right;
}

.stack-main {
  flex: 1;
  min-width: 0;
  display: flex;
  flex-direction: column;
}

.stack-title {
  font-size: 13px;
  font-weight: 550;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.stack-sub {
  font-size: 11px;
  color: var(--muted);
}

@media (max-width: 1100px) {
  .history-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}

@media (max-width: 620px) {
  .vinyl {
    display: none;
  }
}
</style>
