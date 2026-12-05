/*
 * Copyright (C) 2026 Lubos Dolezel
 *
 * ___chkstk_darwin, which compilers call before a frame or alloca larger than a page, checks the request against
 * the calling thread's stack bounds in its pthread structure (pthread_self(), the first slot of the Darwin TSD).
 * A request that fits the stack returns; one larger than the stack faults (SIGSEGV), as POSIX wants of a stack
 * overflow. This test makes both kinds of request on the main thread and on a secondary thread, and checks that the
 * thread's stack bounds are what the routine sees: a request just short of the free stack below the caller returns.
 *
 * Build for i386: guest-cc.sh -a i386 -t 10.13 -o i386_chkstk i386_chkstk.c
 * Prints PASS and exits 0 on success.
 */
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#if !defined(__i386__)
#error "this test is for the i386 slice"
#endif

static int failures;

static void check(int ok, const char *what)
{
	printf("%s: %s\n", ok ? "ok" : "FAIL", what);
	if (!ok)
		failures++;
}

// The routine takes its size in %eax, so it is called from asm. It is called through a pointer the dynamic linker
// binds at load: a lazy binding stub would need the stack aligned at the call.
extern void thread_chkstk_darwin(void);
static void (*volatile chkstk_fn)(void) = thread_chkstk_darwin;

static void chkstk(uint32_t size)
{
	__asm__ volatile("calll *%1" : "+a"(size) : "r"(chkstk_fn) : "memory", "cc");
}

static sigjmp_buf jb;

static void on_segv(int sig)
{
	(void)sig;
	siglongjmp(jb, 1);
}

// Whether a request of `size` bytes faults.
static int faults(uint32_t size)
{
	if (sigsetjmp(jb, 1) != 0)
		return 1;
	chkstk(size);
	return 0;
}

static void run(const char *where)
{
	char what[160];
	pthread_t self = pthread_self();
	uintptr_t addr = (uintptr_t)pthread_get_stackaddr_np(self);
	size_t size = pthread_get_stacksize_np(self);
	uintptr_t here = (uintptr_t)&what;

	snprintf(what, sizeof(what), "%s: small requests return", where);
	check(!faults(1 << 8) && !faults(1 << 12), what);

	// most of the stack that is left below this frame
	uint32_t left = (uint32_t)(here - (addr - size));
	snprintf(what, sizeof(what), "%s: a request of most of the free stack (%u of %u bytes) returns", where,
		left - 64 * 1024, left);
	check(left > 128 * 1024 && !faults(left - 64 * 1024), what);

	snprintf(what, sizeof(what), "%s: a request larger than the stack faults", where);
	check(faults((uint32_t)size + (16u << 20)), what);
}

static void *thread_main(void *arg)
{
	run((const char *)arg);
	return NULL;
}

int main(void)
{
	stack_t ss = { .ss_sp = malloc(1 << 16), .ss_size = 1 << 16 };
	struct sigaction sa = { .sa_handler = on_segv, .sa_flags = SA_ONSTACK | SA_NODEFER };
	sigemptyset(&sa.sa_mask);
	sigaltstack(&ss, NULL);
	sigaction(SIGSEGV, &sa, NULL);
	sigaction(SIGBUS, &sa, NULL);

	run("main thread");

	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, 1 << 20);
	pthread_t t;
	pthread_create(&t, &attr, thread_main, "secondary thread");
	pthread_join(t, NULL);

	printf("%s\n", failures ? "FAIL" : "PASS");
	return failures ? 1 : 0;
}
