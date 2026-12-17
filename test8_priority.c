/*
 * test8_priority.c - simple kernel64 scheduler test harness
 */

#include <stdio.h>
#include <stdlib.h>

#include "kernel64.h"

/* priority inversion test:
 * P1 priority=10
 * P2 priority=100
 * P3 priority=200
 */

static void do_process(const void *arg)
{
	int ii;

	(void)arg;
	for (ii=0;ii<5;ii++) {
		k64print_ps();
		printf("TESTING: k64yield() ...\n");
		fflush(stdout);
		k64yield();
	}
	printf("TESTING: k64exit() ...\n");
	fflush(stdout);
	k64exit();
}

static void test8_priority(void)
{
	const int priority_list[] = {10, 100, 200};
	int ii;

	printf("TESTING: k64init() ...\n");
	fflush(stdout);
	k64init(0);

	for (ii=0;ii<(int)(sizeof(priority_list)/sizeof(*priority_list));ii++) {
		struct proc64 *p;
		const int pri = priority_list[ii];
		printf("TESTING: k64spawn(...) ...\n");
		fflush(stdout);
		p = k64spawn("do_process", do_process, 0, 0, NULL);
		printf("TESTING: k64renice(..., %d) ...\n", pri);
		fflush(stdout);
		k64renice(p, pri);
		printf("TESTING: p = %p %u \"%s\" %c pri=%d\n", (void *)p, p->pid, p->name, p->state, p->priority);
		fflush(stdout);
	}

	k64print_ps();

	printf("TESTING: k64schedule() ...\n");
	fflush(stdout);
	k64schedule();
	/* NOTREACHED */
}

int main(void)
{
	test8_priority();
	exit(0);
}
