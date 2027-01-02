.text:
  sub rsp, 20
  mov [%rsp + 0], 83; S (dont write mov [%rsp], 83 (won't work))
  mov [%rsp + 1], 72; H
  mov [%rsp + 2], 82; R
  mov [%rsp + 3], 69; E
  mov [%rsp + 4], 72; H
  mov [%rsp + 5], 65; A
  mov [%rsp + 6], 78; N
  mov [%rsp + 7], 10; \n

  lea r0, [%rsp]; `mov r0, rsp` also works
  sub rsp, 1; to prevent call from writing to (rsp - 20)

  call printf
  exit

printf:
  porta 0
  portb 0
  pcall
  ret
