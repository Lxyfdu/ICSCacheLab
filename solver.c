/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

void solve(void)
{
    int b = 3, s, E, lo = 1, hi = 16, n, all, hit, lru = 1, fifo = 1, policy = POLICY_LRU, wa;
    uint32_t step;

    // 从最小块大小开始试探，第一个缺失的偏移就是块大小
    cache_flush();
    cache_load(0);
    while (b < 7 && cache_load(1u << b))
        b++;

    // 按最大可能组数跨步，让所有测试块落入同一组
    step = 1u << (b + 9);
    while (lo < hi)
    {
        n = (lo + hi + 1) / 2;
        cache_flush();
        for (int i = 0; i < n; i++)
            cache_load(i * step);
        // 全部回读命中，说明这一组至少能容纳 n 个块
        all = 1;
        for (int i = 0; i < n && all; i++)
            all = cache_load(i * step);
        if (all)
            lo = n;
        else
            hi = n - 1;
    }
    E = lo;

    // 用 E+1 个块寻找首次出现组冲突的跨步
    for (s = 1; s <= 9; s++)
    {
        step = 1u << (b + s);
        cache_flush();
        for (int i = 0; i <= E; i++)
            cache_load(i * step);
        all = 1;
        for (int i = 0; i <= E && all; i++)
            all = cache_load(i * step);
        if (!all)
            break;
    }

    // 空缓存中先写后读，用读命中判断写缺失是否调入该块
    cache_flush();
    cache_store(0);
    wa = cache_load(0);

    // 填满一组，再访问第一个块，使 LRU 和 FIFO 选择不同的替换对象
    if (E > 1)
    {
        for (int t = 0; t < 256 && (lru || fifo); t++)
            for (int p = 0; p < 2; p++)
            {
                cache_flush();
                for (int i = 0; i < E; i++)
                    cache_load(i * step);
                cache_load(0);
                cache_load(E * step);
                // 每次重建状态后只回读一个块，避免缺失后的调入影响下一次判断
                hit = cache_load(p * step);
                if (hit != (p == 0))
                    lru = 0;
                if (hit != (p == 1))
                    fifo = 0;
            }
        if (fifo)
            policy = POLICY_FIFO;
        else if (!lru)
            policy = POLICY_RANDOM;
    }

    // 汇总全部参数，每个缓存只报告一次
    report(b, s, E, policy, wa);
}
