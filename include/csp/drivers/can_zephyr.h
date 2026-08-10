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

#ifndef LIB_CSP_INCLUDE_CSP_DRIVERS_CAN_ZEPHYR_H_
#define LIB_CSP_INCLUDE_CSP_DRIVERS_CAN_ZEPHYR_H_

/**
   @file

   CAN driver (Zephyr).

   This driver requires the CAN driver for target board.
*/

#include <csp/interfaces/csp_if_can.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
   Open CAN and add CSP interface.

   @param[in] device CAN device structure.
   @param[in] ifname CSP interface name.
   @param[in] address CSP address of the interface.
   @param[in] bitrate CAN bitrate.
   @param[in] filter_addr Destination address you want to set in the RX filter.
   @param[in] filter_mask Bit mask you want to set in the RX filter.
   @param[out] return_iface Added interface
   @return #CSP_ERR_NONE on success, otherwise an error code.
*/
int csp_can_open_and_add_interface(const struct device * device, const char * ifname,
				   uint16_t address, uint32_t bitrate,
				   uint16_t filter_addr, uint16_t filter_mask,
				   csp_iface_t ** return_iface);

#ifdef __cplusplus
}
#endif

#endif /* LIB_CSP_INCLUDE_CSP_DRIVERS_CAN_ZEPHYR_H_ */
