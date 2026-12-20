<script setup lang="ts">
withDefaults(
  defineProps<{
    label: string
    value: string
    unit?: string
    hint?: string
  }>(),
  { unit: '', hint: '' }
)
</script>

<template>
  <div class="stat">
    <span class="stat-label">{{ label }}</span>
    <div class="stat-value">
      <span class="num">{{ value }}</span>
      <span v-if="unit" class="stat-unit">{{ unit }}</span>
    </div>
    <span v-if="hint" class="stat-hint">{{ hint }}</span>
  </div>
</template>

<style scoped>
.stat {
  display: flex;
  flex-direction: column;
  gap: 4px;
  padding: 14px 16px;
  background: var(--surface);
  border: 1px solid var(--line);
  border-radius: var(--radius);
  box-shadow: var(--shadow);
}

.stat-label {
  font-size: 12px;
  color: var(--muted);
}

.stat-value {
  display: flex;
  align-items: baseline;
  gap: 5px;
}

.stat-value .num {
  font-size: 22px;
  font-weight: 600;
  color: var(--text);
}

.stat-unit {
  font-size: 12px;
  color: var(--muted);
}

.stat-hint {
  font-size: 11.5px;
  color: var(--muted);
}
</style>
