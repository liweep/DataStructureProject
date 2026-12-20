import type {
  BenchResult,
  DatasetList,
  HashProbe,
  Health,
  HistoryPop,
  HistoryPush,
  HistoryState,
  Meta,
  MusicCover,
  MusicLyric,
  MusicResolve,
  OpenApiDoc,
  PerfLive,
  PerfResult,
  PlaylistAction,
  PlaylistRemoved,
  PlaylistState,
  PrefixResult,
  RangeResult,
  SongDetail,
  SongPage,
  TopNResult
} from './types'

const BASE = import.meta.env.VITE_API_BASE ?? ''

export class ApiError extends Error {
  code: number
  status: number

  constructor(message: string, code: number, status: number) {
    super(message)
    this.name = 'ApiError'
    this.code = code
    this.status = status
  }
}

type QueryValue = string | number | boolean | undefined | null

function buildQuery(params: Record<string, QueryValue>): string {
  const search = new URLSearchParams()

  Object.entries(params).forEach(([key, value]) => {
    if (value === undefined || value === null || value === '') {
      return
    }
    search.set(key, String(value))
  })

  const text = search.toString()
  return text ? `?${text}` : ''
}

async function request<T>(path: string, init?: RequestInit): Promise<T> {
  let response: Response

  try {
    response = await fetch(BASE + path, {
      headers: { 'Content-Type': 'application/json' },
      ...init
    })
  } catch {
    throw new ApiError('无法连接后端服务，请确认 ds_server 已启动', -100, 0)
  }

  let payload: unknown = null
  try {
    payload = await response.json()
  } catch {
    throw new ApiError('后端返回了无法解析的响应', -101, response.status)
  }

  const body = payload as { error?: { code?: number; message?: string } }
  if (body && body.error) {
    throw new ApiError(
      body.error.message ?? '请求失败',
      body.error.code ?? -1,
      response.status
    )
  }

  return payload as T
}

function post<T>(path: string, body: Record<string, unknown>): Promise<T> {
  return request<T>(path, { method: 'POST', body: JSON.stringify(body) })
}

export const api = {
  health: () => request<Health>('/api/health'),

  meta: () => request<Meta>('/api/meta'),

  datasets: () => request<DatasetList>('/api/datasets'),

  activateDataset: (name: string) => post<Meta>('/api/datasets/activate', { name }),

  songs: (params: {
    offset?: number
    limit?: number
    keyword?: string
    artist?: string
    sort?: string
    order?: 'asc' | 'desc'
  }) => request<SongPage>(`/api/songs${buildQuery(params)}`),

  song: (id: number) => request<SongDetail>(`/api/songs/${id}`),

  hashProbe: (id: number) =>
    request<HashProbe>(`/api/hash/probe/${id}`, { method: 'DELETE' }),

  avlFind: (key: string, value: number, id: number) =>
    request<SongDetail>(`/api/avl/find${buildQuery({ key, value, id })}`),

  range: (params: {
    key: string
    low: number
    high: number
    algo?: 'avl' | 'linear'
    compare?: boolean
    limit?: number
  }) => request<RangeResult>(`/api/range${buildQuery(params)}`),

  prefix: (params: {
    q: string
    algo?: 'trie' | 'linear'
    compare?: boolean
    limit?: number
  }) => request<PrefixResult>(`/api/prefix${buildQuery(params)}`),

  topn: (params: {
    key: string
    n: number
    algo?: 'heap' | 'sort'
    compare?: boolean
  }) => request<TopNResult>(`/api/topn${buildQuery(params)}`),

  playlist: () => request<PlaylistState>('/api/playlist'),

  playlistAppend: (id: number) => post<PlaylistAction>('/api/playlist', { action: 'append', id }),

  playlistInsert: (id: number, position: number) =>
    post<PlaylistAction>('/api/playlist', { action: 'insert', id, position }),

  playlistRemove: (id: number) =>
    request<PlaylistRemoved>(`/api/playlist/${id}`, { method: 'DELETE' }),

  playlistClear: () => request<PlaylistRemoved>('/api/playlist', { method: 'DELETE' }),

  history: () => request<HistoryState>('/api/history'),

  historyPlay: (id: number) => post<HistoryPush>('/api/history', { id }),

  historyBack: () => request<HistoryPop>('/api/history', { method: 'DELETE' }),

  perf: (scale: '1k' | '10k' | '100k') => request<PerfResult>(`/api/perf${buildQuery({ scale })}`),

  perfLive: () => request<PerfLive>('/api/perf/live'),

  bench: (
    type: 'lookup' | 'range' | 'prefix' | 'topn',
    extra: Record<string, QueryValue> = {}
  ) => request<BenchResult>(`/api/bench${buildQuery({ type, ...extra })}`),

  resolveMusic: (title: string, artist: string) =>
    request<MusicResolve>(`/api/music/resolve${buildQuery({ title, artist })}`),

  musicCover: (title: string, artist: string) =>
    request<MusicCover>(`/api/music/cover${buildQuery({ title, artist })}`),

  musicLyric: (title: string, artist: string) =>
    request<MusicLyric>(`/api/music/lyric${buildQuery({ title, artist })}`),

  openapi: () => request<OpenApiDoc>('/api/openapi')
}
