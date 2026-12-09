/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0-only */
/* SPDX-FileCopyrightText: Copyright Amazon.com, Inc. or its affiliates. All rights reserved. */

#ifndef _EFA_CACHELINE_H
#define _EFA_CACHELINE_H

#include <assert.h>
#include <stddef.h>

/*
 * Compile time checks of where a struct's members sit in cache lines. A
 * struct laid out for its cache footprint states the layout with these, so a
 * change that moves a member to another line fails to build.
 */

#define EFA_CACHELINE_SIZE	(64)

#define EFA_CACHELINE_OF(off)	((off) / EFA_CACHELINE_SIZE)
#define EFA_FIELD_END(type, m)	(offsetof(type, m) + sizeof(((type *) 0)->m) - 1)

/** Member m of type lies entirely in cache line cl. */
#define EFA_ASSERT_FIELD_IN_CACHELINE(type, m, cl)				\
	static_assert(EFA_CACHELINE_OF(offsetof(type, m)) == (cl) &&		\
		      EFA_CACHELINE_OF(EFA_FIELD_END(type, m)) == (cl),		\
		      #type "." #m " must be in cache line " #cl)

/** Member m starts a cache line. */
#define EFA_ASSERT_FIELD_STARTS_CACHELINE(type, m)				\
	static_assert(offsetof(type, m) % EFA_CACHELINE_SIZE == 0,		\
		      #type "." #m " must start a cache line")

/** Member m spans at most n cache lines. */
#define EFA_ASSERT_FIELD_MAX_CACHELINES(type, m, n)				\
	static_assert(EFA_CACHELINE_OF(EFA_FIELD_END(type, m)) -		\
		      EFA_CACHELINE_OF(offsetof(type, m)) < (n),		\
		      #type "." #m " must fit in " #n " cache lines")

/**
 * Member m lies entirely in cache line cl, counted from member first, which
 * starts a cache line. For members that follow a member whose size depends on
 * the platform or the build, such as an embedded util struct.
 */
#define EFA_ASSERT_FIELD_IN_CACHELINE_FROM(type, first, m, cl)			\
	static_assert(EFA_CACHELINE_OF(offsetof(type, m) -			\
				       offsetof(type, first)) == (cl) &&	\
		      EFA_CACHELINE_OF(EFA_FIELD_END(type, m) -			\
				       offsetof(type, first)) == (cl),		\
		      #type "." #m " must be in cache line " #cl " from " #first)

/** Type fits in n cache lines. */
#define EFA_ASSERT_MAX_CACHELINES(type, n)					\
	static_assert(sizeof(type) <= (n) * EFA_CACHELINE_SIZE,			\
		      #type " must fit in " #n " cache lines")

#endif
