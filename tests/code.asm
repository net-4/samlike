.data:
  hello: db "Hello, World!", 10, 0

.text:
  mov r0, 0; address of hello
  call printf

  exit

printf:
  porta 0
  portb 0
  pcall
  ret
