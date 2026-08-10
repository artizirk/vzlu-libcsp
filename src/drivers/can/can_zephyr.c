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

#include <csp/interfaces/csp_if_can.h>

#include <csp/csp.h>
#include <csp/drivers/can_zephyr.h>

#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/kernel/thread.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(csp_can_driver);

#define CSP_CAN_RX_MSGQ_TIME_OUT K_MSEC(1000)
#define CSP_CAN_TX_TIME_OUT      K_MSEC(100)
#define CSP_CAN_RX_THREAD_JOIN_TIME_OUT K_MSEC(1500)
#define CSP_CAN_STOP_EVENT (0x01)

/**
 * CAN interface data
 */
typedef struct {
	char name[CSP_IFLIST_NAME_MAX + 1];
	csp_iface_t iface;
	csp_can_interface_data_t ifdata;
	const struct device * device;
	struct k_msgq rx_msgq;
	uint8_t rx_msgq_buf[CONFIG_CSPV1_CAN_RX_MSGQ_DEPTH * sizeof(struct can_frame)];
	struct k_thread rx_thread;
	int filter_id;
	struct k_event stop_can_event;
} can_context_t;

static K_THREAD_STACK_ARRAY_DEFINE(rx_stack,
			CONFIG_CSPV1_CAN_RX_THREAD_NUM, CONFIG_CSPV1_CAN_RX_THREAD_STACK_SIZE);
static uint8_t rx_thread_idx = 0;

static void csp_can_rx_thread(void * arg1, void * arg2, void * arg3) {

	int ret;
	struct can_frame frame;
	struct k_msgq * rx_msgq = arg1;
	csp_iface_t * iface = arg2;
	struct k_event * stop_can_event = arg3;

	while (true) {
		/*
		 * Check if there is a need to stop the RX thread based
		 * on a user's request.
		 */
		if (k_event_wait(stop_can_event, CSP_CAN_STOP_EVENT, false, K_NO_WAIT) != 0) {
			break;
		}

		/* Read CAN frame */
		ret = k_msgq_get(rx_msgq, &frame, CSP_CAN_RX_MSGQ_TIME_OUT);
		if (ret == -EAGAIN) {
			continue;
		} else if (ret < 0) {
			LOG_ERR("[%s] k_msgq_get() failed, errno %d", iface->name, ret);
			break;
		}

		/* Drop frames with invalid size field */
		if (frame.dlc > CAN_MAX_DLEN) {
			LOG_WRN("[%s] discarding invalid size frame", iface->name);
			continue;
		}

		/* CSP requires extended frame format, drop it. */
		if (!(frame.flags & CAN_FRAME_IDE)) {
			LOG_WRN("[%s] discarding Standard ID frame", iface->name);
			continue;
		}

		/* CSP uses data frame only, drop it. */
		if (frame.flags & CAN_FRAME_RTR) {
			LOG_WRN("[%s] discarding RTR frame", iface->name);
			continue;
		}

		/* Call the common CSP CAN RX function. */
		csp_can_rx(iface, frame.id, frame.data, frame.dlc, NULL);
	}
}

static int csp_can_tx_frame(void * driver_data, uint32_t id, const uint8_t * data, uint8_t dlc) {

	int ret = CSP_ERR_NONE;
	struct can_frame frame = {0};
	can_context_t * ctx = driver_data;

	if (dlc > CAN_MAX_DLEN) {
		ret = CSP_ERR_INVAL;
		goto end;
	}

	frame.id = id;
	frame.dlc = dlc;
	frame.flags = CAN_FRAME_IDE;
	memcpy(frame.data, data, dlc);

	ret = can_send(ctx->device, &frame, CSP_CAN_TX_TIME_OUT, NULL, NULL);
	if (ret < 0) {
		LOG_ERR("[%s] can_send() failed, errno %d", ctx->name, ret);
	}

end:
	return ret;
}

static void csp_can_remove_rx_filter(can_context_t * ctx) {

	can_remove_rx_filter(ctx->device, ctx->filter_id);
	ctx->filter_id = -1;
}

static int csp_can_finish_rx_thread(can_context_t * ctx) {

	int ret;

	k_event_set(&ctx->stop_can_event, CSP_CAN_STOP_EVENT);

	ret = k_thread_join(&ctx->rx_thread, CSP_CAN_RX_THREAD_JOIN_TIME_OUT);
	if (ret < 0) {
		LOG_WRN("[%s] Failed to finish the RX thread, but will continue the cleanup. error: %d",
			 ctx->name, ret);
	}

	k_event_clear(&ctx->stop_can_event, CSP_CAN_STOP_EVENT);

	rx_thread_idx--;

	k_msgq_purge(&ctx->rx_msgq);
	k_msgq_cleanup(&ctx->rx_msgq);

	return ret;
}

