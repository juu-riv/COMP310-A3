#pragma once
#include <stddef.h>
#include <stdio.h>
#include "queue.h"

#define FRAME_SIZE 3

typedef size_t pid;

struct PCB {
    pid pid;
    char *name;
    size_t pc;
    size_t duration;

    size_t *page_table;
    size_t page_count;
    size_t line_count;

    struct PCB *next;
};


int pcb_has_next_instruction(struct PCB *pcb);
size_t pcb_next_instruction(struct PCB *pcb);
struct PCB *create_process(struct queue *q, const char *filename);
struct PCB *create_process_from_FILE(FILE *f);
struct PCB *create_process_from_PCB(struct PCB *pcb);
void free_pcb(struct PCB *pcb);

