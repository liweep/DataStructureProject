<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

import { api, ApiError } from '@/api/client'
import type { OpenApiDoc } from '@/api/types'
import AppIcon from '@/components/AppIcon.vue'
import PanelBox from '@/components/PanelBox.vue'
import { useUiStore } from '@/stores/ui'

const ui = useUiStore()

const doc = ref<OpenApiDoc | null>(null)
const loading = ref(false)

const methodTone: Record<string, string> = {
  GET: 'mint',
  POST: 'gold',
  DELETE: 'rose'
}

const grouped = computed(() => {
  if (!doc.value) {
    return []
  }
  const map = new Map<string, typeof doc.value.endpoints>()
  doc.value.endpoints.forEach((endpoint) => {
    const list = map.get(endpoint.module) ?? []
    list.push(endpoint)
    map.set(endpoint.module, list)
  })
  return [...map.entries()].map(([module, endpoints]) => ({ module, endpoints }))
})

async function load() {
  loading.value = true
  try {
    doc.value = await api.openapi()
  } catch (err) {
    ui.push(err instanceof ApiError ? err.message : '接口目录加载失败', 'error')
  } finally {
    loading.value = false
  }
}

onMounted(load)
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h1>接口文档</h1>
        <p>
          第 2 期新增的 C11 HTTP 服务把六个数据结构的公开函数完整包装为 REST，前端只依赖这些接口；
          每个查询接口都会返回本次调用的真实耗时，便于页面直接展示性能对比。
        </p>
      </div>
      <div class="head-actions">
        <button class="btn" :disabled="loading" @click="load">
          <AppIcon name="refresh" :size="14" />
          刷新
        </button>
      </div>
    </div>

    <div class="module-grid">
      <div v-for="module in doc?.modules ?? []" :key="module.id" class="module-card">
        <div class="module-head">
          <span class="module-id mono">{{ module.id }}</span>
          <span class="module-name">{{ module.name }}</span>
          <span class="tag">{{ module.owner }}</span>
        </div>
        <div class="module-file mono">{{ module.file }}</div>
        <div class="module-funcs">
          <span v-for="fn in module.functions.split(', ')" :key="fn" class="fn-chip mono">
            {{ fn }}
          </span>
        </div>
      </div>
    </div>

    <PanelBox title="REST 接口清单" hint="按模块分组">
      <div class="endpoint-groups">
        <section v-for="group in grouped" :key="group.module" class="endpoint-group">
          <h4 class="group-title mono">{{ group.module }}</h4>
          <div class="endpoint-list">
            <div v-for="endpoint in group.endpoints" :key="`${endpoint.method}-${endpoint.path}`" class="endpoint">
              <span class="method" :class="methodTone[endpoint.method] ?? ''">{{ endpoint.method }}</span>
              <code class="path">{{ endpoint.path }}</code>
              <span class="desc">{{ endpoint.desc }}</span>
            </div>
          </div>
        </section>
      </div>
    </PanelBox>

    <div class="doc-grid">
      <PanelBox title="统一错误格式" hint="与 DsStatus 对齐">
        <pre class="code">{
  "error": {
    "code": -4,
    "message": "未找到该编号的歌曲"
  }
}</pre>
        <p class="doc-note">
          错误码沿用后端 DsStatus：-1 空指针、-2 参数非法、-3 编号重复、-4 未找到、-6 结构为空、
          -8 内存不足。前端按 message 直接提示，不自行翻译。
        </p>
      </PanelBox>

      <PanelBox title="调用示例" hint="curl">
        <pre class="code">curl "http://127.0.0.1:8080/api/songs/12122"

curl "http://127.0.0.1:8080/api/range?key=release_date\
&low=20250101&high=20250131&compare=1"

