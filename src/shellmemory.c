#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <assert.h>
#include "shellmemory.h"


#define true 1
#define false 0

size_t current_time = 0;
struct memory_struct shellmemory[MEM_SIZE];
struct program_line frame_store[FRAME_STORE_SIZE];
struct frame frame_table[FRAME_NUM];

/*
// helper functions
int match(char *model, char *var) {
    int i, len = strlen(var), matchCount = 0;
    for (i = 0; i < len; i++) {
        if (model[i] == var[i])
            matchCount++;
    }
    if (matchCount == len) {
        return 1;
    } else
        return 0;
}

// for exec memory
struct program_line linememory[MEM_SIZE];
size_t next_free_line = 0;

void reset_linememory_allocator() {
    next_free_line = 0;
    assert_linememory_is_empty();
}

void assert_linememory_is_empty() {
    for (size_t i = 0; i < MEM_SIZE; ++i) {
        assert(!linememory[i].allocated);
        assert(linememory[i].line == NULL);
    }
}

void init_linemem() {
    for (size_t i = 0; i < MEM_SIZE; ++i) {
        linememory[i].allocated = false;
        linememory[i].line = NULL;
    }
}

size_t allocate_line(const char *line) {
    if (next_free_line >= MEM_SIZE) {
        // out of memory!
        return (size_t)(-1);
    }
    size_t index = next_free_line++;
    assert(!linememory[index].allocated);

    linememory[index].allocated = true;
    linememory[index].line = strdup(line);
    return index;
}

void free_line(size_t index) {
    free(linememory[index].line);
    linememory[index].allocated = false;
    linememory[index].line = NULL;
}
*/
// 1.2.1.2 partitioning the shell memory
const char *get_line(size_t instr) {
    if (instr >= FRAME_STORE_SIZE) { return NULL; }
    return frame_store[instr].line;
}

// shell memory functions
void mem_init() {
    int i;
    for (i = 0; i < MEM_SIZE; i++) {
        shellmemory[i].var = "none";
        shellmemory[i].value = "none";
    }
}

// Set key value pair
void mem_set_value(char *var_in, char *value_in) {
    int i;

    for (i = 0; i < MEM_SIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0) {
            shellmemory[i].value = strdup(value_in);
            return;
        }
    }

    //Value does not exist, need to find a free spot.
    for (i = 0; i < MEM_SIZE; i++) {
        if (strcmp(shellmemory[i].var, "none") == 0) {
            shellmemory[i].var = strdup(var_in);
            shellmemory[i].value = strdup(value_in);
            return;
        }
    }

    return;
}

//get value based on input key
char *mem_get_value(char *var_in) {
    int i;

    for (i = 0; i < MEM_SIZE; i++) {
        if (strcmp(shellmemory[i].var, var_in) == 0) {
            return strdup(shellmemory[i].value);
        }
    }
    return NULL;
}

// 1.2.1.2 partitioning the shell memory
void init_frame_store() {
    for (int i = 0; i < FRAME_STORE_SIZE; i++) {
        frame_store[i].allocated = 0;
        frame_store[i].line = NULL;
    }
    for (int i = 0; i < FRAME_NUM; i++) {
        frame_table[i].in_use = 0;
        frame_table[i].last_use = 0;
        frame_table[i].page_number = -1;
        frame_table[i].owner = NULL;
    }
}

int find_free_frame() {
    for (int i = 0; i < FRAME_NUM; i++) {
        if (!frame_table[i].in_use) {
            return i;
        }
    }
    return -1;
}

// 1.2.3
int find_LRU_frame() {
    int frame = -1;
    int least_recently_updated = INT_MAX;
    for (int i = 0; i < FRAME_NUM; i++) {
        if (frame_table[i].in_use && frame_table[i].last_use < least_recently_updated) {
            frame = i;
            least_recently_updated = frame_table[i].last_use;
        }
    }
    return frame;
}

void update_LRU_frame(int frame) {
    frame_table[frame].last_use = current_time++;
}

// 1.2.2
int evict_frame() {
    int victim = find_LRU_frame();
    if (victim == -1) {
        perror("no frame to evict");
        return -1;
    }

    printf("Victim page contents:\n\n");
    for (int i = 0; i < FRAME_SIZE; i++) {
        int index = victim * FRAME_SIZE + i;
        if (frame_store[index].line) {
            printf("%s", frame_store[index].line);
            free(frame_store[index].line);
            frame_store[index].line = NULL;
        }
    }

    struct program *owner = frame_table[victim].owner;
    int page = frame_table[victim].page_number;

    // invalidate page table
    if (owner != NULL && page >= 0) {
        owner->page_table[page] = -1;
    }

    frame_table[victim].in_use = 0;
    frame_table[victim].last_use = 0;
    frame_table[victim].owner = NULL;
    frame_table[victim].page_number = -1;

    printf("\nEnd of victim page contents.\n");
    return victim;
}

int load_page(char *lines[FRAME_SIZE], struct program *program, int page) {
    int frame = find_free_frame();
    if (frame == -1) {
        frame = evict_frame();
    }

    frame_table[frame].in_use = 1;
    frame_table[frame].last_use = current_time++;
    frame_table[frame].owner = program;
    frame_table[frame].page_number = page;

    for (int i = 0; i < FRAME_SIZE; i++) {
        int index = frame * FRAME_SIZE + i;

        if (frame_store[index].line != NULL) {
            free(frame_store[index].line);
        }

        frame_store[index].allocated = 1;
        if (lines[i] != NULL) {
            frame_store[index].line = strdup(lines[i]);
        }
        else {
            frame_store[index].line = NULL;
        }
    }
    program->page_table[page] = frame;
    return frame;
}

// 1.2.2
int load_page_from_FILE(struct program *program, int page, int frame) {
    /*
    int frame = find_free_frame();
    if (frame == -1) {
        frame = evict_frame();
    }
    */

    frame_table[frame].in_use = 1;
    frame_table[frame].last_use = current_time++;
    frame_table[frame].owner = program;
    frame_table[frame].page_number = page;

    // reopen file (pcb->program->name)
    FILE *script = fopen(program->name, "rt");
    if (!script) {
        perror("failed to open file for create_process");
        return -1;
    }
    // skip to correct lines
    char linebuf[MAX_USER_INPUT];
    int start_line = page * FRAME_SIZE;
    int current_line = 0;
    while (current_line < start_line && fgets(linebuf, MAX_USER_INPUT, script) != NULL) {
        current_line++;
    }
    // read three lines
    for (int offset = 0; offset < FRAME_SIZE; offset++) {
        // write into frame
        int index = frame * FRAME_SIZE + offset;
        if (fgets(linebuf, MAX_USER_INPUT, script) != NULL) {
            frame_store[index].allocated = 1;
            if (frame_store[index].line != NULL) {
                free(frame_store[index].line);
            }
            frame_store[index].line = strdup(linebuf);
        }
        else {
            frame_store[index].allocated = 1;
            frame_store[index].line = NULL;
        }
    }

    fclose(script);
    program->page_table[page] = frame;
    return frame;
}
