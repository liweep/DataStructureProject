<script setup lang="ts">
import { onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { OpenApiDoc } from '@/api/types'
import PanelBox from '@/components/PanelBox.vue'
import { useUiStore } from '@/stores/ui'

const ui = useUiStore()

const doc = ref<OpenApiDoc | null>(null)
const loading = ref(false)

const methodClass: Record<string, string> = {
  GET: 'green',
  POST: 'blue',
  DELETE: 'red'
}

async function load() {
  loading.value = true
  try {
    doc.value = await api.openapi()
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '加载失败', 'error')
  } finally {
    loading.value = false
  }
}

onMounted(load)
</script>

<template>
  <div class="page">
    <PanelBox title="模块" :hint="`${doc?.modules.length ?? 0} 个`">
      <template #actions>
        <button class="btn small ghost" :disabled="loading" @click="load">刷新</button>
      </template>
      <div class="module-grid">
        <div v-for="module in doc?.modules ?? []" :key="module.id" class="module">
          <div class="module-head">
            <span class="module-id mono">{{ module.id }}</span>
            <strong>{{ module.name }}</strong>
            <span class="module-owner">{{ module.owner }}</span>
          </div>
          <span class="module-file mono">{{ module.file }}</span>
          <div class="module-funcs">
            <span v-for="fn in module.functions.split(', ')" :key="fn" class="fn mono">
              {{ fn }}
            </span>
          </div>
        </div>
      </div>
    </PanelBox>

    <PanelBox title="接口" :hint="`${doc?.endpoints.length ?? 0} 个`">
      <div class="table-wrap">
        <table class="table">
          <thead>
            <tr>
              <th class="col-method">方法</th>
              <th>路径</th>
              <th>模块</th>
              <th>说明</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="endpoint in doc?.endpoints ?? []" :key="`${endpoint.method}-${endpoint.path}`">
              <td class="col-method">
                <span class="tag" :class="methodClass[endpoint.method] ?? ''">{{ endpoint.method }}</span>
              </td>
              <td class="mono">{{ endpoint.path }}</td>
              <td class="mono dim">{{ endpoint.module }}</td>
              <td class="dim">{{ endpoint.desc }}</td>
            </tr>
          </tbody>
        </table>
      </div>
    </PanelBox>
  </div>
</template>

<style scoped>
.module-grid {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 12px;
}

.module {
  display: flex;
  flex-direction: column;
  gap: 4px;
  padding: 12px 14px;
  border: 1px solid var(--line);
  border-radius: var(--radius-sm);
  background: var(--surface-2);
}

.module-head {
  display: flex;
  align-items: center;
  gap: 8px;
}

.module-id {
  padding: 1px 6px;
  border-radius: 5px;
  background: var(--primary-weak);
  color: var(--primary);
  font-size: 11px;
}

.module-head strong {
  font-size: 13.5px;
  font-weight: 600;
}

.module-owner {
  margin-left: auto;
  font-size: 11.5px;
  color: var(--muted);
}

.module-file {
  font-size: 11.5px;
  color: var(--muted);
}

.module-funcs {
  display: flex;
  flex-wrap: wrap;
  gap: 4px;
}

.fn {
  padding: 1px 6px;
  border-radius: 5px;
  background: var(--surface);
  border: 1px solid var(--line);
  font-size: 11px;
  color: var(--text-2);
}

.col-method {
  width: 84px;
}

@media (max-width: 1100px) {
  .module-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }
}

@media (max-width: 700px) {
  .module-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}
</style>
