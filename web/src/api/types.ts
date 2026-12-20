export interface Song {
  id: number
  title: string
  artist: string
  releaseDate: number
  durationSec: number
}

export interface IndexSizes {
  hash: number
  avlDate: number
  avlDuration: number
  trieTitleNodes: number
  trieArtistNodes: number
  playlist: number
  history: number
}

export interface Meta {
  dataset: string
  count: number
  loadMs: number
  memoryMb: number
  uptimeSec: number
  serverTime: string
  indexes: IndexSizes
}

export interface DatasetInfo {
  name: string
  rows: number
  bytes: number
  active: boolean
}

export interface DatasetList {
  dataDir: string
  items: DatasetInfo[]
}

export interface SongPage {
  total: number
  offset: number
  limit: number
  sort: string
  items: Song[]
  tookMs: number
}

export interface SongDetail {
  source: string
  tookMs: number
  song: Song
}

export interface RangeResult {
  key: string
  algo: string
  low: number
  high: number
  total: number
  items: Song[]
  truncated: boolean
  tookMs: number
  baselineMs?: number
}

export interface PrefixResult {
  q: string
  algo: string
  total: number
  items: Song[]
  truncated: boolean
  tookMs: number
  baselineMs?: number
}

export interface TopNResult {
  key: string
  algo: string
  n: number
  total: number
  items: Song[]
  tookMs: number
  baselineMs?: number
}

export interface PlaylistState {
  count: number
  empty?: boolean
  items: Song[]
}

export interface PlaylistAction {
  ok: boolean
  message: string
  playlist: PlaylistState | null
}

export interface PlaylistRemoved {
  ok: boolean
  message: string
  count: number
}

export interface HistoryState {
  count: number
  empty: boolean
  items: Song[]
  current: Song | null
}

export interface HistoryPush {
  ok: boolean
  message: string
  current: Song
  count: number
}

export interface HistoryPop {
  ok: boolean
  popped: Song
  current: Song | null
  count: number
}

export interface PerfRow {
  case: string
  scale: number
  operation: string
  avgMs: number
  memoryKb: number
  repeat: number
}

export interface PerfResult {
  scale: string
  items: PerfRow[]
}

export interface PerfLive {
  dataset: string
  count: number
  at: string
  loadMs: number
  hits: number
  items: PerfRow[]
}

export interface BenchItem {
  algo: string
  label: string
  avgMs: number
  items: number
}

export interface BenchResult {
  type: string
  count: number
  results: BenchItem[]
}

export interface OpenApiEndpoint {
  method: string
  path: string
  module: string
  desc: string
}

export interface OpenApiModule {
  id: string
  name: string
  file: string
  owner: string
  functions: string
}

export interface OpenApiDoc {
  endpoints: OpenApiEndpoint[]
  modules: OpenApiModule[]
}

export interface Health {
  status: string
  dataset: string
  count: number
}

export interface HashProbe {
  ok: boolean
  id: number
  title: string
  removeMs: number
  insertMs: number
  sizeBefore: number
  sizeAfter: number
}

export interface MusicResolve {
  ok: boolean
  source?: string
  preview?: boolean
  rid?: string
  url?: string
  title?: string
  artist?: string
  message?: string
}

export interface MusicCover {
  ok: boolean
  cover?: string
  message?: string
}

export interface MusicLyric {
  ok: boolean
  lyric?: string
  message?: string
}
