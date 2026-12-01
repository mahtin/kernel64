/*
 * test2_kernel.c - simple kernel64 scheduler test harness
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kernel64.h"

struct _a {
	char *name;
	int count;
};

static void test_proc(const void *arg)
{
	const char *name = ((struct _a *)arg)->name;
	const int count = ((struct _a *)arg)->count;
	int ii;

	printf("TESTING: [%s] starting\n", name);
	fflush(stdout);
	for (ii=0;ii<count;ii++) {
		printf("TESTING: [%s] iteration %d\n", name, ii);
		fflush(stdout);
		if (ii == 0)
			k64print_ps();
		/* be nice - yield to other processes */
		k64yield();
	}

	k64print_ps();
	printf("TESTING: [%s] now exiting...\n", name);
	fflush(stdout);
	k64exit();
	printf("TESTING: [%s] WHY ARE WE HERE?\n", name);
	fflush(stdout);
}

static void test_proc_stack(const void *arg)
{
	char on_stack_allocation[512];			/* size is a hack but works - slowly eat up the stack */
	int depth = (int)(intptr_t)arg;

	memset(on_stack_allocation, 0x00, sizeof(on_stack_allocation));

	if (k64stack_overflowed(NULL)) {
		printf("TESTING: DONE! STACK OVERFLOWED\n");
		fflush(stdout);
		k64exit();
	}

	if (depth < 1024) {
		printf("TESTING: [%s] test_proc_stack(%d)\n", "procS", depth);
		fflush(stdout);
		k64print_ps();
		k64yield();
		test_proc_stack((void *)(intptr_t)(depth+1));	/* FORCEFULLY destroy the stack via recursive calls */
		return;
	}
	printf("TESTING: DONE!\n");
	fflush(stdout);
	k64exit();
}

static void test2_kernel(void)
{
	struct _a argA, argB, argC;
	const size_t stack_size = 8 * 1024;		/* one day we work out what size is really needed */
	const struct proc64 *p;

	k64init(0);
	printf("k64init() done\n");
	fflush(stdout);

	argA.name = "procA"; argA.count=5;
	p = k64spawn(argA.name, test_proc, (void *)&argA, stack_size, NULL);
	k64print_ps();
	printf("TESTING: p = %p %u \"%s\" %c\n", (void *)p, p->pid, p->name, p->state);
	fflush(stdout);

	argB.name = "procB"; argB.count=7;
	p = k64spawn(argB.name, test_proc, (void *)&argB, stack_size, NULL);
	k64print_ps();
	printf("TESTING: p = %p %u \"%s\" %c\n", (void *)p, p->pid, p->name, p->state);
	fflush(stdout);

	argC.name = "procC"; argC.count=11;
	p = k64spawn(argC.name, test_proc, (void *)&argC, stack_size, NULL);
	k64print_ps();
	printf("TESTING: p = %p %u \"%s\" %c\n", (void *)p, p->pid, p->name, p->state);
	fflush(stdout);

	p = k64spawn("procS", test_proc_stack, (void *)0, 0, NULL);
	printf("TESTING: p = %p %u \"%s\" %c\n", (void *)p, p->pid, p->name, p->state);
	fflush(stdout);

	printf("TESTING: about to loop on schedule ...\n");
	fflush(stdout);

	while (k64has_a_process_to_run()) {
		k64print_ps();
		printf("TESTING: k64schedule being called ...\n");
		fflush(stdout);
		k64schedule();
		printf("TESTING: k64schedule returned\n");
		fflush(stdout);
		k64print_ps();
	}
	k64print_ps();
	printf("TESTING: scheduler returned - hence no more processes\n");
	fflush(stdout);
}

int main(void)
{
	test2_kernel();
	exit(0);
}
