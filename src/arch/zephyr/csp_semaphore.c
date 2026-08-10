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

#include <csp/arch/csp_semaphore.h>

static int csp_sem_errno_to_csp(int val) {
	return (val == 0) ? CSP_SEMAPHORE_OK : CSP_SEMAPHORE_ERROR;
}

static k_timeout_t csp_timeout_to_zephyr(uint32_t timeout) {
	return (timeout == CSP_MAX_TIMEOUT) ? K_FOREVER : K_MSEC(timeout);
}

int csp_mutex_create(csp_mutex_t * mutex) {
	k_mutex_init(mutex);
	return CSP_SEMAPHORE_OK;
}

int csp_mutex_remove(csp_mutex_t * mutex) {
	ARG_UNUSED(mutex);
	return CSP_SEMAPHORE_OK;
}

int csp_mutex_lock(csp_mutex_t * mutex, uint32_t timeout) {
	return csp_sem_errno_to_csp(k_mutex_lock(mutex, csp_timeout_to_zephyr(timeout)));
}

int csp_mutex_unlock(csp_mutex_t * mutex) {
	k_mutex_unlock(mutex);
	return CSP_SEMAPHORE_OK;
}

int csp_bin_sem_create(csp_bin_sem_handle_t * sem) {
	k_sem_init(sem, 1, 1);
	return CSP_SEMAPHORE_OK;
}

int csp_bin_sem_remove(csp_bin_sem_handle_t * sem) {
	ARG_UNUSED(sem);
	return CSP_SEMAPHORE_OK;
}

int csp_bin_sem_wait(csp_bin_sem_handle_t * sem, uint32_t timeout) {
	return csp_sem_errno_to_csp(k_sem_take(sem, csp_timeout_to_zephyr(timeout)));
}

int csp_bin_sem_post(csp_bin_sem_handle_t * sem) {
	k_sem_give(sem);
	return CSP_SEMAPHORE_OK;
}

int csp_bin_sem_post_isr(csp_bin_sem_handle_t * sem, CSP_BASE_TYPE * pxTaskWoken) {
	if (pxTaskWoken != NULL) {
		*pxTaskWoken = 0;
	}
	return csp_bin_sem_post(sem);
}
