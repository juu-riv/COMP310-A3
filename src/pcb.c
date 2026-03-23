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

// 1.2.2 extend the OS shell with demand paging
size_t pcb_next_instruction(struct PCB *pcb) {
    if (pcb->pc >= pcb->line_count) { return (size_t) -1; }

    size_t pc = pcb->pc;
    int page = pc / FRAME_SIZE;
    if (pcb->program->page_table[page] == -1) { return (size_t) -1; }
    int offset = pc % FRAME_SIZE;
    int frame = pcb->program->page_table[page];

    return frame * FRAME_SIZE + offset;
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
        pcb = create_process_from_FILE(script, filename);
    }

    static pid fresh_pid = 1;
    pcb->pid = fresh_pid++;

    return pcb;
}

// 1.2.1.2 partitioning the shell memory
struct PCB *create_process_from_FILE(FILE *script, const char *filename) {
    struct PCB *pcb = malloc(sizeof(struct PCB));
    pcb->pid = 0;
    pcb->pc = 0;
    pcb->line_count = 0;

    int capacity = 1;
    pcb->program = malloc(sizeof(struct program));
    pcb->program->name = strdup(filename);
    pcb->program->page_table = malloc(sizeof(size_t) * capacity);
    pcb->program->page_count = 0;

    pcb->next = NULL;

    char *lines[FRAME_SIZE] = {NULL};
    int lines_index = 0;

    char linebuf[MAX_USER_INPUT];
    while (fgets(linebuf, MAX_USER_INPUT, script) != NULL) {
        lines[lines_index] = strdup(linebuf);
        lines_index++;
        pcb->line_count++;

        if (lines_index == FRAME_SIZE) {

            if (pcb->program->page_count >= capacity) {
                capacity *= 2;
                pcb->program->page_table = realloc(pcb->program->page_table, sizeof(size_t) * capacity);
            }
            // 1.2.2.2 code loading
            size_t page = pcb->program->page_count;
            if (page < 2) {
                int frame = load_page(lines, pcb->program, pcb->program->page_count);
                if (frame == -1) {
                    free_pcb(pcb);
                    fclose(script);
                    return NULL;
                }
                pcb->program->page_table[pcb->program->page_count] = frame;
            }
            else {
                pcb->program->page_table[pcb->program->page_count] = -1;
            }
            pcb->program->page_count++;


            for (int i = 0; i < FRAME_SIZE; i++) {
                free(lines[i]);
                lines[i] = NULL;
            }
            lines_index = 0;
        }
    }

    if (lines_index > 0) {
        if (pcb->program->page_count >= capacity) {
            capacity *= 2;
            pcb->program->page_table = realloc(pcb->program->page_table, sizeof(size_t) * capacity);
        }

        size_t page = pcb->program->page_count;
        if (page < 2) {
            int frame = load_page(lines, pcb->program, pcb->program->page_count);
            if (frame == -1) {
                free_pcb(pcb);
                fclose(script);
                return NULL;
            }
            pcb->program->page_table[pcb->program->page_count] = frame;
        }
        else {
            pcb->program->page_table[pcb->program->page_count] = -1;
        }
        pcb->program->page_count++;

        for (int i = 0; i < FRAME_SIZE; i++) {
            if (lines[i] != NULL) {
                free(lines[i]);
                lines[i] = NULL;
            }
        }
        lines_index = 0;

    }
    fclose(script);
    pcb->duration = pcb->line_count;
    return pcb;
}

// 1.2.1.1 set up process sharing
// 1.2.1.2 partitioning the shell memory
struct PCB *create_process_from_PCB(struct PCB *pcb_already_scheduled) {
    struct PCB *pcb = malloc(sizeof(struct PCB));
    pcb->pid = 0;
    pcb->pc = 0;
    pcb->duration = pcb_already_scheduled->duration;
    pcb->line_count = pcb_already_scheduled->line_count;
    pcb->program = pcb_already_scheduled->program;
    pcb->next = NULL;
    return pcb;
}

void free_pcb(struct PCB *pcb) {
    free(pcb);
}
