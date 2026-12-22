# samlike -- simple emulator with an assembler

This project is an emulator combined with an assembler
with an active focus on external linkage of utility functions with the help of
(hardware-like) ports, like in a traditional assembler for microcontrollers.  

Initially thought to be named 'asmlike', I worked up some permutations of `asm` to land at
`sam`, not to be confused with anyone, or anything, named, or abbreviated, as sam/Sam/SAM.  

A look at `samlike` code (roughly)  

```asm
; constants section
.data:
    $a: dw 10; double word (4 bytes). Basically an int32 (10)
    $b: dw 20; int32 (20)

.extern print_int; print_int (r0) -> r0
.extern add_int; add_int (r1, r2) -> r0

; code section
.text:
    mov r1, $a
    mov r2, $b

    call add_int
    call print_int
```

Here, `.extern` helps in external linkages.  
The emulator's backend \(C\) allows exposing functions like `print_int`, 
which are stored in lookup-tables, and each lookup table is given a unique
`porta` address, and each function in that lookup table has a unique `portb` code.  
These two give each function a unique address to call from the assembler frontend,
as well as give the emulator access to C-like backend functions.  
`.extern` converts function names into port mappings, thereby allowing `samlike`
to call C functions.  

So, `.extern print_int` roughly translates to:  
```asm
print_int:
    porta 3; set PORT_A = 3 (address 3 is the lookup-table in this case)
    portb 0; set PORT_B = 0 (address 3.0 is the function print_int)
    pcall; call function from port mappings
    ret
```

I am making this language as a solution to the [scripting problem](https://www.youtube.com/watch?v=dQw4w9WgXcQ&list=RDdQw4w9WgXcQ) in [net4::browser](https://github.com/net-4/browser), because
this is miles easy than a JavaScript interpreter.

With `samlike` built into net4/browser, I can effectively set up event listeners like this:

```asm

.data:
    $click: db "click", 0
    $id: db "button", 0
    $msg: db "Button clicked!", 0

    $el_struct: db 0 times 48
        ; 48 bytes of zeroes; 0 0 0 0 ...
        ; 48 is a made up number, will decide on struct size 
        ; independently

    $len_els equ $ - $$

.extern[geby] get_element_by_id; get_element_by_id (r0) -> <stack_top>
.extern[ael] add_event_listener; add_event_listener (element = r0, event_type = r1, callback = r2)
.extern print_string

.text:
    mov rbp, rsp; stack pointers

    lea r0, $id
    call geby

    lea rdi, $el_struct
    movi rcx, $len_els; mov immediate
    mov rsi, rsp

    ; need to copy `rcx` bytes from memory address at `rsi` to memory address at `rdi`
    ; we use `rep movsb`
    rep movsb

    addi rsp, $len_els; add immediate, clear stack

    ; now $el_struct has element data
    ; think of it as a struct

    lea r0, $el_struct
    lea r1, $click
    lea r2, callback
    call ael

    ret

callback:
    ; stack top is element struct's size (X, 4-byte)
    ; next `X` bytes are the element's struct
    lea r0, $msg
    call print_string

    ret
```
