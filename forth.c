/***************************************************************************
--                     Forth Interpreter
--
--           Copyright (C) 2026 By Ulrik Hørlyk Hjort
--
-- Permission is hereby granted, free of charge, to any person obtaining
-- a copy of this software and associated documentation files (the
-- "Software"), to deal in the Software without restriction, including
-- without limitation the rights to use, copy, modify, merge, publish,
-- distribute, sublicense, and/or sell copies of the Software, and to
-- permit persons to whom the Software is furnished to do so, subject to
-- the following conditions:
--
-- The above copyright notice and this permission notice shall be
-- included in all copies or substantial portions of the Software.
--
-- THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
-- EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
-- MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
-- NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
-- LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
-- OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
-- WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
-- ***************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#define STACK_SIZE 256
#define DICT_SIZE 1024
#define WORD_SIZE 32
#define INPUT_SIZE 256

// Data stack
intptr_t stack[STACK_SIZE];
int sp = 0;

// Return stack (for control flow)
intptr_t rstack[STACK_SIZE];
int rsp = 0;

// Dictionary entry
typedef struct Word {
    char name[WORD_SIZE];
    int is_immediate;
    void (*code)(void);
    void **data;  // Changed to void** to store pointers properly
    int data_len;
    int *var_addr;  // For variables - points to storage
    struct Word *next;
} Word;

Word *dictionary = NULL;
Word *current_word = NULL;

// Compilation state
int compiling = 0;
void **compile_buffer = NULL;  // Changed to void**
int compile_pos = 0;
int compile_size = 0;

// Control flow stack for compilation
int cf_stack[32];
int cf_sp = 0;

// Input buffer
char input[INPUT_SIZE];
char *input_ptr;

// Stack operations
void push(intptr_t val) {
    if (sp >= STACK_SIZE) {
        printf("Stack overflow!\n");
        exit(1);
    }
    stack[sp++] = val;
}

intptr_t pop() {
    if (sp <= 0) {
        printf("Stack underflow!\n");
        exit(1);
    }
    return stack[--sp];
}

void rpush(intptr_t val) {
    if (rsp >= STACK_SIZE) {
        printf("Return stack overflow!\n");
        exit(1);
    }
    rstack[rsp++] = val;
}

intptr_t rpop() {
    if (rsp <= 0) {
        printf("Return stack underflow!\n");
        exit(1);
    }
    return rstack[--rsp];
}

// Primitive words
void add() { intptr_t b = pop(); intptr_t a = pop(); push(a + b); }
void sub() { intptr_t b = pop(); intptr_t a = pop(); push(a - b); }
void mul() { intptr_t b = pop(); intptr_t a = pop(); push(a * b); }
void divide() { intptr_t b = pop(); intptr_t a = pop(); push(a / b); }
void mod() { intptr_t b = pop(); intptr_t a = pop(); push(a % b); }
void dup() { intptr_t a = stack[sp-1]; push(a); }
void drop() { pop(); }
void swap() { intptr_t a = pop(); intptr_t b = pop(); push(a); push(b); }
void over() { intptr_t a = pop(); intptr_t b = pop(); push(b); push(a); push(b); }
void rot() { intptr_t c = pop(); intptr_t b = pop(); intptr_t a = pop(); push(b); push(c); push(a); }
void emit() { printf("%c", (int)pop()); }
void cr() { printf("\n"); }
void dot() { printf("%ld ", (long)pop()); }
void dots() {
    printf("<sp=%d> ", sp);
    for (int i = 0; i < sp; i++) {
        printf("%ld ", (long)stack[i]);
    }
    printf("\n");
}
void eq() { intptr_t b = pop(); intptr_t a = pop(); push(a == b ? -1 : 0); }
void lt() { intptr_t b = pop(); intptr_t a = pop(); push(a < b ? -1 : 0); }
void gt() { intptr_t b = pop(); intptr_t a = pop(); push(a > b ? -1 : 0); }
void and() { intptr_t b = pop(); intptr_t a = pop(); push(a & b); }
void or() { intptr_t b = pop(); intptr_t a = pop(); push(a | b); }
void not() { push(~pop()); }

// Special runtime words for control flow
void branch() { 
    // Unconditional branch - offset is in next cell
    // This is handled specially during execution
}

void zbranch() { 
    // Branch if zero - offset is in next cell
    // This is handled specially during execution
}

void do_loop() {
    // Runtime DO - sets up loop
}

void loop_word() {
    // Runtime LOOP - increments and branches back
}

// Dictionary operations
Word* find_word(const char *name) {
    Word *w = dictionary;
    while (w) {
        if (strcasecmp(w->name, name) == 0) {
            return w;
        }
        w = w->next;
    }
    return NULL;
}

void add_word(const char *name, void (*code)(void), int immediate) {
    Word *w = malloc(sizeof(Word));
    strncpy(w->name, name, WORD_SIZE-1);
    w->name[WORD_SIZE-1] = '\0';
    w->is_immediate = immediate;
    w->code = code;
    w->data = NULL;
    w->data_len = 0;
    w->var_addr = NULL;
    w->next = dictionary;
    dictionary = w;
}

void execute_word(Word *w) {
    // Handle variables - push their address
    if (w->var_addr != NULL) {
        push((intptr_t)w->var_addr);
        return;
    }
    
    // Handle constants - just execute the data
    if (w->code == NULL && w->data != NULL && w->data_len > 0) {
        // It's a constant or compiled word
        int pc = 0;
        while (pc < w->data_len) {
            void *val = w->data[pc];
            
            // Use pointer tagging: low bit set means it's a number
            if ((uintptr_t)val & 1) {
                // It's a number - decode it
                int num = (int)((intptr_t)val >> 1);
                push(num);
                pc++;
            } else {
                Word *word = (Word*)val;
                
                // Handle special control flow words
                if (word->code == zbranch) {
                    pc++;
                    int offset = (int)((intptr_t)w->data[pc] >> 1);
                    if (pop() == 0) {
                        pc = offset;
                    } else {
                        pc++;
                    }
                } else if (word->code == branch) {
                    pc++;
                    int offset = (int)((intptr_t)w->data[pc] >> 1);
                    pc = offset;
                } else if (word->code == do_loop) {
                    // DO: ( limit index -- ) R: ( -- limit index )
                    int index = pop();
                    int limit = pop();
                    rpush(limit);
                    rpush(index);
                    pc++;
                } else if (word->code == loop_word) {
                    // LOOP: increment index and branch if not done
                    pc++;
                    int offset = (int)((intptr_t)w->data[pc] >> 1);
                    int index = rpop();
                    int limit = rpop();
                    index++;
                    if (index < limit) {
                        rpush(limit);
                        rpush(index);
                        pc = offset;
                    } else {
                        pc++;
                    }
                } else {
                    // Regular word
                    execute_word(word);
                    pc++;
                }
            }
        }
        return;
    }
    
    if (w->code) {
        w->code();
    }
}

// Compilation
void start_compile() {
    compile_size = 64;
    compile_buffer = malloc(compile_size * sizeof(void*));
    compile_pos = 0;
    compiling = 1;
}

void compile_item(void *val) {
    if (compile_pos >= compile_size) {
        compile_size *= 2;
        compile_buffer = realloc(compile_buffer, compile_size * sizeof(void*));
    }
    compile_buffer[compile_pos++] = val;
}

void end_compile() {
    if (current_word) {
        current_word->data = compile_buffer;
        current_word->data_len = compile_pos;
    }
    compile_buffer = NULL;
    compile_pos = 0;
    compile_size = 0;
    compiling = 0;
    current_word = NULL;
}

// Forth words for compilation
void colon() {
    char name[WORD_SIZE];
    if (sscanf(input_ptr, "%s", name) != 1) {
        printf("Error: expected word name after ':'\n");
        return;
    }
    input_ptr = strstr(input_ptr, name) + strlen(name);
    
    Word *w = malloc(sizeof(Word));
    strncpy(w->name, name, WORD_SIZE-1);
    w->name[WORD_SIZE-1] = '\0';
    w->is_immediate = 0;
    w->code = NULL;
    w->data = NULL;
    w->data_len = 0;
    w->next = dictionary;
    dictionary = w;
    current_word = w;
    
    start_compile();
}

void semicolon() {
    if (!compiling) {
        printf("Error: ';' outside definition\n");
        return;
    }
    end_compile();
}

// Control flow words
void if_word() {
    if (!compiling) {
        printf("Error: IF outside definition\n");
        return;
    }
    Word *zbranch_word = find_word("0BRANCH");
    compile_item((void*)zbranch_word);
    cf_stack[cf_sp++] = compile_pos; // Save location to patch
    compile_item((void*)((intptr_t)0 << 1 | 1)); // Placeholder for offset
}

void else_word() {
    if (!compiling || cf_sp == 0) {
        printf("Error: ELSE without IF\n");
        return;
    }
    Word *branch_word = find_word("BRANCH");
    compile_item((void*)branch_word);
    int if_pos = cf_stack[--cf_sp];
    cf_stack[cf_sp++] = compile_pos; // Save ELSE branch location
    compile_item((void*)((intptr_t)0 << 1 | 1)); // Placeholder
    
    // Patch the IF to jump here (after BRANCH)
    compile_buffer[if_pos] = (void*)((intptr_t)compile_pos << 1 | 1);
}

void then_word() {
    if (!compiling || cf_sp == 0) {
        printf("Error: THEN without IF\n");
        return;
    }
    int pos = cf_stack[--cf_sp];
    // Patch the branch to jump here
    compile_buffer[pos] = (void*)((intptr_t)compile_pos << 1 | 1);
}

void do_word() {
    if (!compiling) {
        printf("Error: DO outside definition\n");
        return;
    }
    Word *do_runtime = find_word("(DO)");
    compile_item((void*)do_runtime);
    cf_stack[cf_sp++] = compile_pos; // Save DO location for LOOP
}

void loop() {
    if (!compiling || cf_sp == 0) {
        printf("Error: LOOP without DO\n");
        return;
    }
    Word *loop_runtime = find_word("(LOOP)");
    compile_item((void*)loop_runtime);
    int do_pos = cf_stack[--cf_sp];
    compile_item((void*)((intptr_t)do_pos << 1 | 1)); // Branch back to DO
}

void i_word() {
    // Get current loop index
    // Return stack has: ... limit index (top)
    if (rsp < 2) {
        printf("Error: I outside loop\n");
        return;
    }
    push(rstack[rsp-1]); // Get index from top of return stack
}

void j_word() {
    // Get outer loop index
    if (rsp < 3) {
        printf("Error: J outside nested loop\n");
        return;
    }
    push(rstack[rsp-3]);
}

// Memory access words
void store() {
    // ! ( n addr -- ) store n at addr
    if (sp < 2) {
        printf("Error: ! needs 2 stack items\n");
        return;
    }
    int *addr = (int*)pop();
    int value = (int)pop();
    if (addr == NULL) {
        printf("Error: NULL pointer in !\n");
        return;
    }
    *addr = value;
}

void fetch() {
    // @ ( addr -- n ) fetch value from addr
    if (sp < 1) {
        printf("Error: @ needs 1 stack item\n");
        return;
    }
    int *addr = (int*)pop();
    if (addr == NULL) {
        printf("Error: NULL pointer in @\n");
        return;
    }
    push(*addr);
}

void plus_store() {
    // +! ( n addr -- ) add n to value at addr
    if (sp < 2) {
        printf("Error: +! needs 2 stack items\n");
        return;
    }
    int *addr = (int*)pop();
    int value = (int)pop();
    if (addr == NULL) {
        printf("Error: NULL pointer in +!\n");
        return;
    }
    *addr += value;
}

// Variable and constant creation
void variable() {
    char name[WORD_SIZE];
    if (sscanf(input_ptr, "%s", name) != 1) {
        printf("Error: expected variable name\n");
        return;
    }
    input_ptr = strstr(input_ptr, name) + strlen(name);
    
    Word *w = malloc(sizeof(Word));
    strncpy(w->name, name, WORD_SIZE-1);
    w->name[WORD_SIZE-1] = '\0';
    w->is_immediate = 0;
    w->code = NULL;
    w->data = NULL;
    w->data_len = 0;
    w->var_addr = malloc(sizeof(int));
    *w->var_addr = 0;  // Initialize to 0
    w->next = dictionary;
    dictionary = w;
}

void constant() {
    char name[WORD_SIZE];
    if (sscanf(input_ptr, "%s", name) != 1) {
        printf("Error: expected constant name\n");
        return;
    }
    input_ptr = strstr(input_ptr, name) + strlen(name);
    
    intptr_t value = pop();
    
    Word *w = malloc(sizeof(Word));
    strncpy(w->name, name, WORD_SIZE-1);
    w->name[WORD_SIZE-1] = '\0';
    w->is_immediate = 0;
    w->code = NULL;
    w->data = malloc(sizeof(void*));
    w->data[0] = (void*)((intptr_t)value << 1 | 1);
    w->data_len = 1;
    w->var_addr = NULL;
    w->next = dictionary;
    dictionary = w;
}

// Main interpreter
void interpret(char *input_line) {
    input_ptr = input_line;
    char word[WORD_SIZE];
    
    while (sscanf(input_ptr, "%s", word) == 1) {
        input_ptr = strstr(input_ptr, word) + strlen(word);
        
        // Try to parse as number
        char *endptr;
        long num = strtol(word, &endptr, 10);
        if (*endptr == '\0') {
            if (compiling) {
                // Tag the number with low bit set
                void *tagged = (void*)((intptr_t)(num << 1) | 1);
                compile_item(tagged);
            } else {
                push((int)num);
            }
            continue;
        }
        
        // Look up in dictionary
        Word *w = find_word(word);
        if (w) {
            if (compiling && !w->is_immediate) {
                compile_item((void*)w);  // Store word pointer
            } else {
                execute_word(w);
            }
        } else {
            printf("Unknown word: %s\n", word);
            if (compiling) {
                end_compile();
            }
            return;
        }
    }
}

// Initialize dictionary
void init_forth() {
    add_word("+", add, 0);
    add_word("-", sub, 0);
    add_word("*", mul, 0);
    add_word("/", divide, 0);
    add_word("MOD", mod, 0);
    add_word("DUP", dup, 0);
    add_word("DROP", drop, 0);
    add_word("SWAP", swap, 0);
    add_word("OVER", over, 0);
    add_word("ROT", rot, 0);
    add_word("EMIT", emit, 0);
    add_word("CR", cr, 0);
    add_word(".", dot, 0);
    add_word(".S", dots, 0);
    add_word("=", eq, 0);
    add_word("<", lt, 0);
    add_word(">", gt, 0);
    add_word("AND", and, 0);
    add_word("OR", or, 0);
    add_word("NOT", not, 0);
    add_word(":", colon, 0);
    add_word(";", semicolon, 1);  // Immediate
    
    // Control flow (runtime)
    add_word("0BRANCH", zbranch, 0);
    add_word("BRANCH", branch, 0);
    add_word("(DO)", do_loop, 0);
    add_word("(LOOP)", loop_word, 0);
    
    // Control flow (compile-time, immediate)
    add_word("IF", if_word, 1);
    add_word("ELSE", else_word, 1);
    add_word("THEN", then_word, 1);
    add_word("DO", do_word, 1);
    add_word("LOOP", loop, 1);
    add_word("I", i_word, 0);
    add_word("J", j_word, 0);
    
    // Memory access
    add_word("!", store, 0);
    add_word("@", fetch, 0);
    add_word("+!", plus_store, 0);
    
    // Variable and constant creation
    add_word("VARIABLE", variable, 0);
    add_word("CONSTANT", constant, 0);
}

int main() {
    init_forth();
    
    printf("Simple Forth Interpreter\n");
    printf("Type 'exit' to quit\n\n");
    
    while (1) {
        printf(compiling ? "... " : "ok> ");
        if (!fgets(input, INPUT_SIZE, stdin)) break;
        
        // Remove newline
        input[strcspn(input, "\n")] = 0;
        
        if (strcmp(input, "exit") == 0) break;
        
        interpret(input);
    }
    
    return 0;
}
