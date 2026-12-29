/* nu2.ps2/nu3d/nucamvu0.s, from .mdebug file descriptor 61. */
#include "nuclip.h"

/* Hand-written VU0 macro mode routines. The original retains local labels
 * such as loadscreenmul and lqc2safe3_aligned0. The two clip matrices
 * stay in vf1..vf4 and vf5..vf8 between calls. General registers $4..$6
 * hold the arguments, $8..$11 are temporaries and $2 is the result. */
#define VU_ENTRY(name)       \
    ".text\n"                \
    ".set noreorder\n"       \
    ".globl " #name "\n"     \
    ".ent " #name "\n"       \
    #name ":\n"
#define VU_END(name)         \
    ".end " #name "\n"       \
    ".set reorder\n"

/* Multiply a row vector by a matrix. Supply vf0 for the last component
 * to transform a three-component position with an implicit w of one. */
#define TRANSFORM(dst, src, wsrc, row0, row1, row2, row3) \
    "vmulax.xyzw ACC, " row0 ", " src "x\n"               \
    "vmadday.xyzw ACC, " row1 ", " src "y\n"              \
    "vmaddaz.xyzw ACC, " row2 ", " src "z\n"              \
    "vmaddw.xyzw " dst ", " row3 ", " wsrc "w\n"

#define LOAD_MATRIX(base, row0, row1, row2, row3) \
    "lqc2 " row0 ",  0(" base ")\n"               \
    "lqc2 " row1 ", 16(" base ")\n"               \
    "lqc2 " row2 ", 32(" base ")\n"               \
    "lqc2 " row3 ", 48(" base ")\n"

#define WORLD_ROW(dst, src) \
    TRANSFORM(dst, src, src, "$vf13", "$vf14", "$vf15", "$vf16")

#define LOAD_CLIP_MATRIX(label, base, row0, row1, row2, row3) \
    "beqz " base ", load" label "end\n"                       \
    " nop\n"                                                  \
    "bnez $6, load" label "mul\n"                             \
    " nop\n"                                                  \
    LOAD_MATRIX(base, row0, row1, row2, row3)                 \
    "j load" label "end\n"                                    \
    " nop\n"                                                  \
    "load" label "mul:\n"                                     \
    LOAD_MATRIX(base, "$vf13", "$vf14", "$vf15", "$vf16")    \
    WORLD_ROW(row0, "$vf9")                                   \
    WORLD_ROW(row1, "$vf10")                                  \
    WORLD_ROW(row2, "$vf11")                                  \
    WORLD_ROW(row3, "$vf12")                                  \
    "load" label "end:\n"

/* VU0 assembly. Load each supplied clip matrix, optionally premultiplying
 * by the world matrix. A null clip matrix preserves that register bank. */
__asm__(VU_ENTRY(NuCameraInitClipTestVU0)
    "beqz $6, loadworldend\n"
    " nop\n"
    LOAD_MATRIX("$6", "$vf9", "$vf10", "$vf11", "$vf12")
    "loadworldend:\n"
    LOAD_CLIP_MATRIX("screen", "$4", "$vf1", "$vf2", "$vf3", "$vf4")
    LOAD_CLIP_MATRIX("scissor", "$5", "$vf5", "$vf6", "$vf7", "$vf8")
    "jr $31\n"
    " nop\n"
    VU_END(NuCameraInitClipTestVU0));

#define SCREEN(dst, src, wsrc) \
    TRANSFORM(dst, src, wsrc, "$vf1", "$vf2", "$vf3", "$vf4")
#define SCISSOR(dst, src, wsrc) \
    TRANSFORM(dst, src, wsrc, "$vf5", "$vf6", "$vf7", "$vf8")
#define CLIP(src) "vclipw.xyz " src ", " src "w\n"

/* vi18 shifts in six flags per clip. Keep the union ($8) of the most
 * recent test and intersection ($9) of either that test or the prior
 * test when processing both matrices. */
#define SINGLE_PLANES "0x003f"
#define PREVIOUS_PLANES "0x0fc0"
#define RESET_FLAGS(mask)          \
    "addi $8, $0, 0\n"            \
    "addi $9, $0, " mask "\n"
#define MERGE_FLAGS                \
    "or $8, $8, $11\n"            \
    "and $9, $9, $11\n"
#define READ_FLAGS                 \
    "cfc2 $11, $vi18\n"           \
    MERGE_FLAGS
#define RETURN_FLAGS               \
    "or $2, $8, $9\n"             \
    "jr $31\n"                    \
    " andi $2, $2, 0x3f3f\n"
#define NEXT_POINT                 \
    "lqc2 $vf9, 0($4)\n"          \
    "addi $4, $4, 16\n"

/* The original pipelines a fetch of the next aligned point even on
 * the last iteration. Three VU nops separate the fetch and flag read. */
#define POINT_LOOP(label, mask, tests) \
    NEXT_POINT                         \
    "addi $5, $5, -1\n"               \
    RESET_FLAGS(mask)                  \
    label ":\n"                        \
    tests                              \
    NEXT_POINT                         \
    "vnop\nvnop\nvnop\n"              \
    READ_FLAGS                         \
    "bgtzl $5, " label "\n"           \
    " addi $5, $5, -1\n"              \
    "sll $8, $8, 8\n"

