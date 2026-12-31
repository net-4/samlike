.text:
    mov r0, 10

l1:
    sub r0, 1
    cmp r0, 0
    jnz l1
l2:
    exit
