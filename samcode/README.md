# samcode -- assembler DSL for samlike

> Date: Sat 26 Dec 2026  

Now that we have a simple emulator that can follow opcodes and run desired behaviour,
we move on to a language that can create those opcodes.  

We focus on simple piece(s) of code.
```asm
.data:
    var: db 12
    var2: db 24
    var3: db 12, 24, 0

.text:
    mov r0, 11
    mov r1, [var]; treats `var` as an address, reads the value from RAM
    add r0, r1

    exit
```

First version of `samcode` will focus on features from the code above.  

### featurelist:  
- [ ] section detection
- [ ] labels
- [ ] `mov` codegen
- [ ] `add` codegen
- [ ] `exit` codegen
