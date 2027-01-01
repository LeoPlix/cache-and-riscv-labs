.data
q:      .word 2,-1,3,0,1,-2,4,1
k:      .word 1,3,-2,4,0,1,2,-1
result:  .word 0
.text
main:
    la a0,q
    la a1,k
    li a2,8
    jal ra,kernel
    la t0,result
    sw a0,0(t0)
    li a7,10
    ecall

kernel:
    mv t5,a0
    li a0,0
    srli t4,a2,3
    beq t4,zero,rem
    slli t4,t4,5
    add t4,t5,t4
loop:
    lw t0,0(t5)
    lw t1,0(a1)
    lw t2,4(t5)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    lw t0,8(t5)
    lw t1,8(a1)
    lw t2,12(t5)
    lw t3,12(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    lw t0,16(t5)
    lw t1,16(a1)
    lw t2,20(t5)
    lw t3,20(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    lw t0,24(t5)
    lw t1,24(a1)
    lw t2,28(t5)
    lw t3,28(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    addi t5,t5,32
    addi a1,a1,32
    bne t5,t4,loop
rem:
    andi t4,a2,7
    beq t4,zero,done
tail4:
    andi t4,a2,4
    beq t4,zero,tail2
    lw t0,0(t5)
    lw t1,0(a1)
    lw t2,4(t5)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    lw t0,8(t5)
    lw t1,8(a1)
    lw t2,12(t5)
    lw t3,12(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    addi t5,t5,16
    addi a1,a1,16
tail2:
    andi t4,a2,2
    beq t4,zero,tail1
    lw t0,0(t5)
    lw t1,0(a1)
    lw t2,4(t5)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a0,a0,t0
    add a0,a0,t2
    addi t5,t5,8
    addi a1,a1,8
tail1:
    andi t4,a2,1
    beq t4,zero,done
    lw t0,0(t5)
    lw t1,0(a1)
    mul t0,t0,t1
    add a0,a0,t0
done:
    ret