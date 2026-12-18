import type { Song } from '@/api/types'
import { usePlayerStore } from '@/stores/player'

/* 列表页共用的歌曲操作，避免每个视图重复写 void player.xxx() */
export function useSongActions() {
  const player = usePlayerStore()

  function play(song: Song) {
    void player.play(song.id)
  }

  function add(song: Song) {
    void player.addToPlaylist(song.id)
  }

  function playAll(songs: Song[]) {
    void player.playAll(songs)
  }

  return { player, play, add, playAll }
}
