# Modifying Variables in gdb

beginner runtime memory modification in gdb

let's take a simple program
```c
#include <stdio.h>

int main(){
  printf("hello world\n");
}
```
& compile it normally

```
gcc hello.c -o hello
```
we can open it in Gnu Debugger (gdb)
"gdb ./hello"

## setting breakpoints

The first gdb feature we'll use is the break command

setting a breakpoint means the program pauses before executing the instruction at that location 
for example `break main` tells gdb to stop when the program reaches the beginning of main
we can also set a breakpoint at a specific instruction address:
`break *0xADDR` this stops gdb before we reach an addr

## Disassembling

The second feature we'll use is gdb's disassembler
I like setting my assembly flavor to intel:
`set disassembly-flavor intel`

now we can disassembly main:
`disassemble main`

it should output something like:
```asm
push   rbp
mov    rbp,rsp
lea    rax,[rip+0xec0]        # 0x2004
mov    rdi,rax
call   0x1030 <puts@plt>
mov    eax,0x0
pop    rbp
ret 
```
One important thing to notice is that the compiler has converted "printf" to "puts"
```asm
call   0x1030 <puts@plt>
```
this can happen because the compiler recognizes that we're simply outputing a string
to std output with a newline(\n), if we did anything like 
`printf("%s", string)` or any other printf specific features
it would remain printf 

since our program calls puts, we can set a breakpoint there:
```
break puts
continue  
```
In linux x86-64 the first function argument passes through the rdi register. 
Since `puts` takes a string as it's first argument, rdi contains a pointer to the string we're printing

we can inspect that string using:
`x/s $rdi`
that means:
`x` examines memory as a given address &
`/s` displays it as a string
so we can display the first
& `$rdi` is the register holding our str ptr

we should see something like:
`0x555555556004: "hello world"`
### changing the string
now let's modify the argument
first, allocate a new string inside the debugged program 
at the `puts` breakpoint:
```
set $replacement = (char *) strdup("goodbye world")
```
note: `strdup()` allocates memory in the debugged process using it's C library allocator. this generally works with dynamically linked linux programs. also, strdup is a posix function not ISO standard c. 

next, redirect the first argument to our replacement string:
```
set $rdi = $replacement
```

Continue execution:
```
continue
```

Now the program prints
```
goodbye world
```
That's how we can use gdb to modify function arguments while a program is running

# Part 2: modifying a game var

let's make a simple variable based game
```c
#include <stdio.h>

int main(){
  int secret_var = 0;

  if (secret_var == 0){
    printf("You lose :(\n");
  } else {
    printf("You won :)\n");
  }

  return 0;
}
```
the goal is obviously to modify secret_var to any nonzero value to win

let's compile it with `gcc -O0 game.c -o game`, because `-O0` disables
optimizations, in this program there's a chance the compiler realizes
that the intended function of the program is to print "you lose :(" every time
& that "you won :)" cannot be reached normally, so disabling optimization (we're really setting optimization to its lowest level, which is zero) let's us keep that functionality 

we go through all the gdb boiler plate
```
gdb ./game
set disassembly-flavor intel
break main
run
```

Then we use gdb's disassembler again
```
disassemble main
```
It should output the assembly, something similar to:
```asm
push   rbp
mov    rbp,rsp
sub    rsp,0x10
mov    DWORD PTR [rbp-0x4],0x0
cmp    DWORD PTR [rbp-0x4],0x0
jne    0x55555555515f <main+38>
lea    rax,[rip+0xeaf]        # 0x555555556004
mov    rdi,rax
call   0x555555555030 <puts@plt>
jmp    0x55555555516e <main+53>
lea    rax,[rip+0xeaa]        # 0x555555556010
mov    rdi,rax
call   0x555555555030 <puts@plt>
mov    eax,0x0
leave
ret
```
Here's what matters:
`mov [rbp-0x4],0x0` -> initializes secret_var to zero
`cmp [rbp-0x4],0x0` -> compares secret_var to zero (`if (secret_var == 0)`)
`jne` -> jump (if) not equal, jumps to the `else` branch if values aren't equal

### finding the variable in memory

in our disassembly, secret_var is stored at `[rbp-0x4]` (in this example)
this means our address is four bytes below the address stored in rbp

we want to stop execution before the comparison happens, 
so we have to look for where the comparison happens `cmp`
in the earlier example, my addr was `0x0000555555555148` (it's different every time you run it)

so we set a breakpoint there
```
break *0x0000555555555148
continue
```

let's inspect the var
```
x/wd $rbp-4  
```
we use x/wd because `w` = word(4 bytes) `d` = signed decimal
because we want a decimal value but we're looking for a number not a string like earlier

from that we should see something like:
```
0x7fffffffe37c:	0  
```
or `secret_var = 0`

so now we have to modify the variable to get onto the else branch
### modifying the variable
now all we have to do is change the value before the comparison happens
we can write directly to the memory address 
```
set {int}($rbp-4) = 1
```
this tells gdb to interpret that memory location as an int & write the value 1 to it

we can verify with:
```
(gdb) x/wd $rbp-4
0x7fffffffe37c:	1  
```
& then continue its execution
it should print
```
you won :)  
```
We've successfully modified a local variable directly in memory, before the program evaluated its `if` condition
that's the basic idea behind using gdb to inspect & modify a program's state at runtime