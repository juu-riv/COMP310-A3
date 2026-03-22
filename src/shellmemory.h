#include <stdio.h>
#include "pcb.h"
#include "shell.h"

#define MEM_SIZE 1000
#define FRAME_NUM (FRAME_STORE_SIZE / FRAME_SIZE)

struct program_line {
    int allocated; // for sanity-checking
    char *line;
};

struct memory_struct { // block or line
    char *var;
    char *value;
};

struct frame {
    int in_use;
    int last_use;
    int page_number;
    struct program *owner;
};

struct memory_struct shellmemory[MEM_SIZE];
struct program_line frame_store[FRAME_STORE_SIZE];
struct frame frame_table[FRAME_NUM];

void mem_init();
char *mem_get_value(char *var);
void mem_set_value(char *var, char *value);

/*
void assert_linememory_is_empty(void);
size_t allocate_line(const char *line);
void free_line(size_t index);
*/
const char *get_line(size_t instr);
//void reset_linememory_allocator(void);


void init_frame_store(void);
int find_free_frame(void);
int load_page(char *lines[FRAME_SIZE], struct program *program, int page_number);