# Hand-written EE assembly in the original (asmdma.s).
# a0 is the packet cursor. The low four bits select a padding sequence.
    .text
    .set noreorder
    .equ DMA_CNT,1
    .equ DMA_NEXT,2
    .equ DMA_REF,3
    .equ DMA_CALL,5
    .equ DMA_RET,6

_align_0:
    jr      $31
    addi    $2,$4,0
    nop
    nop
_align_4:
    sw      $0,0($4)
    sd      $0,4($4)
    jr      $31
    addi    $2,$4,12
_align_8:
    sd      $0,0($4)
    jr      $31
    addi    $2,$4,8
    nop
_align_12:
    sw      $0,0($4)
    jr      $31
    addi    $2,$4,4
    nop

# Pad VIF words to the next quadword.
    .globl vpVifAlign128
    .ent vpVifAlign128
vpVifAlign128:
    lui     $9,%hi(_align_0)
    andi    $8,$4,15
    addi    $9,$9,%lo(_align_0)
    sll     $8,$8,2
    add     $9,$9,$8
    jr      $9
    nop
    .end vpVifAlign128

# Start a CNT tag with two VIF words.
    .globl vpDmaTag_CntEx
    .ent vpDmaTag_CntEx
vpDmaTag_CntEx:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_CNT
    sll     $9,$9,28
    pextlw  $9,$5,$9
    pextlw  $10,$6,$0
    pextlw  $9,$10,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_CntEx

# Start a CALL tag with two VIF words.
    .globl vpDmaTag_CallEx
    .ent vpDmaTag_CallEx
vpDmaTag_CallEx:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_CALL
    sll     $9,$9,28
    pextlw  $9,$6,$9
    pextlw  $10,$7,$5
    pextlw  $9,$10,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_CallEx

# Start a CALL tag.
    .globl vpDmaTag_Call
    .ent vpDmaTag_Call
vpDmaTag_Call:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_CALL
    sll     $9,$9,28
    pextlw  $9,$5,$9
    pcpyld  $9,$0,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_Call

# Start a REF tag with two VIF words.
    .globl vpDmaTag_RefEx
    .ent vpDmaTag_RefEx
vpDmaTag_RefEx:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_REF
    sll     $9,$9,28
    pextlw  $9,$6,$9
    pextlw  $10,$7,$5
    pextlw  $9,$10,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_RefEx

# Start a RET tag.
    .globl vpDmaTag_Ret
    .ent vpDmaTag_Ret
vpDmaTag_Ret:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_RET
    sll     $9,$9,28
    pextlw  $9,$0,$9
    pcpyld  $9,$0,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_Ret

# Start a RET tag with two VIF words.
    .globl vpDmaTag_RetEx
    .ent vpDmaTag_RetEx
vpDmaTag_RetEx:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_RET
    sll     $9,$9,28
    pextlw  $9,$5,$9
    pextlw  $10,$6,$0
    pextlw  $9,$10,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_RetEx

# Start a NEXT tag.
    .globl vpDmaTag_Next
    .ent vpDmaTag_Next
vpDmaTag_Next:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_NEXT
    sll     $9,$9,28
    pextlw  $9,$5,$9
    pcpyld  $9,$0,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_Next

# Start a NEXT tag with two VIF words.
    .globl vpDmaTag_NextEx
    .ent vpDmaTag_NextEx
vpDmaTag_NextEx:
    lui     $8,%hi(vpdmatag_curr)
    sw      $4,%lo(vpdmatag_curr)($8)
    addiu   $9,$0,DMA_NEXT
    sll     $9,$9,28
    pextlw  $9,$6,$9
    pextlw  $10,$7,$5
    pextlw  $9,$10,$9
    sq      $9,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_NextEx

# Append an entire DMA tag.
    .globl vpDmaTag_Copy
    .ent vpDmaTag_Copy
vpDmaTag_Copy:
    lq      $8,0($5)
    sq      $8,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_Copy

# Copy a tag with a new address.
    .globl vpDmaTag_RepointCopy
    .ent vpDmaTag_RepointCopy
vpDmaTag_RepointCopy:
    lq      $8,0($5)
    pextlw  $9,$6,$8
    pcpyud  $8,$8,$8
    pcpyld  $8,$8,$9
    sq      $8,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_RepointCopy

# Keep the VIF words and replace the low doubleword.
    .globl vpDmaTag_ChangeCopy
    .ent vpDmaTag_ChangeCopy
vpDmaTag_ChangeCopy:
    ld      $8,8($5)
    pextlw  $9,$7,$6
    pcpyld  $8,$8,$9
    sq      $8,0($4)
    jr      $31
    addiu   $2,$4,16
    .end vpDmaTag_ChangeCopy
    .size vpDmaTag_ChangeCopy, . - vpDmaTag_ChangeCopy

# The close targets are spaced 64 bytes apart. Each patches QWC.
    .macro finish_tag bytes
    addi    $2,$4,\bytes
    subu    $9,$2,$8
    srl     $9,$9,4
    addi    $9,$9,-1
    sh      $9,0($8)
    jr      $31
    nop
    .endm

    .ent _close_0
_close_0:
    finish_tag 0
    .space 36
    .end _close_0
_close_4:
    sw      $0,0($4)
    sd      $0,4($4)
    finish_tag 12
    .space 28
_close_8:
    sd      $0,0($4)
    finish_tag 8
    .space 32
_close_12:
    sw      $0,0($4)
    finish_tag 4

# Dispatch to the appropriate padding and tag length routine.
    .globl vpDmaTag_Close
    .ent vpDmaTag_Close
vpDmaTag_Close:
    lui     $8,%hi(vpdmatag_curr)
    lwu     $8,%lo(vpdmatag_curr)($8)
    lui     $9,%hi(_close_0)
    andi    $10,$4,15
    addi    $9,$9,%lo(_close_0)
    sll     $10,$10,4
    add     $9,$9,$10
    jr      $9
    .end vpDmaTag_Close

# Pad VIF words to a doubleword. The first instruction also runs in the preceding jump delay slot.
    .globl vpVifAlign64
    .ent vpVifAlign64
vpVifAlign64:
    add     $2,$4,$0
    andi    $8,$2,7
    nop
    beq     $0,$8,2f
    nop
1:
    sw      $0,0($2)
    addiu   $2,$2,4
    andi    $8,$2,7
    nop
    nop
    bne     $0,$8,1b
    nop
2:
    jr      $31
    nop
    .end vpVifAlign64

    .set reorder
