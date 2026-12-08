/*
 * solver.c - Cache Lab Bonus: reverse-engineer a mystery cache.
 *
 * Probes use block indices that are multiples of 1024.  Since s <= 9,
 * 1024 = 2^10 is a multiple of 2^s, so every such block lives in set 0
 * no matter what s is.  This lets us isolate one set without knowing s.
 */
#include "solver.h"

#define FSTRIDE 1024u   /* block stride that always lands in set 0 */

void solve(void)
{
    int b = 0;
    int s = 1;
    int E = 1;
    int policy = POLICY_LRU;
    int write_allocate;
    int k, m, i, t;
    int hits, hitcnt, misscnt;

    /* ---- b: first power-of-two byte offset past block 0 ---- */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /*
     * ---- E: fill set 0 with m distinct blocks, then read them back in
     * reverse.  If m <= E every line is resident and all m reads hit;
     * if m > E at least one block is gone and the hit count stays below
     * m.  The largest m with exactly m hits is E (any policy).
     */
    for (m = 1; m <= 20; m++) {
        cache_flush();
        for (i = 0; i < m; i++)
            cache_load(((uint32_t)(i * (int)FSTRIDE)) << b);
        hits = 0;
        for (i = m - 1; i >= 0; i--)
            hits += cache_load(((uint32_t)(i * (int)FSTRIDE)) << b);
        if (hits == m)
            E = m;
    }

    /*
     * ---- s: block 2^k joins set 0 exactly when 2^k is a multiple of
     * 2^s, i.e. when k >= s.  Fill set 0 with E blocks, probe one test
     * block, then reload the fill blocks.  A set-0 test block evicts a
     * fill block, so fewer than E reloads hit; otherwise all E hit.
     */
    for (k = 1; k <= 9; k++) {
        cache_flush();
        for (i = 0; i < E; i++)
            cache_load(((uint32_t)(i * (int)FSTRIDE)) << b);
        cache_load(((uint32_t)(1u << k)) << b);
        hits = 0;
        for (i = E - 1; i >= 0; i--)
            hits += cache_load(((uint32_t)(i * (int)FSTRIDE)) << b);
        if (hits < E) {
            s = k;
            break;
        }
    }

    /*
     * ---- policy: fill set 0, touch block 0 again, then insert a new
     * block.  LRU evicts an older block and keeps block 0; FIFO evicts
     * block 0; RANDOM sometimes keeps it.  Repeat to expose RANDOM.
     */
    if (E > 1) {
        hitcnt = 0;
        misscnt = 0;
        for (t = 0; t < 300; t++) {
            cache_flush();
            for (i = 0; i < E; i++)
                cache_load(((uint32_t)(i * (int)FSTRIDE)) << b);
            cache_load(0);
            cache_load(((uint32_t)(E * (int)FSTRIDE)) << b);
            if (cache_load(0))
                hitcnt++;
            else
                misscnt++;
        }
        if (misscnt == 0)
            policy = POLICY_LRU;
        else if (hitcnt == 0)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    /* ---- write_allocate: a store miss followed by a load ---- */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0) ? 1 : 0;

    report(b, s, E, policy, write_allocate);
}
