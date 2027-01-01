.text:
  call getchar
  exit

getchar:
  porta 0
  portb 1
  pcall
  ret
