/*
 * Copyright (c) 2021 Apple Inc. All rights reserved.
 * Copyright (C) 2026 Lubos Dolezel
 * SPDX-License-Identifier: APSL-2.0
 */

#ifndef DARLING_PTHREAD_WORKGROUP_PRIVATE_H
#define DARLING_PTHREAD_WORKGROUP_PRIVATE_H

#include <pthread/pthread.h>

__BEGIN_DECLS

struct os_workgroup_s;

#define PTHREAD_WORKGROUP_FUNCTIONS_VERSION 1

struct pthread_workgroup_functions_s {
	int pwgf_version;
	int (*pwgf_create_with_workgroup)(pthread_t *, struct os_workgroup_s *,
			const pthread_attr_t *, void *(*)(void *), void *);
};

__API_AVAILABLE(macos(12.0), ios(15.0), tvos(15.0), watchos(8.0))
void pthread_install_workgroup_functions_np(const struct pthread_workgroup_functions_s *);

__API_AVAILABLE(macos(12.0), ios(15.0), tvos(15.0), watchos(8.0))
int pthread_create_with_workgroup_np(pthread_t *, struct os_workgroup_s *,
		const pthread_attr_t *, void *(*)(void *), void *);

__END_DECLS

#endif
