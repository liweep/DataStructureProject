export function formatDate(value: number): string {
  if (!value || value < 19000101) {
    return '—'
  }
  const text = String(value)
  return `${text.slice(0, 4)}-${text.slice(4, 6)}-${text.slice(6, 8)}`
}

export function formatDuration(seconds: number): string {
  if (!seconds || seconds <= 0) {
    return '—'
  }
  const minutes = Math.floor(seconds / 60)
  const rest = seconds % 60
  return `${minutes}:${String(rest).padStart(2, '0')}`
}

export function formatNumber(value: number): string {
  return new Intl.NumberFormat('zh-CN').format(value)
}

export function formatMs(value: number | undefined | null): string {
  if (value === undefined || value === null || Number.isNaN(value)) {
    return '—'
  }
  if (value === 0) {
    return '0 ms'
  }
  if (value < 0.001) {
    return `${(value * 1000).toFixed(1)} µs`
  }
  if (value < 1) {
    return `${value.toFixed(value < 0.1 ? 3 : 2)} ms`
  }
  if (value < 100) {
    return `${value.toFixed(2)} ms`
  }
  return `${value.toFixed(0)} ms`
}

export function speedupText(fast: number, slow: number): string {
  if (!fast || !slow || fast <= 0) {
    return '—'
  }
  const ratio = slow / fast
  if (ratio < 1) {
    return `慢 ${(1 / ratio).toFixed(2)}×`
  }
  if (ratio < 10) {
    return `快 ${ratio.toFixed(2)}×`
  }
  return `快 ${Math.round(ratio)}×`
}

export function formatBytes(bytes: number): string {
  if (!bytes) {
    return '—'
  }
  if (bytes < 1024) {
    return `${bytes} B`
  }
  if (bytes < 1024 * 1024) {
    return `${(bytes / 1024).toFixed(1)} KB`
  }
  return `${(bytes / 1024 / 1024).toFixed(1)} MB`
}

export const SORT_KEY_LABEL: Record<string, string> = {
  release_date: '发行日期',
  duration: '时长',
  duration_sec: '时长',
  id: '编号'
}

export function sortKeyLabel(key: string): string {
  return SORT_KEY_LABEL[key] ?? key
}

export const ALGO_LABEL: Record<string, string> = {
  avl: 'AVL 区间查询',
  linear: '线性扫描',
  trie: 'Trie 前缀检索',
  heap: '小顶堆 Top-N',
  sort: '全排序 Top-N',
  hash: '哈希表查找'
}

export function algoLabel(key: string): string {
  return ALGO_LABEL[key] ?? key
}

/* 本项目无音频文件，播放时跳转 QQ 音乐搜索该歌曲 */
export function qqSearchUrl(title: string, artist: string): string {
  const keyword = `${title} ${artist}`.trim()
  return `https://y.qq.com/n/ryqq/search?w=${encodeURIComponent(keyword)}&t=song`
}
