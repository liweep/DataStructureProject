/* LRC 歌词解析：逐行取时间轴，供播放页滚动高亮 */

export interface LyricLine {
  time: number
  text: string
}

const STAMP = /^\[(\d{1,2}):(\d{2})(?:[.:](\d{1,3}))?\]/

function toSeconds(minutes: string, seconds: string, fraction?: string): number {
  const frac = fraction ? Number(fraction.padEnd(3, '0').slice(0, 3)) / 1000 : 0

  return Number(minutes) * 60 + Number(seconds) + frac
}

export function parseLrc(raw: string): LyricLine[] {
  if (!raw) {
    return []
  }

  const lines: LyricLine[] = []

  raw.split(/\r?\n/).forEach((row) => {
    let rest = row.trim()
    const stamps: number[] = []
    let match = rest.match(STAMP)

    while (match) {
      stamps.push(toSeconds(match[1], match[2], match[3]))
      rest = rest.slice(match[0].length).trim()
      match = rest.match(STAMP)
    }

    if (stamps.length === 0 || rest === '') {
      return
    }
    stamps.forEach((time) => lines.push({ time, text: rest }))
  })

  return lines.sort((a, b) => a.time - b.time)
}

/* 二分查找当前应高亮的行；seconds 略微提前，视觉上更跟手 */
export function activeLineIndex(lines: LyricLine[], seconds: number): number {
  let low = 0
  let high = lines.length - 1
  let found = -1

  while (low <= high) {
    const mid = (low + high) >> 1

    if (lines[mid].time <= seconds + 0.15) {
      found = mid
      low = mid + 1
    } else {
      high = mid - 1
    }
  }
  return found
}

export interface ParsedLyrics {
  lines: LyricLine[]
  /* 是否带时间轴；纯文本歌词只能静态展示 */
  timed: boolean
}

/* 优先按 LRC 解析；没有时间轴就退化成纯文本行，保证"有歌词就能显示" */
export function parseLyrics(raw: string): ParsedLyrics {
  const timed = parseLrc(raw)

  if (timed.length > 0) {
    return { lines: timed, timed: true }
  }

  const plain = raw
    .split(/\r?\n/)
    .map((row) => row.trim())
    .filter((row) => row !== '')
    .map((text) => ({ time: -1, text }))

  return { lines: plain, timed: false }
}
