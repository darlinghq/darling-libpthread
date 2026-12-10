/*
 * Copyright (C) 2026 Lubos Dolezel
 * SPDX-License-Identifier: APSL-2.0
 */

#include "internal.h"

#define PTHREAD_WORKGROUP_SPI 1
#include "pthread/workgroup_private.h"

/* Libdispatch supplies a static callback table and owns workgroup semantics. */
static const struct pthread_workgroup_functions_s *workgroup_functions;

void
pthread_install_workgroup_functions_np(const struct pthread_workgroup_functions_s *functions)
{
	const struct pthread_workgroup_functions_s *expected = NULL;
	if (!__atomic_compare_exchange_n(&workgroup_functions, &expected, functions,
			false, __ATOMIC_RELEASE, __ATOMIC_RELAXED)) {
		PTHREAD_CLIENT_CRASH((uintptr_t)expected, "workgroup functions already installed");
	}
}

int
pthread_create_with_workgroup_np(pthread_t *thread, os_workgroup_t group,
		const pthread_attr_t *attr, void *(*start)(void *), void *arg)
{
	const struct pthread_workgroup_functions_s *functions =
			__atomic_load_n(&workgroup_functions, __ATOMIC_ACQUIRE);
	if (functions == NULL) {
		PTHREAD_CLIENT_CRASH(0, "workgroup functions not yet installed");
	}

	return functions->pwgf_create_with_workgroup(thread, group, attr, start, arg);
}