curl -X POST "http://127.0.0.1:8080/api/playlist" \
  -H "Content-Type: application/json" \
  -d '{"action":"append","id":12122}'</pre>
        <p class="doc-note">
          开发态由 Vite 把 /api 代理到 8080；生产态由 ds_server 直接托管 web/dist，
          同源请求，无需额外配置跨域。
        </p>
      </PanelBox>
    </div>
  </div>
</template>

<style scoped>
.module-grid {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 12px;
}

.module-card {
  display: flex;
  flex-direction: column;
  gap: 8px;
  padding: 16px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: linear-gradient(170deg, rgba(255, 255, 255, 0.03), rgba(255, 255, 255, 0.01));
}

.module-head {
  display: flex;
  align-items: center;
  gap: 9px;
}

.module-id {
  width: 28px;
  height: 28px;
  flex: none;
  display: grid;
  place-items: center;
  border-radius: 8px;
  border: 1px solid rgba(233, 180, 76, 0.3);
  color: var(--gold);
  font-size: 11px;
  background: var(--gold-soft);
}

.module-name {
  font-size: 13.5px;
  font-weight: 600;
}

.module-head .tag {
  margin-left: auto;
}

.module-file {
  font-size: 11px;
  color: var(--muted);
}

.module-funcs {
  display: flex;
  flex-wrap: wrap;
  gap: 5px;
}

.fn-chip {
  font-size: 10.5px;
  padding: 2px 7px;
  border-radius: 6px;
  background: rgba(255, 255, 255, 0.04);
  color: var(--text-dim);
}

.endpoint-groups {
  display: flex;
  flex-direction: column;
  gap: 20px;
}

.group-title {
  font-size: 11px;
  letter-spacing: 0.8px;
  color: var(--muted);
  text-transform: uppercase;
  margin-bottom: 8px;
}

.endpoint-list {
  display: flex;
  flex-direction: column;
  gap: 2px;
}

.endpoint {
  display: grid;
  grid-template-columns: 62px minmax(180px, 320px) minmax(0, 1fr);
  gap: 12px;
  align-items: center;
  padding: 8px 10px;
  border-radius: 8px;
  font-size: 12.5px;
}

.endpoint:hover {
  background: rgba(255, 255, 255, 0.03);
}

.method {
  font-family: var(--font-mono);
  font-size: 10.5px;
  padding: 2px 0;
  text-align: center;
  border-radius: 6px;
  border: 1px solid var(--line-strong);
  color: var(--text-dim);
}

.method.mint {
  color: var(--mint);
  border-color: rgba(89, 211, 165, 0.3);
  background: var(--mint-soft);
}

.method.gold {
  color: var(--gold);
  border-color: rgba(233, 180, 76, 0.3);
  background: var(--gold-soft);
}

.method.rose {
  color: var(--rose);
  border-color: rgba(240, 120, 140, 0.3);
  background: var(--rose-soft);
}

.path {
  font-family: var(--font-mono);
  font-size: 12px;
  color: var(--text);
}

.desc {
  color: var(--muted);
  font-size: 12px;
}

.doc-grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 16px;
}

.code {
  margin: 0;
  padding: 14px;
  border-radius: var(--radius-sm);
  border: 1px solid var(--line);
  background: #0a0c11;
  color: #cfd6e4;
  font-family: var(--font-mono);
  font-size: 11.5px;
  line-height: 1.7;
  overflow-x: auto;
  white-space: pre-wrap;
}

.doc-note {
  margin-top: 12px;
  font-size: 11.5px;
  color: var(--muted);
  line-height: 1.8;
}

@media (max-width: 1180px) {
  .module-grid {
    grid-template-columns: repeat(2, minmax(0, 1fr));
  }

  .doc-grid {
    grid-template-columns: minmax(0, 1fr);
  }
}

@media (max-width: 860px) {
  .module-grid {
    grid-template-columns: 1fr;
  }

  .endpoint {
    grid-template-columns: 56px minmax(0, 1fr);
  }

  .endpoint .desc {
    grid-column: 1 / -1;
    padding-left: 68px;
  }
}
</style>
