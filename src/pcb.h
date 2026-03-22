#pragma once
#include <stddef.h>
#include <stdio.h>
#include "queue.h"
#include "shell.h"

typedef size_t pid;

struct program {
    char *name;
    size_t *page_table;
    size_t page_count;
};

struct PCB {
    pid pid;
    size_t pc;
    size_t duration;
    size_t line_count;
    struct program *program;
    struct PCB *next;
};


int pcb_has_next_instruction(struct PCB *pcb);
size_t pcb_next_instruction(struct PCB *pcb);
struct PCB *create_process(struct queue *q, const char *filename);
struct PCB *create_process_from_FILE(FILE *f, const char *filename);
struct PCB *create_process_from_PCB(struct PCB *pcb);
void free_pcb(struct PCB *pcb);

