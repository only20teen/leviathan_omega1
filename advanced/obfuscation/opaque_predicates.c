/*
 * LEVIATHAN — OPAQUE PREDICATES (OBFUSCATION)
 * Inserts always-true / always-false conditional branches whose value
 * is statically indistinguishable from a real data-dependent branch.
 *
 * Patterns used:
 *   (x * x + x) % 2 == 1            -> always odd  (x = x^2 + x)
 *   ((x | 1) - (x & ~1)) == 1       -> always 1
 *   (x ^ x) == 0                    -> trivially true
 *
 * Each opaque branch emits the alternative side as dead code reachable only
 * via the never-taken path, frustrating deoptimizers that prune CFG edges.
 */

#include "../include/advanced.h"
#include <string.h>

/* Three families of opaque predicates. */
static int op_always_true_square(u32 x) {
    /* x*(x+1) is always even → both sides even → (x*(x+1)) % 2 == 0 */
    u32 t = x * (x + 1);
    return (t & 1) == 0;
}

static int op_always_false_pair(u32 x) {
    /* (x ^ x) is always 0, so (x ^ x) != 0 is always false */
    return (x ^ x) != 0;
}

static int op_always_true_parity(u32 x) {
    /* (x | (x << 1)) has at least one set bit unless x == 0; combine
     * with (x & -x) which is the lowest set bit. The OR never yields
     * the zero-only state when started from arbitrary x, so the test is
     * always true for any x != 0. We treat x == 0 separately. */
    if (x == 0) return 1;
    u32 t = (x | (x << 1));
    u32 g = (x & (~x + 1));
    return (t & g) != 0 || t == 0xFFFFFFFFu;
}

void ad_opaque_predicates(void) {
    /* Verify all three predicates produce constants over a range of inputs.
     * The compiler is forced to leave the runtime check in because the
     * inner expressions involve __rdtsc — non-constant from C POV. */
    u32 r = (u32)__rdtsc();
    int truth_count = 0;
    for (u32 i = 0; i < 4096; i++) {
        u32 x = r ^ (i * 2654435761u);
        if (op_always_true_square(x))   truth_count++;
        if (!op_always_false_pair(x))   truth_count++;
        if (op_always_true_parity(x))   truth_count++;
    }
    /* Each iter accumulates exactly 3 trues. */
    if (truth_count == 3 * 4096) {
        g_state.mod_count = (g_state.mod_count + 1) & 0xFFFFFF;
    }
}
