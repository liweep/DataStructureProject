import { createRouter, createWebHistory } from 'vue-router'

const router = createRouter({
  history: createWebHistory(),
  scrollBehavior: () => ({ top: 0 }),
  routes: [
    {
      path: '/',
      name: 'overview',
      component: () => import('@/views/OverviewView.vue'),
      meta: { title: '概览', subtitle: '曲库规模、索引健康度与数据源状态' }
    },
    {
      path: '/songs',
      name: 'songs',
      component: () => import('@/views/SongsView.vue'),
      meta: { title: '曲库', subtitle: '分页浏览 2.7 万首歌曲，按编号精确查询' }
    },
    {
      path: '/search',
      name: 'search',
      component: () => import('@/views/SearchView.vue'),
      meta: { title: '检索实验室', subtitle: 'Trie 前缀检索、AVL 区间筛选与复合键定位' }
    },
    {
      path: '/topn',
      name: 'topn',
      component: () => import('@/views/TopNView.vue'),
      meta: { title: 'Top-N 榜单', subtitle: '小顶堆与全排序的排行榜对比' }
    },
    {
      path: '/playlist',
      name: 'playlist',
      component: () => import('@/views/PlaylistView.vue'),
      meta: { title: '播放列表', subtitle: '双向链表维护的播放队列，支持追加、插入与删除' }
    },
    {
      path: '/history',
      name: 'history',
      component: () => import('@/views/HistoryView.vue'),
      meta: { title: '播放历史', subtitle: '顺序栈维护的播放轨迹，后进先出回退' }
    },
    {
      path: '/perf',
      name: 'perf',
      component: () => import('@/views/PerfView.vue'),
      meta: { title: '性能实证', subtitle: '三档规模实测数据与实时基准' }
    },
    {
      path: '/api',
      name: 'api',
      component: () => import('@/views/ApiView.vue'),
      meta: { title: '接口文档', subtitle: 'REST 接口与 C 语言模块函数映射' }
    },
    { path: '/:pathMatch(.*)*', redirect: '/' }
  ]
})

export default router
