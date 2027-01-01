.data:
  hello: db "Hello, World!", 10, 0

.text:
  mov r0, hello
  call printf

  call getchar

  exit

printf:
  porta 0
  portb 0
  pcall
  ret

getchar:
  porta 0
  portb 1
  pcall
  ret
