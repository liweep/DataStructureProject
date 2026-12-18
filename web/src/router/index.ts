import { createRouter, createWebHistory } from 'vue-router'

const router = createRouter({
  history: createWebHistory(),
  scrollBehavior: () => ({ top: 0 }),
  routes: [
    {
      path: '/',
      name: 'overview',
      component: () => import('@/views/OverviewView.vue'),
      meta: { title: '发现' }
    },
    {
      path: '/songs',
      name: 'songs',
      component: () => import('@/views/SongsView.vue'),
      meta: { title: '曲库' }
    },
    {
      path: '/search',
      name: 'search',
      component: () => import('@/views/SearchView.vue'),
      meta: { title: '检索' }
    },
    {
      path: '/topn',
      name: 'topn',
      component: () => import('@/views/TopNView.vue'),
      meta: { title: '榜单' }
    },
    {
      path: '/playlist',
      name: 'playlist',
      component: () => import('@/views/PlaylistView.vue'),
      meta: { title: '播放列表' }
    },
    {
      path: '/history',
      name: 'history',
      component: () => import('@/views/HistoryView.vue'),
      meta: { title: '播放历史' }
    },
    {
      path: '/perf',
      name: 'perf',
      component: () => import('@/views/PerfView.vue'),
      meta: { title: '性能' }
    },
    {
      path: '/api',
      name: 'api',
      component: () => import('@/views/ApiView.vue'),
      meta: { title: '接口' }
    },
    {
      path: '/now-playing',
      name: 'now-playing',
      component: () => import('@/views/NowPlayingView.vue'),
      meta: { title: '正在播放', fullscreen: true }
    },
    { path: '/:pathMatch(.*)*', redirect: '/' }
  ]
})

export default router
