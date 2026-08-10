/*
Cubesat Space Protocol - A small network-layer protocol designed for Cubesats
Copyright (C) 2012 GomSpace ApS (http://www.gomspace.com)
Copyright (C) 2012 AAUSAT3 Project (http://aausat3.space.aau.dk)

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
*/

#include <csp/arch/csp_thread.h>

#include <zephyr/kernel.h>

typedef struct {
	csp_thread_func_t func;
	void * param;
} csp_zephyr_thread_arg_t;

static void csp_zephyr_thread_entry(void *p1, void *p2, void *p3) {
	csp_zephyr_thread_arg_t * arg = p1;
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	arg->func(arg->param);
	k_free(arg);
	k_thread_abort(k_current_get());
}

int csp_thread_create(csp_thread_func_t func, const char * const thread_name,
		unsigned int stack_size, void * parameter, unsigned int priority,
		csp_thread_handle_t * handle) {
	ARG_UNUSED(thread_name);

	struct k_thread * thread = k_malloc(sizeof(struct k_thread));
	if (thread == NULL) {
		return CSP_ERR_NOMEM;
	}

	k_thread_stack_t * stack = k_thread_stack_alloc(stack_size, 0);
	if (stack == NULL) {
		k_free(thread);
		return CSP_ERR_NOMEM;
	}

	csp_zephyr_thread_arg_t * arg = k_malloc(sizeof(csp_zephyr_thread_arg_t));
	if (arg == NULL) {
		k_thread_stack_free(stack);
		k_free(thread);
		return CSP_ERR_NOMEM;
	}
	arg->func = func;
	arg->param = parameter;

	k_thread_create(thread, stack, stack_size, csp_zephyr_thread_entry, arg, NULL, NULL,
			priority, 0, K_NO_WAIT);
	k_thread_name_set(thread, thread_name);

	if (handle != NULL) {
		*handle = thread;
	}

	return CSP_ERR_NONE;
}

void csp_thread_exit(void) {
	k_thread_abort(k_current_get());
}

void csp_sleep_ms(unsigned int time_ms) {
	k_msleep(time_ms);
}
