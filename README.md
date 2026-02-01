# Forth Interpreter in C

A minimal but functional **[Forth](https://en.wikipedia.org/wiki/Forth_(programming_language))** interpreter implementation in C, featuring stack operations, word definitions, control flow, variables, and constants.

## Building and Running

```bash
gcc -o forth forth.c

./forth

or

./forth < file.f
```

## Features

### Basic Arithmetic
- `+` - Addition
- `-` - Subtraction
- `*` - Multiplication
- `/` - Division
- `MOD` - Modulo

**Example:**
```forth
ok> 5 3 + .
8 ok>
ok> 10 3 MOD .
1 ok>
```

### Stack Operations
- `DUP` - Duplicate top item
- `DROP` - Remove top item
- `SWAP` - Swap top two items
- `OVER` - Copy second item to top
- `ROT` - Rotate top three items
- `.S` - Show stack contents (non-destructive)
- `.` - Pop and print top item

**Example:**
```forth
ok> 1 2 3 .S
<sp=3> 1 2 3
ok> DUP .S
<sp=4> 1 2 3 3
ok> SWAP .S
<sp=4> 1 2 3 3
ok> . . . .
3 3 2 1 ok>
```

### Comparison and Logic
- `=` - Equal
- `<` - Less than
- `>` - Greater than
- `AND` - Bitwise AND
- `OR` - Bitwise OR
- `NOT` - Bitwise NOT

**Example:**
```forth
ok> 5 3 > .
-1 ok>
ok> 5 5 = .
-1 ok>
```

Note: Forth uses -1 for true and 0 for false.

### I/O Operations
- `.` - Print number and space
- `EMIT` - Print character from ASCII value
- `CR` - Print newline

**Example:**
```forth
ok> 72 EMIT 105 EMIT 33 EMIT CR
Hi!
ok>
```

### Word Definitions
Define new words using `:` and `;`

**Example:**
```forth
ok> : SQUARE DUP * ;
ok> 7 SQUARE .
49 ok>

ok> : GREET 72 EMIT 105 EMIT 33 EMIT CR ;
ok> GREET
Hi!
ok>
```

### Conditionals
- `IF` - Execute if top of stack is non-zero
- `ELSE` - Alternative branch
- `THEN` - End conditional

**Example:**
```forth
ok> : ABS DUP 0 < IF 0 SWAP - THEN ;
ok> -5 ABS .
5 ok>
ok> 7 ABS .
7 ok>

ok> : SIGN DUP 0 < IF DROP -1 ELSE DUP 0 > IF DROP 1 ELSE DROP 0 THEN THEN ;
ok> -42 SIGN .
-1 ok>
ok> 0 SIGN .
0 ok>
ok> 42 SIGN .
1 ok>
```

### Loops
- `DO` - Start loop (usage: `limit index DO`)
- `LOOP` - Increment and loop back
- `I` - Get current loop index
- `J` - Get outer loop index (for nested loops)

**Example:**
```forth
ok> : COUNT 10 0 DO I . LOOP ;
ok> COUNT
0 1 2 3 4 5 6 7 8 9 ok>

ok> : SUM 0 10 0 DO I + LOOP ;
ok> SUM .
45 ok>

ok> : STARS 5 0 DO 42 EMIT LOOP CR ;
ok> STARS
*****
ok>

ok> : TABLE 3 0 DO 3 0 DO J . I . CR LOOP LOOP ;
ok> TABLE
0 0 
0 1 
0 2 
1 0 
1 1 
1 2 
2 0 
2 1 
2 2 
ok>
```

### Variables
Create mutable storage locations.

- `VARIABLE name` - Create a variable (initialized to 0)
- `!` (store) - Store value at address `( n addr -- )`
- `@` (fetch) - Fetch value from address `( addr -- n )`
- `+!` (plus-store) - Add to value at address `( n addr -- )`

**Example:**
```forth
ok> VARIABLE X
ok> 42 X !
ok> X @ .
42 ok>

ok> 10 X +!
ok> X @ .
52 ok>

ok> VARIABLE CNT
ok> : COUNTER 0 CNT ! 5 0 DO 1 CNT +! LOOP CNT @ . ;
ok> COUNTER
5 ok>
```

### Constants
Create named constants.

- `CONSTANT name` - Create a constant (pops value from stack)

**Example:**
```forth
ok> 100 CONSTANT MAX
ok> MAX .
100 ok>

ok> 3.14159 CONSTANT PI
Error: expected constant name
ok> 314159 CONSTANT PI
ok> PI .
314159 ok>
```

Note: This interpreter uses integers only, so decimal values need to be scaled.

## Advanced Examples

### Fibonacci Sequence
```forth
ok> VARIABLE A
ok> VARIABLE B
ok> : FIB 0 A ! 1 B ! 10 0 DO A @ . A @ B @ + B @ A ! B ! LOOP ;
ok> FIB
0 1 1 2 3 5 8 13 21 34 ok>
```

### Factorial
```forth
ok> : FACTORIAL DUP 2 < IF DROP 1 ELSE DUP 1 - FACTORIAL * THEN ;
ok> 5 FACTORIAL .
120 ok>
```

### FizzBuzz (1 to 15)
```forth
ok> : FB 16 1 DO I 15 MOD 0 = IF 70 EMIT 66 EMIT ELSE I 5 MOD 0 = IF 66 EMIT ELSE I 3 MOD 0 = IF 70 EMIT ELSE I . THEN THEN THEN CR LOOP ;
ok> FB
1
2
F
4
B
F
7
8
F
B
11
F
13
14
FB
ok>
```

## Stack Notation

Forth uses stack notation to describe word effects:
- `( before -- after )` - Shows stack state before and after word execution
- Example: `DUP ( n -- n n )` - duplicates the top item

## Implementation Notes

- Stack size: 256 items
- Word name max length: 32 characters
- Uses `intptr_t` for stack values to support both integers and pointers on 64-bit systems
- Control flow compiled into word definitions for efficiency
- Case-insensitive word lookup

## Limitations

- Integer arithmetic only (no floating point)
- No string handling beyond character output
- No file I/O
- Fixed-size stacks and dictionary
- No proper error recovery (crashes on stack underflow/overflow)


## Further Extensions

Potential additions:
- `BEGIN/UNTIL/WHILE/REPEAT` loops
- `+LOOP` for custom loop increments
- String support with `."` and `S"`
- Comments `(` `)` and `\`
- `ALLOT` and `CELLS` for memory allocation
- `CREATE/DOES>` for defining new defining words
- Floating point support
- File I/O words


## Resources

- **[ANS Forth Standard:](https://forth-standard.org/)** Official language specification
