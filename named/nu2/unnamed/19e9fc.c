/* nu2.ps2/numath/numath.s, from .mdebug file descriptor 56. */
#include "nu2.h"

/* Original hand-written EE floating-point entry points. Each occupies
 * three words, with the arithmetic before the return and its delay slot.
 * The accumulator persists across calls. The prototypes are in nu2.h. */
#define FPU_LEAF(name, operation) \
    __asm__(".text\n"                   \
            ".set noreorder\n"          \
            ".globl " #name "\n"        \
            ".ent " #name "\n"          \
            #name ":\n"                 \
            "    " operation "\n"       \
            "    jr $31\n"              \
            "    nop\n"                 \
            ".end " #name "\n"          \
            ".set reorder\n")

/* EE assembly. Return the square root of x. */
FPU_LEAF(NuFsqrt, "sqrt.s $f0, $f12");

/* EE assembly. Return x divided by the square root of y. */
FPU_LEAF(NuFrsqrt, "rsqrt.s $f0, $f12, $f13");

/* EE assembly. Set ACC to x + y. */
FPU_LEAF(NuFadda, "adda.s $f12, $f13");

/* EE assembly. Set ACC to x - y. */
FPU_LEAF(NuFsuba, "suba.s $f12, $f13");

/* EE assembly. Set ACC to x * y. */
FPU_LEAF(NuFmula, "mula.s $f12, $f13");

/* EE assembly. Return ACC + x * y, leaving ACC intact. */
FPU_LEAF(NuFmadd, "madd.s $f0, $f12, $f13");

/* EE assembly. Add x * y to ACC. */
FPU_LEAF(NuFmadda, "madda.s $f12, $f13");

/* EE assembly. Subtract x * y from ACC. */
FPU_LEAF(NuFmsuba, "msuba.s $f12, $f13");
