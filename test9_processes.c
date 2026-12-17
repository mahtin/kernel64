/*
 * test9_processes.c - simple kernel64 scheduler test harness
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "kernel64.h"

/* 100 processes test:
 * k64pid_to_proc()
 * k64destroy()()
 */

static void do_process(const void *arg)
{
	int ii;
	const int n_times = (int)(intptr_t)arg;

	for (ii=0;ii<n_times;ii++) {
		/* just stop for a bit to let everyone else get some processor time */
		k64pause();
	}
	if (k64process_count(0) <= 2) {
		/* if only us and the idle process left at this point */
		k64print_ps();
	}
	k64exit();
}

static void test9_processes(void)
{
	int ii;

	/* seed them random thingy */
	srand((unsigned int)time(NULL));

	k64init(0);

	for (ii=0;ii<500;ii++) {
		const int n_times = rand() % 10;
		const struct proc64 *p;
		p = k64spawn("do_process", do_process,  (void *)(intptr_t)n_times, 0, NULL);
		if (0) {
			printf("TESTING: p = %p %u \"%s\" %c\n", (void *)p, p->pid, p->name, p->state);
			fflush(stdout);
		}
	}

	printf("TESTING: k64schedule() ...\n");
	fflush(stdout);
	k64schedule();
	/* NOTREACHED */
}

int main(void)
{
	test9_processes();
	exit(0);
}
