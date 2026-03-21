#include <stdio.h>
#include <stdlib.h>
#include <string.h> // memset
#include "shell.h" // MAX_USER_INPUT
#include "shellmemory.h"
#include "pcb.h"
#include "queue.h"

int pcb_has_next_instruction(struct PCB *pcb) {
    return pcb->pc < pcb->line_count;
}

size_t pcb_next_instruction(struct PCB *pcb) {
    size_t i = pcb->line_base + pcb->pc;
    pcb->pc++;
    return i;
}

// 1.2.1.1 set up process sharing
struct PCB *create_process(struct queue *q, const char *filename) {
    struct PCB *pcb = NULL;
    struct PCB *pcb_already_scheduled = program_already_scheduled(q, filename);
    if (pcb_already_scheduled != NULL) {
        pcb = create_process_from_PCB(pcb_already_scheduled);
    }
    else {
        FILE *script = fopen(filename, "rt");
        if (!script) {
            perror("failed to open file for create_process");
            return NULL;
        }
        pcb = create_process_from_FILE(script);
    }
    static pid fresh_pid = 1;
    pcb->pid = fresh_pid++;
    pcb->name = strdup(filename);
    return pcb;
}


struct PCB *create_process_from_FILE(FILE *script) {
    struct PCB *pcb = malloc(sizeof(struct PCB));
    pcb->pid = 0;
    pcb->name = "";
    pcb->next = NULL;
    pcb->pc = 0;
    pcb->line_count = 0;
    pcb->line_base = 0;
    char linebuf[MAX_USER_INPUT];
    while (fgets(linebuf, MAX_USER_INPUT, script) != NULL) {

        size_t index = allocate_line(linebuf);
        if (index == (size_t)(-1)) {
            free_pcb(pcb);
            fclose(script);
            return NULL;
        }

        if (pcb->line_count == 0) {
            pcb->line_base = index;
        }
        pcb->line_count++;
    }
    fclose(script);
    pcb->duration = pcb->line_count;
    return pcb;
}

// 1.2.1.1 set up process sharing
struct PCB *create_process_from_PCB(struct PCB *pcb_already_scheduled) {
    struct PCB *pcb = malloc(sizeof(struct PCB));
    pcb->pid = 0;
    pcb->name = "";
    pcb->next = NULL;
    pcb->pc = 0;
    pcb->line_count = pcb_already_scheduled->line_count;
    pcb->line_base = pcb_already_scheduled->line_base;
    pcb->duration = pcb_already_scheduled->duration;
    return pcb;
}

void free_pcb(struct PCB *pcb) {
    for (size_t ix = pcb->line_base; ix < pcb->line_base + pcb->line_count; ++ix) {
        free_line(ix);
    }
    if (strcmp("", pcb->name)) {
        free(pcb->name);
    }
    free(pcb);
}
