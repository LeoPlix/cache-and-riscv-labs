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

# kernel(q=a0, k=a1, n=a2) -> a0 = low 32 bits of the dot product
# Main loop unrolled 8 times; leftovers handled by blocks of 4, 2 and 1.
# Only caller-saved registers are used (t0-t4, a0-a3), so no stack is needed.
kernel:
    li a3,0              # a3 = sum
    srli t4,a2,3        # t4 = number of full blocks of 8
    beq t4,zero,rem
    slli t4,t4,5        # t4 = bytes covered by the full blocks
    add t4,a0,t4         # t4 = address in q where the main loop stops
loop:                    # two products in flight: no load-use stalls
    lw t0,0(a0)
    lw t1,0(a1)
    lw t2,4(a0)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    lw t0,8(a0)
    lw t1,8(a1)
    lw t2,12(a0)
    lw t3,12(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    lw t0,16(a0)
    lw t1,16(a1)
    lw t2,20(a0)
    lw t3,20(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    lw t0,24(a0)
    lw t1,24(a1)
    lw t2,28(a0)
    lw t3,28(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    addi a0,a0,32
    addi a1,a1,32
    bne a0,t4,loop
rem:
    andi t4,a2,7        # elements left over (N mod 8)
    beq t4,zero,done
tail4:                   # N mod 8 >= 4: do 4 products
    andi t4,a2,4
    beq t4,zero,tail2
    lw t0,0(a0)
    lw t1,0(a1)
    lw t2,4(a0)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    lw t0,8(a0)
    lw t1,8(a1)
    lw t2,12(a0)
    lw t3,12(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    addi a0,a0,16
    addi a1,a1,16
tail2:                   # 2 more products
    andi t4,a2,2
    beq t4,zero,tail1
    lw t0,0(a0)
    lw t1,0(a1)
    lw t2,4(a0)
    lw t3,4(a1)
    mul t0,t0,t1
    mul t2,t2,t3
    add a3,a3,t0
    add a3,a3,t2
    addi a0,a0,8
    addi a1,a1,8
tail1:                   # last product
    andi t4,a2,1
    beq t4,zero,done
    lw t0,0(a0)
    lw t1,0(a1)
    mul t0,t0,t1
    add a3,a3,t0
done:
    mv a0,a3
    ret
