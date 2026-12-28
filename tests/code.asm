.data:
  var: db 10, 20
  var2: db "Hello, World!", 0

.text:
  mov r0, 5
  mov r1, r0
  mov r2, [var]
  mov r3, [var + 2]
  mov r4, [%r0]
  mov r5, [%r0 + 1 * 8]

  lea r6, [%r0]
  lea r7, [%r0 - 2]
  lea r8, [%r0 + 5]
  lea r9, [%r0 + 2 * 8]

  exit
  
