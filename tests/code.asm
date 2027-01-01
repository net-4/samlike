; TODO
.data:
  hello: db "Hello, World!", 10, 0

.text:
.extern printf; find from all modules, raise error on conflicts
.extern[mod="system"] printf; explicit
.extern[custom_print_name] printf; loaded as `custom_print_name`
.extern[mod="system", custom_print_name] printf; everything

  mov r0, hello
  call printf
  call custom_print_name

  exit
