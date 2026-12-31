; author: shrehanrajsingh
; date: Thu 31 Dec 11:11PM

.text:
  ; a simple program to calculate fib (n) with fib (0) = 0
  mov r0, 0; variable 1
  mov r1, 1; variable 2
  mov r2, 10; n

l1:
  cmp r2, 0; while (r2 != 0)
  jz l1_end
  sub r2, 1; r2 = r2 - 1
  mov r3, r0; r3 = r0
  mov r0, r1; r0 = r1
  add r1, r3; r1 = r1 + r3
  jmp l1

l1_end:
  exit
