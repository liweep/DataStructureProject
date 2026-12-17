<script setup lang="ts">
withDefaults(
  defineProps<{
    label: string
    value: string
    unit?: string
    hint?: string
    tone?: 'gold' | 'mint' | 'violet' | 'plain'
  }>(),
  { unit: '', hint: '', tone: 'plain' }
)
</script>

<template>
  <div class="stat-card" :class="tone">
    <span class="stat-label">{{ label }}</span>
    <div class="stat-value">
      <span class="num">{{ value }}</span>
      <span v-if="unit" class="stat-unit">{{ unit }}</span>
    </div>
    <span v-if="hint" class="stat-hint">{{ hint }}</span>
  </div>
</template>

<style scoped>
.stat-card {
  position: relative;
  display: flex;
  flex-direction: column;
  gap: 6px;
  padding: 16px 18px;
  border-radius: var(--radius);
  border: 1px solid var(--line);
  background: linear-gradient(180deg, var(--panel), rgba(11, 13, 18, 0.9));
  overflow: hidden;
}

.stat-card::after {
  content: '';
  position: absolute;
  inset: 0 auto auto 0;
  width: 100%;
  height: 1px;
  background: linear-gradient(90deg, transparent, rgba(255, 255, 255, 0.12), transparent);
}

.stat-card.gold {
  border-color: rgba(233, 180, 76, 0.24);
  background: linear-gradient(160deg, rgba(233, 180, 76, 0.1), rgba(11, 13, 18, 0.92) 62%);
}

.stat-card.mint {
  border-color: rgba(89, 211, 165, 0.22);
  background: linear-gradient(160deg, rgba(89, 211, 165, 0.09), rgba(11, 13, 18, 0.92) 62%);
}

.stat-card.violet {
  border-color: rgba(146, 150, 255, 0.22);
  background: linear-gradient(160deg, rgba(146, 150, 255, 0.09), rgba(11, 13, 18, 0.92) 62%);
}

.stat-label {
  font-size: 11.5px;
  letter-spacing: 1px;
  text-transform: uppercase;
  color: var(--muted);
}

.stat-value {
  display: flex;
  align-items: baseline;
  gap: 6px;
  color: var(--text);
}

.stat-value .num {
  font-size: 26px;
  font-weight: 600;
  line-height: 1.15;
}

.stat-card.gold .stat-value .num {
  color: var(--gold);
}

.stat-card.mint .stat-value .num {
  color: var(--mint);
}

.stat-card.violet .stat-value .num {
  color: var(--violet);
}

.stat-unit {
  font-size: 12px;
  color: var(--muted);
}

.stat-hint {
  font-size: 11.5px;
  color: var(--text-dim);
}
</style>
