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

#include <csp/arch/csp_clock.h>

#include <zephyr/kernel.h>

__attribute__((weak)) void csp_clock_get_time(csp_timestamp_t * time) {

	int64_t uptime_ms = k_uptime_get();
	time->tv_sec = (uint32_t)(uptime_ms / 1000);
	time->tv_nsec = (uint32_t)((uptime_ms % 1000) * 1000000);
}

__attribute__((weak)) int csp_clock_set_time(const csp_timestamp_t * time) {
	ARG_UNUSED(time);
	return CSP_ERR_INVAL;
}
