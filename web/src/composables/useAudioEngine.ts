import { ref } from 'vue'

/*
 * 音频引擎：把原本混在 player store 里的 <audio> 细节收敛到这里。
 * 对外只暴露「开始播放 / 暂停 / 继续 / 定位 / 停止」与两个只读状态。
 */

export interface AudioHandlers {
  onTime: (seconds: number) => void
  onEnded: () => void
  onPlay: () => void
  onPause: () => void
}

let audio: HTMLAudioElement | null = null
let handlers: AudioHandlers | null = null
let suppressPause = false
let generation = 0

/* 是否真的拿到了在线音频；false 时播放器退回按时长模拟 */
export const realAudio = ref(false)
/* 真实音频时长（秒），解析出 metadata 后才有值 */
export const audioDuration = ref(0)

function ensureAudio(): HTMLAudioElement {
  if (audio) {
    return audio
  }

  const element = new Audio()

  element.preload = 'auto'
  element.style.display = 'none'
  if (typeof document !== 'undefined' && document.body) {
    document.body.appendChild(element)
  }

  element.addEventListener('timeupdate', () => {
    if (realAudio.value) {
      handlers?.onTime(element.currentTime)
    }
  })
  element.addEventListener('loadedmetadata', () => {
    if (Number.isFinite(element.duration)) {
      audioDuration.value = element.duration
    }
  })
  element.addEventListener('ended', () => handlers?.onEnded())
  element.addEventListener('play', () => {
    if (realAudio.value) {
      handlers?.onPlay()
    }
  })
  element.addEventListener('pause', () => {
    /* 切歌时换 src 也会触发 pause，此时不能把状态改成暂停 */
    if (suppressPause || !realAudio.value) {
      return
    }
    handlers?.onPause()
  })

  audio = element
  return element
}

export function bindAudioHandlers(next: AudioHandlers) {
  handlers = next
}

export async function startAudio(url: string): Promise<boolean> {
  const token = (generation += 1)
  const element = ensureAudio()

  suppressPause = true
  realAudio.value = true
  element.src = url

  try {
    await element.play()
  } catch {
    if (token === generation) {
      stopAudio()
    }
    return false
  }

  if (token !== generation) {
    return false
  }
  suppressPause = false
  return true
}

export function pauseAudio() {
  audio?.pause()
}

export async function resumeAudio(): Promise<boolean> {
  if (!audio) {
    return false
  }
  try {
    await audio.play()
    return true
  } catch {
    return false
  }
}

export function seekAudio(seconds: number) {
  if (audio) {
    audio.currentTime = seconds
  }
}

export function stopAudio() {
  generation += 1
  if (audio) {
    audio.pause()
    audio.removeAttribute('src')
    audio.load()
  }
  realAudio.value = false
  audioDuration.value = 0
}
