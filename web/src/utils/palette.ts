/* 按字符串生成稳定的渐变色，用作封面兜底与氛围背景 */

const PRESETS = [
  'linear-gradient(135deg, #2f6bff 0%, #19c3b1 100%)',
  'linear-gradient(135deg, #ff8a5b 0%, #ff5c8a 100%)',
  'linear-gradient(135deg, #7c5cff 0%, #2f6bff 100%)',
  'linear-gradient(135deg, #f5b544 0%, #ef6f4d 100%)',
  'linear-gradient(135deg, #18b6a3 0%, #2f8fff 100%)',
  'linear-gradient(135deg, #e0578c 0%, #7c5cff 100%)'
]

export function hashSeed(seed: string): number {
  let hash = 2166136261

  for (let i = 0; i < seed.length; i += 1) {
    hash ^= seed.charCodeAt(i)
    hash = Math.imul(hash, 16777619)
  }
  return Math.abs(hash)
}

export function gradientOf(seed: string): string {
  return PRESETS[hashSeed(seed) % PRESETS.length]
}

export function initialOf(title: string): string {
  const text = title.trim()

  return text ? text.slice(0, 1).toUpperCase() : '♪'
}