/* VU0 assembly. Return the union and intersection of screen clip flags. */
__asm__(VU_ENTRY(NuCameraScreenTestPointsVU0)
    POINT_LOOP("screentestloop", SINGLE_PLANES,
               SCREEN("$vf10", "$vf9", "$vf9")
               CLIP("$vf10"))
    RETURN_FLAGS
    VU_END(NuCameraScreenTestPointsVU0));

/* VU0 assembly. Return the union and intersection of scissor clip flags. */
__asm__(VU_ENTRY(NuCameraScissorTestPointsVU0)
    POINT_LOOP("scissortestloop", SINGLE_PLANES,
               SCISSOR("$vf10", "$vf9", "$vf9")
               CLIP("$vf10"))
    RETURN_FLAGS
    VU_END(NuCameraScissorTestPointsVU0));

/* VU0 assembly. Pack scissor union above screen intersection. */
__asm__(VU_ENTRY(NuCameraClipTestPointsVU0)
    POINT_LOOP("cliptestloop", PREVIOUS_PLANES,
               SCREEN("$vf10", "$vf9", "$vf9")
               SCISSOR("$vf11", "$vf9", "$vf9")
               CLIP("$vf10")
               CLIP("$vf11"))
    "srl $9, $9, 6\n"
    RETURN_FLAGS
    VU_END(NuCameraClipTestPointsVU0));

/* A NUVEC may be only word aligned. Assemble xyz from three words in
 * that case. The later transforms take w from vf0 in both cases. */
#define LQC2SAFE3(dst, base, id)                \
    "andi $8, " base ", 15\n"                  \
    "beql $8, $0, lqc2safe3_aligned" id "\n"   \
    " nop\n"                                   \
    "lwu $8, 0(" base ")\n"                    \
    "lwu $9, 4(" base ")\n"                    \
    "lwu $10, 8(" base ")\n"                   \
    "pextlw $8, $10, $8\n"                     \
    "pextlw $8, $9, $8\n"                      \
    "j lqc2safe3_end" id "\n"                  \
    " qmtc2 $8, " dst "\n"                     \
    "lqc2safe3_aligned" id ":\n"               \
    "lqc2 " dst ", 0(" base ")\n"              \
    "lqc2safe3_end" id ":\n"

#define PROJECT_CORNER(src, screen, scissor) \
    SCREEN(screen, src, "$vf0")              \
    SCISSOR(scissor, src, "$vf0")
#define CLIP_PAIR(screen, scissor) \
    CLIP(screen)                   \
    CLIP(scissor)
#define WAIT_CLIP "vnop\nvnop\nvnop\nvnop\n"

/* VU0 assembly. Form all eight box corners, then test them in both
 * spaces. Pipeline two projections ahead of the clip flag reads. */
__asm__(VU_ENTRY(NuCameraClipTestExtentsVU0)
    LQC2SAFE3("$vf9", "$4", "0")
    LQC2SAFE3("$vf16", "$5", "1")
    RESET_FLAGS(PREVIOUS_PLANES)

    "vsub.xyzw $vf25, $vf16, $vf9\n"
    "vmove.xyzw $vf10, $vf9\n"
    "vmove.xyzw $vf11, $vf9\n"
    "vmove.xyzw $vf12, $vf9\n"
    "vmove.xyzw $vf13, $vf9\n"
    "vmove.xyzw $vf14, $vf9\n"
    "vmove.xyzw $vf15, $vf9\n"
    "vadd.x  $vf10, $vf9, $vf25\n"
    "vadd.y  $vf11, $vf9, $vf25\n"
    "vadd.xy $vf12, $vf9, $vf25\n"
    "vadd.z  $vf13, $vf9, $vf25\n"
    "vadd.xz $vf14, $vf9, $vf25\n"
    "vadd.yz $vf15, $vf9, $vf25\n"

    PROJECT_CORNER("$vf9", "$vf17", "$vf18")
    PROJECT_CORNER("$vf10", "$vf19", "$vf20")
    CLIP_PAIR("$vf17", "$vf18")
    PROJECT_CORNER("$vf11", "$vf21", "$vf22")
    READ_FLAGS
    CLIP_PAIR("$vf19", "$vf20")
    PROJECT_CORNER("$vf12", "$vf23", "$vf24")
    READ_FLAGS
    CLIP_PAIR("$vf21", "$vf22")
    PROJECT_CORNER("$vf13", "$vf17", "$vf18")
    READ_FLAGS
    CLIP_PAIR("$vf23", "$vf24")
    PROJECT_CORNER("$vf14", "$vf19", "$vf20")
    READ_FLAGS
    CLIP_PAIR("$vf17", "$vf18")
    PROJECT_CORNER("$vf15", "$vf21", "$vf22")
    READ_FLAGS
    CLIP_PAIR("$vf19", "$vf20")
    PROJECT_CORNER("$vf16", "$vf23", "$vf24")
    READ_FLAGS

    CLIP_PAIR("$vf21", "$vf22")
    MERGE_FLAGS  /* The original merges the pending flags a second time. */
    WAIT_CLIP
    READ_FLAGS
    CLIP_PAIR("$vf23", "$vf24")
    WAIT_CLIP
    READ_FLAGS

    "sll $8, $8, 8\n"
    "srl $9, $9, 6\n"
    RETURN_FLAGS
    VU_END(NuCameraClipTestExtentsVU0));
