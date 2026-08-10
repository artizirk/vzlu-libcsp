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

#include <csp/arch/csp_queue.h>

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

typedef struct {
	struct k_msgq msgq;
	char * buf;
} csp_zephyr_queue_t;

static k_timeout_t csp_timeout_to_zephyr(uint32_t timeout) {
	return (timeout == CSP_MAX_TIMEOUT) ? K_FOREVER : K_MSEC(timeout);
}

static int csp_queue_errno_to_csp(int err) {
	return (err == 0) ? CSP_QUEUE_OK : CSP_QUEUE_ERROR;
}

csp_queue_handle_t csp_queue_create(int length, size_t item_size) {
	csp_zephyr_queue_t * q = k_malloc(sizeof(csp_zephyr_queue_t));
	if (q == NULL) {
		return NULL;
	}
	q->buf = k_malloc(length * item_size);
	if (q->buf == NULL) {
		k_free(q);
		return NULL;
	}
	k_msgq_init(&q->msgq, q->buf, item_size, length);
	return q;
}

void csp_queue_remove(csp_queue_handle_t queue) {
	csp_zephyr_queue_t * q = queue;
	if (q != NULL) {
		k_free(q->buf);
		k_free(q);
	}
}

int csp_queue_enqueue(csp_queue_handle_t handle, const void *value, uint32_t timeout) {
	csp_zephyr_queue_t * q = handle;
	return csp_queue_errno_to_csp(k_msgq_put(&q->msgq, value, csp_timeout_to_zephyr(timeout)));
}

int csp_queue_enqueue_isr(csp_queue_handle_t handle, const void * value, CSP_BASE_TYPE * pxTaskWoken) {
	csp_zephyr_queue_t * q = handle;
	if (pxTaskWoken != NULL) {
		*pxTaskWoken = 0;
	}
	return csp_queue_errno_to_csp(k_msgq_put(&q->msgq, value, K_NO_WAIT));
}

int csp_queue_dequeue(csp_queue_handle_t handle, void *buf, uint32_t timeout) {
	csp_zephyr_queue_t * q = handle;
	return csp_queue_errno_to_csp(k_msgq_get(&q->msgq, buf, csp_timeout_to_zephyr(timeout)));
}

int csp_queue_dequeue_isr(csp_queue_handle_t handle, void * buf, CSP_BASE_TYPE * pxTaskWoken) {
	csp_zephyr_queue_t * q = handle;
	if (pxTaskWoken != NULL) {
		*pxTaskWoken = 0;
	}
	return csp_queue_errno_to_csp(k_msgq_get(&q->msgq, buf, K_NO_WAIT));
}

int csp_queue_size(csp_queue_handle_t handle) {
	csp_zephyr_queue_t * q = handle;
	return k_msgq_num_used_get(&q->msgq);
}

int csp_queue_size_isr(csp_queue_handle_t handle) {
	return csp_queue_size(handle);
}