int csp_can_open_and_add_interface(const struct device * device, const char * ifname,
				    uint16_t address, uint32_t bitrate,
				    uint16_t filter_addr, uint16_t filter_mask,
				    csp_iface_t ** return_iface) {

	int ret;
	k_tid_t rx_tid;
	can_context_t * ctx = NULL;
	const char * name;
	struct can_filter filter = {
		.flags = CAN_FILTER_IDE,
	};

	if (device == NULL) {
		ret = CSP_ERR_INVAL;
		goto end;
	}

	name = ifname ? ifname : device->name;

	if (rx_thread_idx >= CONFIG_CSPV1_CAN_RX_THREAD_NUM) {
		LOG_ERR("[%s] No more RX thread can be created. (MAX: %d) Please check CONFIG_CSPV1_CAN_RX_THREAD_NUM.",
			 name, CONFIG_CSPV1_CAN_RX_THREAD_NUM);
		ret = CSP_ERR_DRIVER;
		goto end;
	}

	ctx = k_calloc(1, sizeof(can_context_t));
	if (ctx == NULL) {
		LOG_ERR("[%s] Failed to allocate %zu bytes from the system heap",
			  name, sizeof(can_context_t));
		ret = CSP_ERR_NOMEM;
		goto end;
	}

	/* Set the each parameter to CAN context. */
	strncpy(ctx->name, name, sizeof(ctx->name) - 1);
	ctx->iface.name = ctx->name;
	ctx->iface.interface_data = &ctx->ifdata;
	ctx->iface.driver_data = ctx;
	ctx->ifdata.tx_func = csp_can_tx_frame;
	ctx->ifdata.cfp_frame_id = 0;
	ctx->device = device;
	ctx->filter_id = -1;
	k_event_init(&ctx->stop_can_event);

	LOG_DBG("INIT %s: device: [%s], local address: %d, bitrate: %d: filter add: %d, filter mask: 0x%04x",
			  ctx->name, device->name, address, bitrate, filter_addr, filter_mask);

	/* Initialize the RX message queue */
	k_msgq_init(&ctx->rx_msgq, ctx->rx_msgq_buf,
						sizeof(struct can_frame), CONFIG_CSPV1_CAN_RX_MSGQ_DEPTH);

	/* Set Bit rate */
	ret = can_set_bitrate(device, bitrate);
	if (ret < 0) {
		LOG_ERR("[%s] can_set_bitrate() failed, error: %d", ctx->name, ret);
		goto cleanup_heap;
	}

	/* Set RX filter to the CFP destination address (v1 framing). */
	filter.id = CFP_MAKE_DST(filter_addr);
	filter.mask = CFP_MAKE_DST(filter_mask);
	ret = can_add_rx_filter_msgq(ctx->device, &ctx->rx_msgq, &filter);
	if (ret < 0) {
		LOG_ERR("[%s] can_add_rx_filter_msgq() failed, error: %d", ctx->name, ret);
		goto cleanup_heap;
	}
	ctx->filter_id = ret;

	/* Add interface to CSP */
	ret = csp_can_add_interface(&ctx->iface);
	if (ret != CSP_ERR_NONE) {
		LOG_ERR("[%s] csp_can_add_interface() failed, error: %d", ctx->name, ret);
		goto cleanup_filter;
	}

	/* Create receive thread */
	rx_tid = k_thread_create(&ctx->rx_thread, rx_stack[rx_thread_idx],
					 K_THREAD_STACK_SIZEOF(rx_stack[rx_thread_idx]),
					 (k_thread_entry_t)csp_can_rx_thread,
					 &ctx->rx_msgq, &ctx->iface, &ctx->stop_can_event,
					 CONFIG_CSPV1_CAN_RX_THREAD_PRIORITY, 0, K_NO_WAIT);
	if (!rx_tid) {
		LOG_ERR("[%s] k_thread_create() failed", ctx->name);
		ret = CSP_ERR_DRIVER;
		goto cleanup_iface;
	}
	rx_thread_idx++;

	/* Enable CAN */
	ret = can_start(device);
	if (ret < 0) {
		LOG_ERR("[%s] can_start() failed, error: %d", ctx->name, ret);
		goto cleanup_thread;
	}

	if (return_iface) {
		*return_iface = &ctx->iface;
	}

	return ret;

	/*
	 * The following section is for restoring acquired resources when
	 * something fails. Unfortunately, we can't take any action if the
	 * restoration process fails, so we proceed with the remaining
	 * cleanup.
	 */
cleanup_thread:
	(void)csp_can_finish_rx_thread(ctx);

cleanup_iface:
	/*
	 * Note: libcsp v1 has no csp_can_remove_interface()/csp_iflist_remove(),
	 * so the interface stays registered in the iflist. Only the driver side
	 * is cleaned up here.
	 */

cleanup_filter:
	csp_can_remove_rx_filter(ctx);

cleanup_heap:
	k_free(ctx);

end:
	return ret;
}
