#include <stddef.h>
#include "queue.h"
#include "pcb.h"
int interpreter(char *command_args[], int args_size);
int help();

void handle_page_fault(struct PCB *pcb, int page, struct queue *q);
struct PCB *run_pcb_to_completion(struct PCB *pcb);
struct PCB *run_pcb_for_n_steps(struct PCB *pcb, size_t n);