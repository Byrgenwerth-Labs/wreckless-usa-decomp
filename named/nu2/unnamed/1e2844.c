#include "nu3d.h"

/* Link the next free DMA tag to the stream and advance its tail unless adjacent.
 * Original hand assembly (guess): isolated four-byte aligned entry, trapping
 * addi, explicit return delay slots and only t0-t2 as scratch registers.
 * Hand-written assembly in the original. */
asm(
    ".text\n"
    ".set noreorder\n"
    ".globl NuRndrStreamLink\n"
    ".ent NuRndrStreamLink\n"
    "NuRndrStreamLink:\n"
    "lw $8, 0($4)\n"
    "lui $9, %hi(rndrstream_free)\n"
    "beqz $8, 1f\n"
    " lw $9, %lo(rndrstream_free)($9)\n"
    "lw $8, 4($4)\n"
    "addi $10, $9, -16\n"
    "sw $9, 4($8)\n"
    "beq $10, $8, 2f\n"
    " nop\n"
    "jr $31\n"
    " sw $9, 4($4)\n"
    "nop\n"
    "1:\n"
    "sw $9, 0($4)\n"
    "lw $8, 4($4)\n"
    "addi $10, $9, -16\n"
    "beq $10, $8, 2f\n"
    " nop\n"
    "sw $9, 4($4)\n"
    "2:\n"
    "jr $31\n"
    " nop\n"
    ".end NuRndrStreamLink\n"
    ".set reorder\n"
);
