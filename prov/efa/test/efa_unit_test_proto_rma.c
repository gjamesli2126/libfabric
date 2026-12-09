/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0-only */
/* SPDX-FileCopyrightText: Copyright Amazon.com, Inc. or its affiliates. All
 * rights reserved. */

#include "efa_unit_tests.h"
#include "efa_proto_rma.h"
#include "efa_proto_mr.h"
#include "efa_proto_pke_nonreq.h"
#include "efa_proto_pkt_type.h"
#include "efa_proto_cq.h"

static bool test_efa_proto_rma_should_write_using_rdma_helper(
		struct efa_proto_ep *ep, struct efa_proto_peer *peer,
		struct efa_proto_ope *txe, bool use_device_rdma,
		bool homogeneous_peers, bool use_p2p,
		bool use_unsolicited_write_recv)
{
	uint32_t efa_device_caps_orig;
	bool result;

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_WRITE;

	ep->use_device_rdma = use_device_rdma;
	ep->homogeneous_peers = homogeneous_peers;
	if (use_device_rdma)
		ep->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	if (use_unsolicited_write_recv)
		ep->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;

	result = efa_proto_rma_should_write_using_rdma(ep, txe, peer, use_p2p);

	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
	return result;
}

/**
 * @brief Test that FI_REMOTE_CQ_DATA with multiple IOVs returns false
 *
 * When FI_REMOTE_CQ_DATA is set and iov_count > 1, the function should
 * return false to use send emulation instead of RDMA write.
 */
void test_efa_proto_rma_should_write_using_rdma_remote_cq_data_multiple_iovs_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 2;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_false(result);
}

/**
 * @brief Test that FI_REMOTE_CQ_DATA with multiple RMA IOVs returns false
 *
 * When FI_REMOTE_CQ_DATA is set and rma_iov_count > 1, the function should
 * return false to use send emulation instead of RDMA write.
 */
void test_efa_proto_rma_should_write_using_rdma_remote_cq_data_multiple_rma_iovs_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 2;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_false(result);
}

/**
 * @brief Test that use_device_rdma false returns false
 *
 * When use_device_rdma is false, the function should return false
 * regardless of other conditions.
 */
void test_efa_proto_rma_should_write_using_rdma_use_device_rdma_false_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, false, true, true, true);
	assert_false(result);
}

/**
 * @brief Test that peer without RDMA write support returns false
 *
 * When peer doesn't support RDMA write, the function should return false
 * even when other conditions are favorable.
 */
void test_efa_proto_rma_should_write_using_rdma_peer_no_rdma_write_support_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = 0; // No RDMA write support
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, false, true, true);
	assert_false(result);
}

/**
 * @brief Test that lack of P2P support returns false
 *
 * When use_p2p is false, the function should return false regardless
 * of RDMA write support status.
 */
void test_efa_proto_rma_should_write_using_rdma_no_p2p_support_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, false, true);
	assert_false(result);
}

/**
 * @brief Test that P2P and RDMA write support returns true
 *
 * When use_p2p is true and both endpoint and peer support RDMA write,
 * the function should return true to use RDMA write.
 */
void test_efa_proto_rma_should_write_using_rdma_p2p_and_rdma_write_support_returns_true(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_true(result);
}

/**
 * @brief Test that FI_REMOTE_CQ_DATA with single IOVs and RDMA support returns true
 *
 * When FI_REMOTE_CQ_DATA is set with single IOV/RMA IOV and both P2P and
 * RDMA write are supported, the function should return true.
 */
void test_efa_proto_rma_should_write_using_rdma_remote_cq_data_single_iovs_with_rdma_support(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE | EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_true(result);
}

/**
 * @brief Test that FI_REMOTE_CQ_DATA with peer w/o unsolicited write recv return false
 *
 * When FI_REMOTE_CQ_DATA is set with single IOV/RMA IOV and both P2P and
 * RDMA write are supported, but peer doesn't support unsolicited write recv,
 * the function should return false.
 */
void test_efa_proto_rma_should_write_using_rdma_unsolicited_write_recv_not_match(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer *peer;
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;
	struct efa_ep_addr raw_addr = {0};
	size_t raw_addr_len = sizeof(struct efa_ep_addr);
	int err, num_addr;
	fi_addr_t peer_addr;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);
	/* create a fake peer */
	err = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(err, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	num_addr = fi_av_insert(resource->av, &raw_addr, 1, &peer_addr, 0, NULL);
	assert_int_equal(num_addr, 1);

	/*
	 * Fake a peer that has made handshake and
	 * does not support unsolicited write recv
	 */
	peer = efa_proto_ep_get_peer_explicit(ep, peer_addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	peer->extra_info[0] &= ~EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	/* make sure shm is not used */
	peer->is_local = false;

	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, peer, &txe, true, false, true, true);
	assert_false(result);
}

/**
 * @brief FI_REMOTE_CQ_DATA above the WQE cap must use the emulated path.
 *
 * A writedata larger than one WQE would be segmented into several
 * WRITE_WITH_IMM WQEs, each delivering its own target CQE with only the
 * segment length. The selector must return false so the emulated write path
 * is used, which delivers exactly one FI_REMOTE_CQ_DATA completion.
 */
void test_efa_proto_rma_should_write_using_rdma_writedata_above_cap_returns_false(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;
	size_t max_rdma_size_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	max_rdma_size_orig = efa_proto_ep_domain(ep)->device->max_rdma_size;
	efa_proto_ep_domain(ep)->device->max_rdma_size = 64;

	/* one byte over the cap: must decline the native write-with-imm path */
	txe.total_len = 65;
	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_false(result);

	efa_proto_ep_domain(ep)->device->max_rdma_size = max_rdma_size_orig;
}

/**
 * @brief FI_REMOTE_CQ_DATA at or below the WQE cap still uses write-with-imm.
 *
 * A writedata that fits one WQE delivers a single target CQE, so the native
 * path is correct and preferred.
 */
void test_efa_proto_rma_should_write_using_rdma_writedata_at_cap_returns_true(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;
	size_t max_rdma_size_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	max_rdma_size_orig = efa_proto_ep_domain(ep)->device->max_rdma_size;
	efa_proto_ep_domain(ep)->device->max_rdma_size = 64;

	/* exactly the cap: one WQE, one target CQE, native path is fine */
	txe.total_len = 64;
	result = test_efa_proto_rma_should_write_using_rdma_helper(
			ep, &peer, &txe, true, true, true, true);
	assert_true(result);

	efa_proto_ep_domain(ep)->device->max_rdma_size = max_rdma_size_orig;
}

/**
 * @brief A FI_WRITE-only source MR must not select a read based write.
 *
 * The emulated read based write protocol has the peer RDMA-read the source
 * buffer, which a FI_WRITE-only MR does not permit. The selector must decline
 * it (so a send based protocol is used) yet still allow it for a source MR
 * that grants remote read.
 */
void test_efa_proto_rma_should_write_using_longread_write_only_mr(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_mr mr = {0};
	struct efa_proto_ep *ep;
	uint32_t caps_orig;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_READ;
	ep->use_device_rdma = true;
	ep->homogeneous_peers = true;
	ep->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_READ;

	txe.desc[0] = &mr;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;
	txe.total_len = 1024;

	/* FI_WRITE-only source MR: declined regardless of p2p / rdma-read. */
	mr.has_remote_read = false;
	assert_false(efa_proto_rma_should_write_using_longread(ep, &txe, &peer,
							       true));

	/* Source MR that grants remote read: not vetoed by the MR gate. */
	mr.has_remote_read = true;
	assert_true(efa_proto_rma_should_write_using_longread(ep, &txe, &peer,
							      true));

	g_efa_selected_device_list[0].device_caps = caps_orig;
}

/*
 * Notified-write selection tests. efa_proto_rma_should_write_notified() decides
 * whether a FI_REMOTE_CQ_DATA write above the WQE cap uses the native notified
 * write (plain RDMA writes + NOTIFY) instead of the emulated fallback.
 */
static bool test_should_write_notified_helper(struct efa_proto_ep *ep,
					      struct efa_proto_peer *peer,
					      struct efa_proto_ope *txe,
					      bool homogeneous, bool use_p2p,
					      size_t max_rdma_size)
{
	uint32_t caps_orig = g_efa_selected_device_list[0].device_caps;
	size_t cap_orig = efa_proto_ep_domain(ep)->device->max_rdma_size;
	bool result;

	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_WRITE;
	ep->use_device_rdma = true;
	ep->homogeneous_peers = homogeneous;
	ep->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;
	efa_proto_ep_domain(ep)->device->max_rdma_size = max_rdma_size;

	result = efa_proto_rma_should_write_notified(ep, txe, peer, use_p2p);

	efa_proto_ep_domain(ep)->device->max_rdma_size = cap_orig;
	g_efa_selected_device_list[0].device_caps = caps_orig;
	return result;
}

/* A negotiated peer and a writedata above the cap -> notified write. */
void test_efa_proto_rma_should_write_notified_negotiated(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;
	peer.p2p_supported = true;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	/* cap-1 and cap stay on the native single-WQE / fallback path. */
	txe.total_len = 63;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
	txe.total_len = 64;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
	/* cap+1 negotiated -> notified write. */
	txe.total_len = 65;
	assert_true(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
}

/* Capability absent (peer does not advertise) or unknown (no handshake) -> fallback. */
void test_efa_proto_rma_should_write_notified_capability(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;
	txe.total_len = 65;
	peer.p2p_supported = true;

	/* Absent: handshake received but the WRITE_NOTIFY bit is not set. */
	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, false, true, 64));

	/* Unknown: no handshake yet. */
	peer.flags = 0;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, false, true, 64));

	/* homogeneous_peers without a handshake is still not enough. */
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
}

/* DC, inject, multi-iov and plain (no CQ data) writes never use notified write. */
void test_efa_proto_rma_should_write_notified_excluded(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;
	peer.p2p_supported = true;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;
	txe.total_len = 65;

	/* plain segmented fi_write (no FI_REMOTE_CQ_DATA): control, stays native. */
	txe.fi_flags = 0;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));

	txe.fi_flags = FI_REMOTE_CQ_DATA | FI_DELIVERY_COMPLETE;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));

	txe.fi_flags = FI_REMOTE_CQ_DATA | FI_INJECT;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));

	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 2;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
	txe.iov_count = 1;
	txe.rma_iov_count = 2;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
}

/* Either cap input can be the limiting one; cap+1 relative to it uses notified write. */
void test_efa_proto_rma_should_write_notified_cap_sources(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;
	size_t seg_orig;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;
	peer.p2p_supported = true;
	txe.fi_flags = FI_REMOTE_CQ_DATA;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	seg_orig = efa_env.efa_write_segment_size;

	/* device max_rdma_size is the limiter (segment size large). */
	efa_env.efa_write_segment_size = 1024;
	txe.total_len = 65;
	assert_true(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));
	txe.total_len = 64;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 64));

	/* efa_write_segment_size is the limiter (device max large). */
	efa_env.efa_write_segment_size = 64;
	txe.total_len = 65;
	assert_true(test_should_write_notified_helper(ep, &peer, &txe, true, true, 4096));
	txe.total_len = 64;
	assert_false(test_should_write_notified_helper(ep, &peer, &txe, true, true, 4096));

	efa_env.efa_write_segment_size = seg_orig;
}

/*
 * Target visibility gate (efa_proto_write_notify_target_ok): accept a strict
 * host remote-write MR, decline relaxed-ordering, HMEM, and an unknown key.
 */
void test_efa_proto_write_notify_target_check(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct fid_mr *mr = NULL;
	struct efa_proto_mr *proto_mr;
	char *buf;
	uint64_t key, addr;
	enum fi_hmem_iface iface_orig;
	uint64_t flags_orig;
	int ret;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid.fid);

	buf = malloc(4096);
	assert_non_null(buf);
	ret = fi_mr_reg(resource->domain, buf, 4096, FI_REMOTE_WRITE, 0, 0, 0,
			&mr, NULL);
	assert_int_equal(ret, 0);
	key = fi_mr_key(mr);
	addr = (uint64_t) buf; /* ep uses FI_MR_VIRT_ADDR */
	proto_mr = fi_mr_desc(mr);

	/* strict host remote-write MR: accept */
	assert_true(efa_proto_write_notify_target_ok(ep, addr, 4096, key));

	/* unknown key: decline */
	assert_false(efa_proto_write_notify_target_ok(ep, addr, 4096, key + 777));

	/* relaxed ordering: decline */
	flags_orig = proto_mr->flags;
	proto_mr->flags |= FI_EFA_MR_RELAXED_ORDERING;
	assert_false(efa_proto_write_notify_target_ok(ep, addr, 4096, key));
	proto_mr->flags = flags_orig;

	/* non-host (HMEM) memory: decline */
	iface_orig = proto_mr->efa_mr.iface;
	proto_mr->efa_mr.iface = FI_HMEM_CUDA;
	assert_false(efa_proto_write_notify_target_ok(ep, addr, 4096, key));
	proto_mr->efa_mr.iface = iface_orig;

	/* still accepted after restoring */
	assert_true(efa_proto_write_notify_target_ok(ep, addr, 4096, key));

	fi_close(&mr->fid);
	free(buf);
}

/* ======================================================================
 * Notified write (CHECK / CHECK_RSP / NOTIFY) cmocka tests
 * ====================================================================== */

#define NW_CAP 64			/* small WQE cap for these tests */
#define NW_LEN (3 * NW_CAP + 1)		/* 193 -> 4 segments (64,64,64,1) */

struct nw_env {
	size_t seg_orig;
	uint32_t caps_orig;
	size_t rdma_orig;
};

/* Set up a peer that has negotiated the notified write, a small WQE cap, and
 * RDMA write + p2p. Saves the globals it changes into *sav. */
/* Mocks and their call counters, defined below; forward-declared for nw_setup. */
static int g_nw_wr_calls;
static int g_nw_wr_fail_call;
static int g_nw_send_calls;
static int g_nw_send_fail_call;
static int nw_mock_post_write(struct efa_qp *qp, const struct ibv_sge *sge_list,
			      size_t sge_count, const struct ibv_data_buf *idl,
			      bool use_inline, uint32_t rkey, uint64_t raddr,
			      uintptr_t wr_id, uint64_t data, uint64_t flags,
			      struct efa_ah *ah, uint32_t qpn, uint32_t qkey,
			      const struct efa_comp_action_wr *sig);
static int nw_mock_post_send(struct efa_qp *qp, const struct ibv_sge *sge_list,
			     const struct ibv_data_buf *idl, size_t iov_count,
			     bool use_inline, uintptr_t wr_id, uint64_t data,
			     uint64_t flags, struct efa_ah *ah, uint32_t qpn,
			     uint32_t qkey);

static struct efa_proto_peer *nw_setup(struct efa_resource *resource,
				       struct efa_proto_ep **ep_out,
				       struct nw_env *sav)
{
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	fi_addr_t addr;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	int ret;

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			       EFA_PROTO_EXTRA_FEATURE_RDMA_READ |
			       EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY |
			       EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	peer->p2p_supported = true;
	peer->is_local = false;

	ep->use_device_rdma = true;
	ep->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			     EFA_PROTO_EXTRA_FEATURE_WRITE_NOTIFY;

	sav->caps_orig = g_efa_selected_device_list[0].device_caps;
	sav->rdma_orig = efa_proto_ep_domain(ep)->device->max_rdma_size;
	sav->seg_orig = efa_env.efa_write_segment_size;
	g_efa_selected_device_list[0].device_caps |=
		EFADV_DEVICE_ATTR_CAPS_RDMA_WRITE | EFADV_DEVICE_ATTR_CAPS_RDMA_READ;
	efa_proto_ep_domain(ep)->device->max_rdma_size = 1 << 30;
	efa_env.efa_write_segment_size = NW_CAP;

	g_nw_wr_calls = 0;
	g_nw_wr_fail_call = 0;
	g_nw_send_calls = 0;
	g_nw_send_fail_call = 0;
	g_efa_unit_test_mocks.efa_qp_post_send = &nw_mock_post_send;
	g_efa_unit_test_mocks.efa_qp_post_write = &nw_mock_post_write;

	*ep_out = ep;
	return peer;
}

static void nw_restore(struct efa_proto_ep *ep, struct nw_env *sav)
{
	efa_env.efa_write_segment_size = sav->seg_orig;
	g_efa_selected_device_list[0].device_caps = sav->caps_orig;
	efa_proto_ep_domain(ep)->device->max_rdma_size = sav->rdma_orig;
}

/* post_write mock: assert the payload carries no immediate data, capture the
 * wr_id, and optionally fail one segment with -ENOMEM (-> -FI_EAGAIN). */
static int g_nw_wr_calls;
static int g_nw_wr_fail_call;		/* 1-based call to fail, 0 = never */

static int nw_mock_post_write(struct efa_qp *qp, const struct ibv_sge *sge_list,
			      size_t sge_count, const struct ibv_data_buf *idl,
			      bool use_inline, uint32_t rkey, uint64_t raddr,
			      uintptr_t wr_id, uint64_t data, uint64_t flags,
			      struct efa_ah *ah, uint32_t qpn, uint32_t qkey,
			      const struct efa_comp_action_wr *sig)
{
	g_nw_wr_calls++;
	assert_false(flags & FI_REMOTE_CQ_DATA);
	assert_int_equal(data, 0);
	if (g_nw_wr_fail_call && g_nw_wr_calls == g_nw_wr_fail_call)
		return ENOMEM;
	if (g_ibv_submitted_wr_id_cnt < g_ibv_submitted_wr_id_capacity)
		g_ibv_submitted_wr_id_vec[g_ibv_submitted_wr_id_cnt++] =
			(void *) wr_id;
	return 0;
}

/* post_send mock for control packets (CHECK / CHECK_RSP / NOTIFY): capture the
 * wr_id only on success, and optionally fail one call with -ENOMEM so a failed
 * post is not counted as submitted. */
static int g_nw_send_calls;
static int g_nw_send_fail_call;		/* 1-based call to fail, 0 = never */

static int nw_mock_post_send(struct efa_qp *qp, const struct ibv_sge *sge_list,
			     const struct ibv_data_buf *idl, size_t iov_count,
			     bool use_inline, uintptr_t wr_id, uint64_t data,
			     uint64_t flags, struct efa_ah *ah, uint32_t qpn,
			     uint32_t qkey)
{
	g_nw_send_calls++;
	if (g_nw_send_fail_call && g_nw_send_calls == g_nw_send_fail_call)
		return ENOMEM;
	if (g_ibv_submitted_wr_id_cnt < g_ibv_submitted_wr_id_capacity)
		g_ibv_submitted_wr_id_vec[g_ibv_submitted_wr_id_cnt++] =
			(void *) wr_id;
	return 0;
}

/* Build and register a host buffer with the given access; returns the desc. */
static void *nw_reg(struct efa_resource *resource, void *buf, size_t len,
		    uint64_t access, struct fid_mr **mr_out)
{
	int ret = fi_mr_reg(resource->domain, buf, len, access, 0, 0, 0, mr_out,
			    NULL);
	assert_int_equal(ret, 0);
	return fi_mr_desc(*mr_out);
}

/*
 * These tests inject received control packets borrowed from the RX pool and
 * drive completions by hand, which leaves the ep's rx-pkt counters in a state
 * the progress engine's invariant rejects. Reset them to a consistent
 * "all posted, nothing pending" state before any fi_cq_read (which runs
 * progress). Test-only bookkeeping, not a provider path.
 */
static void nw_rx_accounting_reset(struct efa_proto_ep *ep)
{
	ep->efa_rx_pkts_to_post = 0;
	ep->efa_rx_pkts_held = 0;
	ep->efa_rx_pkts_posted = efa_base_ep_get_rx_pool_size(&ep->base_ep);
}

/* Complete one captured write-context pke (bypassing the CQ poll). */
static void nw_complete_write(struct efa_proto_ep *ep, uint64_t wr_id)
{
	struct efa_proto_pke *pke = efa_proto_cq_get_pke_from_wr_id_solicited(wr_id);
	efa_proto_ep_record_tx_op_completed(ep, pke);
	efa_proto_pke_handle_rma_completion(pke);
}

/*
 * Sender happy path: one CHECK and no WQE; after CHECK send completion +
 * CHECK_RSP(accept) (in the given order) exactly 4 write WQEs with no
 * immediate data; out-of-order completions post one NOTIFY only after the
 * last; the NOTIFY send completion writes one TX CQE and releases the txe.
 */
static void nw_happy(struct efa_resource *resource, bool use_writemsg, bool rsp_first)
{
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct efa_unit_test_buff send_buff;
	void *desc;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke, *notify_pke;
	struct efa_proto_write_check_rsp_hdr *rsp_hdr;
	uint64_t check_wr, write_wr[4];
	struct fi_cq_tagged_entry cqe;
	fi_addr_t addr;
	int i, ret;

	if (!efa_device_support_rdma_write()) {
		skip();
		return;
	}

	peer = nw_setup(resource, &ep, &sav);
	addr = efa_proto_peer_av_index(peer);
	g_nw_wr_calls = 0;
	g_nw_wr_fail_call = 0;
	g_efa_unit_test_mocks.efa_qp_post_write = &nw_mock_post_write;

	efa_unit_test_buff_construct(&send_buff, resource, NW_LEN);
	desc = fi_mr_desc(send_buff.mr);

	/* fi_writedata/writemsg posts exactly one CHECK and no payload WQE. */
	if (!use_writemsg) {
		ret = fi_writedata(resource->ep, send_buff.buff, NW_LEN, desc,
				   0x1234, addr, 0x8000, 0x55, (void *) 0xc0);
	} else {
		struct iovec iov = { .iov_base = send_buff.buff, .iov_len = NW_LEN };
		struct fi_rma_iov rma = { .addr = 0x8000, .len = NW_LEN, .key = 0x55 };
		struct fi_msg_rma msg = {0};
		efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr, &rma, 1,
						(void *) 0xc0, 0x1234);
		ret = fi_writemsg(resource->ep, &msg, FI_REMOTE_CQ_DATA | FI_COMPLETION);
	}
	assert_int_equal(ret, 0);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	assert_int_equal(g_nw_wr_calls, 0);
	check_wr = (uint64_t) g_ibv_submitted_wr_id_vec[0];
	check_pke = efa_proto_cq_get_pke_from_wr_id_solicited(check_wr);
	assert_int_equal(efa_proto_pke_get_base_hdr(check_pke)->type,
			 EFA_PROTO_WRITE_CHECK_PKT);
	txe = efa_unit_test_get_first_ope(ep, EFA_PROTO_TXE);
	assert_non_null(txe);
	assert_true(txe->internal_flags & EFA_PROTO_TXE_WRITE_NOTIFY);

	/* Build the accept CHECK_RSP targeting our txe. */
	rsp_pke = efa_proto_pke_alloc(ep, ep->efa_rx_pkt_pool,
				      EFA_PROTO_PKE_FROM_EFA_RX_POOL);
	assert_non_null(rsp_pke);
	ep->efa_rx_pkts_posted = efa_base_ep_get_rx_pool_size(&ep->base_ep);
	rsp_pke->peer = peer;
	rsp_hdr = efa_proto_pke_get_write_check_rsp_hdr(rsp_pke);
	rsp_hdr->type = EFA_PROTO_WRITE_CHECK_RSP_PKT;
	rsp_hdr->version = EFA_PROTO_PROTOCOL_VERSION;
	rsp_hdr->flags = EFA_PROTO_PKT_CONNID_HDR;
	rsp_hdr->connid = 0x1234;
	rsp_hdr->send_id = txe->tx_id;
	rsp_hdr->status = 0;
	rsp_pke->pkt_size = sizeof(*rsp_hdr);

	/* Deliver the two events in the requested order; neither alone posts. */
	if (rsp_first) {
		efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
		assert_int_equal(g_nw_wr_calls, 0);
		efa_proto_pke_handle_send_completion(check_pke);
	} else {
		efa_proto_pke_handle_send_completion(check_pke);
		assert_int_equal(g_nw_wr_calls, 0);
		efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	}

	/* Exactly 4 payload WQEs, none with immediate data (asserted in mock). */
	assert_int_equal(g_nw_wr_calls, 4);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5);
	for (i = 0; i < 4; i++)
		write_wr[i] = (uint64_t) g_ibv_submitted_wr_id_vec[1 + i];

	/* The last segment's completion posts the single NOTIFY (a send). */

	/* Complete segments out of order; NOTIFY only after the last. */
	nw_complete_write(ep, write_wr[1]);
	nw_complete_write(ep, write_wr[3]);
	nw_complete_write(ep, write_wr[0]);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5); /* no NOTIFY yet */
	nw_complete_write(ep, write_wr[2]);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 6); /* NOTIFY posted once */
	notify_pke = efa_proto_cq_get_pke_from_wr_id_solicited(
		(uint64_t) g_ibv_submitted_wr_id_vec[5]);
	assert_int_equal(efa_proto_pke_get_base_hdr(notify_pke)->type,
			 EFA_PROTO_WRITE_NOTIFY_PKT);

	/* NOTIFY send completion -> one TX CQE, txe released. */
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 1);
	efa_proto_pke_handle_send_completion(notify_pke);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	nw_rx_accounting_reset(ep);
	ret = fi_cq_read(resource->cq, &cqe, 1);
	assert_int_equal(ret, 1);
	assert_true(cqe.flags & FI_RMA);
	assert_true(cqe.flags & FI_WRITE);
	assert_int_equal(cqe.len, NW_LEN);
	assert_ptr_equal(cqe.op_context, (void *) 0xc0);

	efa_unit_test_buff_destruct(&send_buff);
	nw_restore(ep, &sav);
}

void test_efa_proto_rma_notified_writedata_happy_rsp_first(void **state)
{
	nw_happy(*state, false /* writedata */, true /* rsp first */);
}

void test_efa_proto_rma_notified_writemsg_happy_sent_first(void **state)
{
	nw_happy(*state, true /* writemsg */, false /* check-sent first */);
}

/* Build an inbound rx packet of the given type, borrowed from the rx pool. */
static struct efa_proto_pke *nw_make_rx(struct efa_proto_ep *ep,
					struct efa_proto_peer *peer)
{
	struct efa_proto_pke *pke = efa_proto_pke_alloc(ep, ep->efa_rx_pkt_pool,
						      EFA_PROTO_PKE_FROM_EFA_RX_POOL);
	assert_non_null(pke);
	ep->efa_rx_pkts_posted = efa_base_ep_get_rx_pool_size(&ep->base_ep);
	pke->peer = peer;
	return pke;
}

/* Fill an accept/decline CHECK_RSP for send_id. */
static void nw_fill_rsp(struct efa_proto_pke *pke, uint32_t send_id, uint32_t status)
{
	struct efa_proto_write_check_rsp_hdr *h =
		efa_proto_pke_get_write_check_rsp_hdr(pke);
	h->type = EFA_PROTO_WRITE_CHECK_RSP_PKT;
	h->version = EFA_PROTO_PROTOCOL_VERSION;
	h->flags = EFA_PROTO_PKT_CONNID_HDR;
	h->connid = 0x1234;
	h->send_id = send_id;
	h->status = status;
	pke->pkt_size = sizeof(*h);
}

/* Drive fi_writedata up to "CHECK posted, txe waiting". Returns the txe and the
 * CHECK pke; the source buffer uses the given access. */
static struct efa_proto_ope *nw_begin(struct efa_resource *resource,
				      struct efa_proto_ep **ep_out,
				      struct efa_proto_peer **peer_out,
				      struct nw_env *sav,
				      struct fid_mr **src_mr, char **src_buf,
				      uint64_t src_access,
				      struct efa_proto_pke **check_out)
{
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	fi_addr_t addr;
	void *desc;
	int ret;

	peer = nw_setup(resource, &ep, sav);
	addr = efa_proto_peer_av_index(peer);
	g_nw_wr_calls = 0;
	g_nw_wr_fail_call = 0;
	g_efa_unit_test_mocks.efa_qp_post_write = &nw_mock_post_write;

	*src_buf = malloc(NW_LEN);
	assert_non_null(*src_buf);
	desc = nw_reg(resource, *src_buf, NW_LEN, src_access, src_mr);

	ret = fi_writedata(resource->ep, *src_buf, NW_LEN, desc, 0x1234, addr,
			   0x8000, 0x55, (void *) 0xc0);
	assert_int_equal(ret, 0);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	assert_int_equal(g_nw_wr_calls, 0);
	*ep_out = ep;
	*peer_out = peer;
	*check_out = efa_proto_cq_get_pke_from_wr_id_solicited(
		(uint64_t) g_ibv_submitted_wr_id_vec[0]);
	return efa_unit_test_get_first_ope(ep, EFA_PROTO_TXE);
}

/* Immediate CHECK -FI_EAGAIN: fi_writedata returns -FI_EAGAIN, leaks no txe. */
void test_efa_proto_rma_notified_check_eagain_no_leak(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	fi_addr_t addr;
	char *buf;
	struct fid_mr *mr;
	void *desc;
	int ret;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	peer = nw_setup(resource, &ep, &sav);
	addr = efa_proto_peer_av_index(peer);
	g_nw_wr_calls = 0;
	g_nw_wr_fail_call = 0;
	g_efa_unit_test_mocks.efa_qp_post_write = &nw_mock_post_write;

	buf = malloc(NW_LEN);
	desc = nw_reg(resource, buf, NW_LEN, FI_WRITE, &mr);

	g_nw_send_fail_call = 1;
	ret = fi_writedata(resource->ep, buf, NW_LEN, desc, 0x1234, addr, 0x8000,
			   0x55, (void *) 0xc0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_nw_wr_calls, 0);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* Accept, then -FI_EAGAIN after a partial post: txe queued, resumes from
 * submitted progress with no duplicate WQE, one NOTIFY at the end. */
void test_efa_proto_rma_notified_partial_post_resume(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke;
	uint64_t seg_wr[4];
	int ret, i;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	txe = nw_begin(resource, &ep, &peer, &sav, &mr, &buf, FI_WRITE, &check_pke);

	/* Accept; fail the 2nd payload WQE so the post partially completes. */
	g_nw_wr_fail_call = 2;
	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, txe->tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	efa_proto_pke_handle_send_completion(check_pke);

	/* Segment 1 posted, segment 2 hit -FI_EAGAIN: txe queued, 1 WQE saved. */
	assert_int_equal(g_nw_wr_calls, 2);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 2);
	assert_true(txe->internal_flags & EFA_PROTO_OPE_QUEUED_WRITE);
	assert_int_equal(txe->bytes_write_submitted, NW_CAP);
	seg_wr[0] = (uint64_t) g_ibv_submitted_wr_id_vec[1];

	/* Completing segment 1 posts no NOTIFY. */
	nw_complete_write(ep, seg_wr[0]);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 2);

	/* Resume from progress: segments 2..4 posted, none duplicated. */
	g_nw_wr_fail_call = 0;
	ret = efa_proto_ope_process_queued_ope(txe);
	assert_int_equal(ret, 0);
	assert_int_equal(g_nw_wr_calls, 5); /* calls 1,(2 failed),3,4,5 */
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5); /* 1 + 3 new = 4 WQEs */
	assert_int_equal(txe->bytes_write_submitted, NW_LEN);
	for (i = 1; i < 4; i++)
		seg_wr[i] = (uint64_t) g_ibv_submitted_wr_id_vec[1 + i];

	/* One NOTIFY only after the last segment. */
	nw_complete_write(ep, seg_wr[1]);
	nw_complete_write(ep, seg_wr[2]);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5);
	nw_complete_write(ep, seg_wr[3]);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 6);

	efa_proto_pke_handle_send_completion(
		efa_proto_cq_get_pke_from_wr_id_solicited(
			(uint64_t) g_ibv_submitted_wr_id_vec[5]));
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* NOTIFY hits -FI_EAGAIN: it is queued and posted exactly once by progress. */
void test_efa_proto_rma_notified_notify_eagain_once(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke;
	uint64_t seg_wr[4];
	int ret, i;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	txe = nw_begin(resource, &ep, &peer, &sav, &mr, &buf, FI_WRITE, &check_pke);

	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, txe->tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	efa_proto_pke_handle_send_completion(check_pke);
	assert_int_equal(g_nw_wr_calls, 4);
	for (i = 0; i < 4; i++)
		seg_wr[i] = (uint64_t) g_ibv_submitted_wr_id_vec[1 + i];

	/* The NOTIFY post fails first, then succeeds on progress -> posted once. */
	g_nw_send_fail_call = 2;
	nw_complete_write(ep, seg_wr[0]);
	nw_complete_write(ep, seg_wr[1]);
	nw_complete_write(ep, seg_wr[2]);
	nw_complete_write(ep, seg_wr[3]);
	assert_true(txe->internal_flags & EFA_PROTO_TXE_WRITE_NOTIFY_SENT);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5); /* NOTIFY not posted yet */
	assert_true(txe->internal_flags & EFA_PROTO_OPE_QUEUED_CTRL);

	ret = efa_proto_ope_process_queued_ope(txe);
	assert_int_equal(ret, 0);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 6); /* posted exactly once */

	efa_proto_pke_handle_send_completion(
		efa_proto_cq_get_pke_from_wr_id_solicited(
			(uint64_t) g_ibv_submitted_wr_id_vec[5]));
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* A terminal segment error writes one error TX CQE and sends no NOTIFY. */
void test_efa_proto_rma_notified_segment_error_no_notify(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke;
	struct fi_cq_err_entry err_entry;
	uint64_t seg_wr[4];
	int ret, i;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	txe = nw_begin(resource, &ep, &peer, &sav, &mr, &buf, FI_WRITE, &check_pke);

	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, txe->tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	efa_proto_pke_handle_send_completion(check_pke);
	assert_int_equal(g_nw_wr_calls, 4);
	for (i = 0; i < 4; i++)
		seg_wr[i] = (uint64_t) g_ibv_submitted_wr_id_vec[1 + i];

	/*
	 * Segment 1 completes; segment 2 fails terminally, which puts the QP in
	 * error state so the remaining WRs flush with error too. None of these
	 * reaches the full length, so no NOTIFY is ever posted; the txe is
	 * released once the last WR drains.
	 */
	nw_complete_write(ep, seg_wr[0]);
	efa_proto_pke_handle_tx_error(
		efa_proto_cq_get_pke_from_wr_id_solicited(seg_wr[1]),
		EFA_IO_COMP_STATUS_LOCAL_ERROR_QP_INTERNAL_ERROR);
	efa_proto_pke_handle_tx_error(
		efa_proto_cq_get_pke_from_wr_id_solicited(seg_wr[2]),
		EFA_IO_COMP_STATUS_LOCAL_ERROR_QP_INTERNAL_ERROR);
	efa_proto_pke_handle_tx_error(
		efa_proto_cq_get_pke_from_wr_id_solicited(seg_wr[3]),
		EFA_IO_COMP_STATUS_LOCAL_ERROR_QP_INTERNAL_ERROR);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 5); /* no NOTIFY send */
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	/* Exactly one error TX CQE. */
	memset(&err_entry, 0, sizeof(err_entry));
	ret = fi_cq_readerr(resource->cq, &err_entry, 0);
	assert_int_equal(ret, 1);
	assert_true(err_entry.flags & FI_RMA);
	assert_int_equal(fi_cq_readerr(resource->cq, &err_entry, 0), -FI_EAGAIN);

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* Decline -> the op continues on an emulated protocol and posts its REQ, with
 * no payload WQE. A FI_WRITE-only source MR selects LongCTS write. */
void test_efa_proto_rma_notified_decline_fallback(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke, *req_pke;
	int req_type;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	txe = nw_begin(resource, &ep, &peer, &sav, &mr, &buf, FI_WRITE, &check_pke);

	/* Decline; continuation switches to an emulated write and posts a REQ. */
	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, txe->tx_id, FI_EOPNOTSUPP);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	efa_proto_pke_handle_send_completion(check_pke);

	/* No payload WQE; a REQ send was posted; the new txe uses a protocol. */
	assert_int_equal(g_nw_wr_calls, 0);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 2);
	req_pke = efa_proto_cq_get_pke_from_wr_id_solicited(
		(uint64_t) g_ibv_submitted_wr_id_vec[1]);
	req_type = efa_proto_pke_get_base_hdr(req_pke)->type;
	/* An emulated write REQ (RTW); a FI_WRITE-only source selects a
	 * send-based one, not a read based one. */
	assert_true(efa_proto_pkt_type_contains_rma_iov(req_type));
	assert_int_not_equal(req_type, EFA_PROTO_LONGREAD_RTW_PKT);
	txe = efa_unit_test_get_first_ope(ep, EFA_PROTO_TXE);
	assert_non_null(txe->proto);
	assert_false(txe->internal_flags & EFA_PROTO_TXE_WRITE_NOTIFY);

	/* Tear down the emulated txe via a terminal REQ send error. */
	efa_proto_pke_handle_tx_error(req_pke,
				    EFA_IO_COMP_STATUS_LOCAL_ERROR_QP_INTERNAL_ERROR);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);
	nw_rx_accounting_reset(ep);
	{
		struct fi_cq_err_entry e = {0};
		(void) fi_cq_readerr(resource->cq, &e, 0);
	}

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* An unexpected (wrong peer), duplicate, or stale CHECK_RSP is dropped. */
void test_efa_proto_rma_notified_rsp_dropped(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer, *peer2;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_ope *txe;
	struct efa_proto_pke *check_pke, *rsp_pke;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	fi_addr_t addr2;
	uint32_t saved_tx_id;
	uint64_t seg_wr[4];
	int i;

	if (!efa_device_support_rdma_write()) { skip(); return; }
	txe = nw_begin(resource, &ep, &peer, &sav, &mr, &buf, FI_WRITE, &check_pke);
	saved_tx_id = txe->tx_id;

	/* A second peer that never got our CHECK. */
	assert_int_equal(fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len), 0);
	raw_addr.qpn = 2;
	raw_addr.qkey = 0x2345;
	assert_int_equal(fi_av_insert(resource->av, &raw_addr, 1, &addr2, 0, NULL), 1);
	peer2 = efa_proto_ep_get_peer_explicit(ep, addr2);

	/* Wrong peer: dropped, no continuation. */
	rsp_pke = nw_make_rx(ep, peer2);
	nw_fill_rsp(rsp_pke, saved_tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	assert_false(txe->internal_flags & EFA_PROTO_TXE_WRITE_CHECK_RSP);

	/* Correct accept. */
	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, saved_tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	assert_true(txe->internal_flags & EFA_PROTO_TXE_WRITE_CHECK_RSP);
	assert_int_equal(g_nw_wr_calls, 0); /* CHECK send completion not yet */

	/* Duplicate: dropped (already answered). */
	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, saved_tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke);
	assert_int_equal(g_nw_wr_calls, 0);

	/* Continue and complete the op cleanly. */
	efa_proto_pke_handle_send_completion(check_pke);
	assert_int_equal(g_nw_wr_calls, 4);
	for (i = 0; i < 4; i++)
		seg_wr[i] = (uint64_t) g_ibv_submitted_wr_id_vec[1 + i];
	for (i = 0; i < 4; i++)
		nw_complete_write(ep, seg_wr[i]);
	efa_proto_pke_handle_send_completion(
		efa_proto_cq_get_pke_from_wr_id_solicited(
			(uint64_t) g_ibv_submitted_wr_id_vec[5]));
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);

	/* Stale: the txe is gone, a late CHECK_RSP with its id is dropped. */
	rsp_pke = nw_make_rx(ep, peer);
	nw_fill_rsp(rsp_pke, saved_tx_id, 0);
	efa_proto_pke_handle_write_check_rsp_recv(rsp_pke); /* no crash */

	nw_rx_accounting_reset(ep);
	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* Target: WRITE_CHECK accept (strict host MR) and decline (relaxed MR); the
 * internal rxe is released after the CHECK_RSP send completion. */
void test_efa_proto_write_check_recv_accept_decline(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_mr *proto_mr;
	struct efa_proto_pke *check_pke, *rsp_pke;
	struct efa_proto_write_check_hdr *chk;
	struct efa_proto_write_check_rsp_hdr *rsp;
	uint64_t key, addr;
	uint64_t flags_orig;

	peer = nw_setup(resource, &ep, &sav);

	buf = malloc(4096);
	nw_reg(resource, buf, 4096, FI_REMOTE_WRITE, &mr);
	key = fi_mr_key(mr);
	addr = (uint64_t) buf;
	proto_mr = fi_mr_desc(mr);

	/* Accept: strict host MR -> status 0. */
	check_pke = nw_make_rx(ep, peer);
	chk = efa_proto_pke_get_write_check_hdr(check_pke);
	chk->type = EFA_PROTO_WRITE_CHECK_PKT;
	chk->version = EFA_PROTO_PROTOCOL_VERSION;
	chk->flags = EFA_PROTO_PKT_CONNID_HDR;
	chk->connid = 0x1234;
	chk->send_id = 0x80000000;
	chk->reserved = 0;
	chk->target_addr = addr;
	chk->length = 4096;
	chk->target_key = key;
	check_pke->pkt_size = sizeof(*chk);
	efa_proto_pke_handle_write_check_recv(check_pke);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	rsp_pke = efa_proto_cq_get_pke_from_wr_id_solicited(
		(uint64_t) g_ibv_submitted_wr_id_vec[0]);
	rsp = efa_proto_pke_get_write_check_rsp_hdr(rsp_pke);
	assert_int_equal(efa_proto_pke_get_base_hdr(rsp_pke)->type,
			 EFA_PROTO_WRITE_CHECK_RSP_PKT);
	assert_int_equal(rsp->send_id, 0x80000000);
	assert_int_equal(rsp->status, 0);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_RXE), 1);
	efa_proto_pke_handle_send_completion(rsp_pke);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_RXE), 0);

	/* Decline: relaxed-ordering MR -> non-zero status. */
	flags_orig = proto_mr->flags;
	proto_mr->flags |= FI_EFA_MR_RELAXED_ORDERING;
	check_pke = nw_make_rx(ep, peer);
	chk = efa_proto_pke_get_write_check_hdr(check_pke);
	chk->type = EFA_PROTO_WRITE_CHECK_PKT;
	chk->version = EFA_PROTO_PROTOCOL_VERSION;
	chk->flags = EFA_PROTO_PKT_CONNID_HDR;
	chk->connid = 0x1234;
	chk->send_id = 0x80000001;
	chk->reserved = 0;
	chk->target_addr = addr;
	chk->length = 4096;
	chk->target_key = key;
	check_pke->pkt_size = sizeof(*chk);
	efa_proto_pke_handle_write_check_recv(check_pke);
	rsp_pke = efa_proto_cq_get_pke_from_wr_id_solicited(
		(uint64_t) g_ibv_submitted_wr_id_vec[1]);
	rsp = efa_proto_pke_get_write_check_rsp_hdr(rsp_pke);
	assert_int_not_equal(rsp->status, 0);
	efa_proto_pke_handle_send_completion(rsp_pke);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_RXE), 0);
	proto_mr->flags = flags_orig;

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/* Target: WRITE_NOTIFY for a registered MR writes exactly one rx CQE; an
 * unknown key writes one error CQE. */
void test_efa_proto_write_notify_recv_cqe(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct nw_env sav;
	struct fid_mr *mr;
	char *buf;
	struct efa_proto_pke *pke;
	struct efa_proto_write_notify_hdr *n;
	struct fi_cq_tagged_entry cqe;
	struct fi_cq_err_entry err_entry;
	uint64_t key, addr;
	int ret;

	peer = nw_setup(resource, &ep, &sav);

	buf = malloc(4096);
	nw_reg(resource, buf, 4096, FI_REMOTE_WRITE, &mr);
	key = fi_mr_key(mr);
	addr = (uint64_t) buf;

	/* Good key -> one success CQE, full length, masked cq data, NULL ctx. */
	pke = nw_make_rx(ep, peer);
	n = efa_proto_pke_get_write_notify_hdr(pke);
	n->type = EFA_PROTO_WRITE_NOTIFY_PKT;
	n->version = EFA_PROTO_PROTOCOL_VERSION;
	n->flags = EFA_PROTO_PKT_CONNID_HDR;
	n->connid = 0x1234;
	n->target_addr = addr;
	n->length = 4096;
	n->target_key = key;
	n->cq_data = 0x1122334455667788ULL;
	pke->pkt_size = sizeof(*n);
	efa_proto_pke_handle_write_notify_recv(pke);

	nw_rx_accounting_reset(ep);
	ret = fi_cq_read(resource->cq, &cqe, 1);
	assert_int_equal(ret, 1);
	assert_int_equal(cqe.flags,
			 FI_RMA | FI_REMOTE_WRITE | FI_REMOTE_CQ_DATA);
	assert_int_equal(cqe.len, 4096);
	assert_int_equal(cqe.data, 0x55667788ULL); /* masked to 4 bytes */
	assert_null(cqe.op_context);

	/* Unknown key -> one error CQE. */
	pke = nw_make_rx(ep, peer);
	n = efa_proto_pke_get_write_notify_hdr(pke);
	n->type = EFA_PROTO_WRITE_NOTIFY_PKT;
	n->version = EFA_PROTO_PROTOCOL_VERSION;
	n->flags = EFA_PROTO_PKT_CONNID_HDR;
	n->connid = 0x1234;
	n->target_addr = addr;
	n->length = 4096;
	n->target_key = key + 777;
	n->cq_data = 0;
	pke->pkt_size = sizeof(*n);
	efa_proto_pke_handle_write_notify_recv(pke);

	memset(&err_entry, 0, sizeof(err_entry));
	ret = fi_cq_readerr(resource->cq, &err_entry, 0);
	assert_int_equal(ret, 1);
	assert_true(err_entry.flags & FI_REMOTE_WRITE);

	fi_close(&mr->fid);
	free(buf);
	nw_restore(ep, &sav);
}

/*
 * Commit 1: a plain segmented device write queued before the handshake that
 * partially posts must resume from submitted progress on the next repost, not
 * re-post already-sent segments (EFA_PROTO_TXE_WRITE_PREPARED).
 */
void test_efa_proto_rma_deferred_write_resume(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *ep;
	struct efa_proto_peer *peer;
	struct efa_unit_test_buff send_buff;
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	struct efa_proto_ope *txe = NULL, *iter;
	struct efa_proto_pke *seg_pke;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	size_t max_rdma_size_orig;
	fi_addr_t addr;
	void *desc;
	uint64_t seg_wr[2];
	int ret;

	if (!efa_device_support_rdma_write()) {
		skip();
		return;
	}

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(ep, addr);
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
			       EFA_PROTO_EXTRA_FEATURE_RDMA_READ |
			       EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;
	ep->use_device_rdma = true;

	/* Force a 2-segment device write: 128 bytes with max_rdma_size 64. */
	max_rdma_size_orig = efa_proto_ep_domain(ep)->device->max_rdma_size;
	efa_proto_ep_domain(ep)->device->max_rdma_size = 64;

	/*
	 * No handshake received yet -> the write is queued before handshake.
	 * Set REQ_SENT so efa_proto_ep_trigger_handshake() short-circuits and
	 * posts no zero-byte probe RTW (HANDSHAKE_SENT alone does not suppress
	 * it): the test then sees only the write's own payload WQEs.
	 */
	peer->flags &= ~EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_SENT | EFA_PROTO_PEER_REQ_SENT;

	g_efa_unit_test_mocks.efa_qp_post_write =
		&efa_mock_efa_qp_post_write_return_mock;
	will_return(efa_mock_efa_qp_post_write_return_mock, 0);
	will_return(efa_mock_efa_qp_post_write_return_mock, 0);

	efa_unit_test_buff_construct(&send_buff, resource, 128);
	desc = fi_mr_desc(send_buff.mr);
	iov.iov_base = send_buff.buff;
	iov.iov_len = 128;
	rma_iov.addr = 0x8000;
	rma_iov.len = 128;
	rma_iov.key = 0x55;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr, &rma_iov, 1,
					NULL, 0);

	/* Plain device write (no FI_REMOTE_CQ_DATA) queued before handshake. */
	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, 0);
	dlist_foreach_container(&ep->base_ep.ope_list, struct efa_proto_ope,
				iter, ep_entry) {
		if (iter->type == EFA_PROTO_TXE) {
			txe = iter;
			break;
		}
	}
	assert_non_null(txe);
	assert_true(txe->internal_flags & EFA_PROTO_OPE_QUEUED_BEFORE_HANDSHAKE);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 0);

	/* Handshake arrives; one free tx slot forces a partial post. */
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	ep->efa_outstanding_tx_ops = ep->efa_max_outstanding_tx_ops - 1;
	ret = efa_proto_ope_process_queued_ope(txe);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(txe->bytes_write_submitted, 64);
	assert_true(txe->internal_flags & EFA_PROTO_TXE_WRITE_PREPARED);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1); /* only segment 1 */
	seg_wr[0] = (uint64_t) g_ibv_submitted_wr_id_vec[0];

	/* Free a tx slot (without completing segment 1 yet) and resume: only
	 * segment 2 is posted, resuming from submitted progress. */
	ep->efa_outstanding_tx_ops = ep->efa_max_outstanding_tx_ops - 1;
	ret = efa_proto_ope_process_queued_ope(txe);
	assert_int_equal(ret, 0);
	assert_int_equal(txe->bytes_write_submitted, 128);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 2); /* no duplicate seg 1 */
	seg_wr[1] = (uint64_t) g_ibv_submitted_wr_id_vec[1];

	/* Complete both segments; the txe is released after the last. */
	seg_pke = efa_proto_cq_get_pke_from_wr_id_solicited(seg_wr[0]);
	efa_proto_ep_record_tx_op_completed(ep, seg_pke);
	efa_proto_pke_handle_rma_completion(seg_pke);
	seg_pke = efa_proto_cq_get_pke_from_wr_id_solicited(seg_wr[1]);
	efa_proto_ep_record_tx_op_completed(ep, seg_pke);
	efa_proto_pke_handle_rma_completion(seg_pke);
	assert_int_equal(efa_unit_test_get_ope_list_length(ep, EFA_PROTO_TXE), 0);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);

	efa_proto_ep_domain(ep)->device->max_rdma_size = max_rdma_size_orig;
	efa_unit_test_buff_destruct(&send_buff);
}

/* RDM 0-byte operation tests */
void test_efa_proto_rma_read_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep, base_ep.util_ep.ep_fid);

	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops, 0);
	ret = fi_read(resource->ep, NULL, 0, NULL, addr, 0x87654321, 123456, NULL);
	assert_int_equal(ret, 0);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops, 1);

}

void test_efa_proto_rma_readv_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	struct iovec iov = {0};
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	ret = fi_readv(resource->ep, &iov, NULL, 0, addr, 0x87654321, 123456, NULL);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_readmsg_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	struct iovec iov = {0};
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov = {.addr = 0x87654321, .len = 0, .key = 123456};
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	efa_unit_test_construct_msg_rma(&msg, &iov, NULL, 0, addr, &rma_iov, 1, NULL, 0);

	ret = fi_readmsg(resource->ep, &msg, 0);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_write_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep, base_ep.util_ep.ep_fid);

	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops, 0);
	ret = fi_write(resource->ep, NULL, 0, NULL, addr, 0x87654321, 123456, NULL);
	assert_int_equal(ret, 0);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops, 1);
}

void test_efa_proto_rma_writev_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	struct iovec iov = {0};
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	ret = fi_writev(resource->ep, &iov, NULL, 0, addr, 0x87654321, 123456, NULL);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_writemsg_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	struct iovec iov = {0};
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov = {.addr = 0x87654321, .len = 0, .key = 123456};
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	efa_unit_test_construct_msg_rma(&msg, &iov, NULL, 0, addr, &rma_iov, 1, NULL, 0);

	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_writedata_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	ret = fi_writedata(resource->ep, NULL, 0, NULL, 0, addr, 0x87654321, 123456, NULL);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_inject_write_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	ret = fi_inject_write(resource->ep, NULL, 0, addr, 0x87654321, 123456);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_inject_writedata_0_byte_no_shm(void **state)
{
	struct efa_resource *resource = *state;
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	ret = fi_inject_writedata(resource->ep, NULL, 0, 0, addr, 0x87654321, 123456);
	assert_int_equal(ret, 0);

}

void test_efa_proto_rma_write_0_byte_with_inject_flag(void **state)
{
	struct efa_resource *resource = *state;
	struct iovec iov = {0};
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov = {.addr = 0x87654321, .len = 0, .key = 123456};
	fi_addr_t addr;
	int ret;

	efa_unit_test_proto_0byte_prep(resource, &addr);

	efa_unit_test_construct_msg_rma(&msg, &iov, NULL, 0, addr, &rma_iov, 1, NULL, 0);

	ret = fi_writemsg(resource->ep, &msg, FI_INJECT);
	assert_int_equal(ret, 0);
}
/**
 * @brief Test that partial RDMA write post failure doesn't release the txe
 *
 * When efa_proto_ope_post_remote_write() posts the first segment of a
 * multi-segment write successfully but fails on a subsequent segment,
 * the caller efa_proto_rma_generic_writemsg() must not release the txe
 * because the in-flight segment still references it. Releasing it causes
 * a double-free when the completion arrives.
 *
 * This test forces a 2-segment write by shrinking max_rdma_size, then
 * saturates the tx queue so the second segment fails. It verifies that
 * the txe is NOT released before the in-flight completion arrives, and
 * IS released cleanly by the completion path (no leak).
 */
void test_efa_proto_rma_post_remote_write_partial_fail_no_txe_release(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	struct efa_proto_peer *peer;
	struct efa_unit_test_buff send_buff;
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	struct efa_proto_pke *inflight_pke;
	fi_addr_t addr;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	size_t max_rdma_size_orig;
	uint64_t wr_id;
	void *desc;
	int ret;

	/* Skip test on platforms that don't support RDMA write. */
	if (!efa_device_support_rdma_write()) {
		skip();
		return;
	}

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep,
				  base_ep.util_ep.ep_fid);

	/* Set up peer with RDMA write support */
	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(efa_proto_ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
				EFA_PROTO_EXTRA_FEATURE_RDMA_READ |
				EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;

	/* Enable RDMA write and set device caps */
	efa_proto_ep->use_device_rdma = true;

	/* Create a 128-byte registered buffer */
	efa_unit_test_buff_construct(&send_buff, resource, 128);
	desc = fi_mr_desc(send_buff.mr);

	/* Force 2-segment write: 128 bytes with max_rdma_size=64 */
	max_rdma_size_orig = efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size;
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = 64;

	/* Mock: first segment's efa_qp_post_write succeeds */
	g_efa_unit_test_mocks.efa_qp_post_write = &efa_mock_efa_qp_post_write_return_mock;
	will_return(efa_mock_efa_qp_post_write_return_mock, 0);

	/*
	 * Leave room for exactly 1 tx op. The first segment will post and
	 * fill the queue, then the second segment hits -FI_EAGAIN.
	 */
	efa_proto_ep->efa_outstanding_tx_ops = efa_proto_ep->efa_max_outstanding_tx_ops - 1;

	iov.iov_base = send_buff.buff;
	iov.iov_len = 128;
	rma_iov.addr = 0x87654321;
	rma_iov.len = 128;
	rma_iov.key = 123456;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr,
					&rma_iov, 1, NULL, 0);

	assert_int_equal(g_ibv_submitted_wr_id_cnt, 0);
	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);

	/*
	 * With the fix, the txe must still be live because the first
	 * segment is in-flight (efa_outstanding_tx_ops > 0).
	 */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 1);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops,
			 efa_proto_ep->efa_max_outstanding_tx_ops);
	assert_int_equal(peer->efa_outstanding_tx_ops, 1);

	/*
	 * Drive the in-flight segment's completion through the real
	 * completion handler. Pre-fix, this dereferences the freed txe
	 * (SEGV/UAF). Post-fix, it releases the txe cleanly because the
	 * generic writemsg clamped bytes_write_total_len to match what
	 * was submitted.
	 */
	wr_id = (uint64_t) g_ibv_submitted_wr_id_vec[0];
	inflight_pke = efa_proto_cq_get_pke_from_wr_id_solicited(wr_id);
	efa_proto_ep_record_tx_op_completed(efa_proto_ep, inflight_pke);
	efa_proto_pke_handle_rma_completion(inflight_pke);

	/* The txe was released by the completion path. No leak. */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 0);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops,
			 efa_proto_ep->efa_max_outstanding_tx_ops - 1);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);
	assert_true(dlist_empty(&peer->outstanding_tx_pkts));

	/* Restore */
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = max_rdma_size_orig;
	efa_unit_test_buff_destruct(&send_buff);
}

/**
 * @brief Reproduce the rma_pingpong double-free under app retry
 *
 * Mirrors the pingpong application pattern: after fi_writemsg returns
 * -FI_EAGAIN on a multi-segment write, the application retries the same
 * operation. A second fi_writemsg allocates a second txe while the first
 * txe's segment-1 packet is still in-flight. Pre-fix, the first txe is
 * already freed by the unconditional release in efa_proto_rma_generic_writemsg,
 * so when segment 1 completes, efa_proto_pke_handle_rma_completion dereferences
 * freed memory and eventually calls free() twice (double-free / UAF).
 *
 * This test is expected to SEGV or trip ASan / glibc tcache pre-fix, and
 * pass cleanly post-fix.
 */
void test_efa_proto_rma_partial_post_retry_no_double_free(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	struct efa_proto_peer *peer;
	struct efa_unit_test_buff send_buff;
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	struct efa_proto_pke *inflight_pke;
	fi_addr_t addr;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	size_t max_rdma_size_orig;
	uint64_t first_wr_id;
	void *desc;
	int ret;

	/* Skip test on platforms that don't support RDMA write. */
	if (!efa_device_support_rdma_write()) {
		skip();
		return;
	}

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep,
				  base_ep.util_ep.ep_fid);

	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(efa_proto_ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
				EFA_PROTO_EXTRA_FEATURE_RDMA_READ |
				EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;

	efa_proto_ep->use_device_rdma = true;

	efa_unit_test_buff_construct(&send_buff, resource, 128);
	desc = fi_mr_desc(send_buff.mr);

	/* Force 2-segment write: 128 bytes with max_rdma_size=64 */
	max_rdma_size_orig = efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size;
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = 64;

	/*
	 * Saturate tx queue so every call's first segment posts and second
	 * segment hits -FI_EAGAIN. Each call leaves exactly 1 in-flight pkt
	 * but fails overall.
	 */
	efa_proto_ep->efa_outstanding_tx_ops = efa_proto_ep->efa_max_outstanding_tx_ops - 1;

	/* Only the first call posts — it will fill the queue to max. */
	g_efa_unit_test_mocks.efa_qp_post_write = &efa_mock_efa_qp_post_write_return_mock;
	will_return(efa_mock_efa_qp_post_write_return_mock, 0);

	iov.iov_base = send_buff.buff;
	iov.iov_len = 128;
	rma_iov.addr = 0x87654321;
	rma_iov.len = 128;
	rma_iov.key = 123456;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr,
					&rma_iov, 1, NULL, 0);

	/* First attempt: posts segment 1, fails on segment 2. */
	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	first_wr_id = (uint64_t) g_ibv_submitted_wr_id_vec[0];

	/*
	 * Simulate app retry BEFORE the in-flight completion arrives. The
	 * queue is still saturated so even segment 1 of the retry gets
	 * -FI_EAGAIN immediately (nothing posted). The retry must not
	 * disturb the first in-flight txe.
	 */
	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	/* txe1 must still be live; retry's txe2 was released inline. */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 1);
	assert_int_equal(peer->efa_outstanding_tx_ops, 1);

	/*
	 * Now drive the in-flight completion. Pre-fix, the first txe was
	 * freed and context_pkt_entry->ope points into freed memory — the
	 * handler's write to txe->bytes_write_completed and subsequent
	 * efa_proto_txe_release trigger UAF / double-free.
	 */
	inflight_pke = efa_proto_cq_get_pke_from_wr_id_solicited(first_wr_id);
	efa_proto_ep_record_tx_op_completed(efa_proto_ep, inflight_pke);
	efa_proto_pke_handle_rma_completion(inflight_pke);

	/* Post-fix: both txes have been released; peer/ep state is clean. */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 0);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);
	assert_true(dlist_empty(&peer->outstanding_tx_pkts));

	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = max_rdma_size_orig;
	efa_unit_test_buff_destruct(&send_buff);
}

/**
 * @brief Test that partial RDMA read post failure doesn't release the txe
 *
 * Same bug pattern as the write test: efa_proto_ope_post_read() can post
 * the first segment successfully then fail on a subsequent segment.
 * The caller efa_proto_rma_generic_readmsg() must not release the txe
 * when segments are in-flight. The in-flight completion must release
 * the txe cleanly (no leak).
 */
void test_efa_proto_rma_post_remote_read_partial_fail_no_txe_release(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	struct efa_proto_peer *peer;
	struct efa_unit_test_buff recv_buff;
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	struct efa_proto_pke *inflight_pke;
	fi_addr_t addr;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	size_t max_rdma_size_orig;
	uint32_t vendor_part_id_orig;
	uint64_t wr_id;
	void *desc;
	int ret;

	/* Skip test on platforms that don't support RDMA read. */
	if (!efa_device_support_rdma_read()) {
		skip();
		return;
	}

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep,
				  base_ep.util_ep.ep_fid);

	/* Set up peer with RDMA read support */
	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(efa_proto_ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_READ;
	/* Match device versions so efa_proto_interop_rdma_read returns true */
	vendor_part_id_orig = g_efa_selected_device_list[0].ibv_attr.vendor_part_id;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = 0xEFA1;
	peer->device_version = 0xEFA1;

	/* Enable RDMA read */
	efa_proto_ep->use_device_rdma = true;

	/* Create a 128-byte registered buffer */
	efa_unit_test_buff_construct(&recv_buff, resource, 128);
	desc = fi_mr_desc(recv_buff.mr);

	/* Force 2-segment read: 128 bytes with max_rdma_size=64 */
	max_rdma_size_orig = efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size;
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = 64;

	/* Mock: first segment's efa_qp_post_read succeeds */
	g_efa_unit_test_mocks.efa_qp_post_read = &efa_mock_efa_qp_post_read_return_mock;
	will_return(efa_mock_efa_qp_post_read_return_mock, 0);

	/*
	 * Leave room for exactly 1 tx op so the second segment fails.
	 */
	efa_proto_ep->efa_outstanding_tx_ops = efa_proto_ep->efa_max_outstanding_tx_ops - 1;

	iov.iov_base = recv_buff.buff;
	iov.iov_len = 128;
	rma_iov.addr = 0x87654321;
	rma_iov.len = 128;
	rma_iov.key = 123456;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr,
					&rma_iov, 1, NULL, 0);

	assert_int_equal(g_ibv_submitted_wr_id_cnt, 0);
	ret = fi_readmsg(resource->ep, &msg, 0);
	/*
	 * Restore the spoofed device state immediately so that a mid-test
	 * assertion failure below does not leak state into the next test.
	 * efa_proto_interop_rdma_read() is only consulted during the protocol
	 * selection inside fi_readmsg(), so the spoofed values are no longer
	 * needed once it has returned.
	 */
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = max_rdma_size_orig;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = vendor_part_id_orig;

	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);

	/*
	 * With the fix, the txe must still be live because the first
	 * segment is in-flight.
	 */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 1);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops,
			 efa_proto_ep->efa_max_outstanding_tx_ops);
	assert_int_equal(peer->efa_outstanding_tx_ops, 1);

	/*
	 * Drive the in-flight segment's completion through the real
	 * completion handler. Pre-fix, this dereferences the freed txe
	 * (SEGV/UAF). Post-fix, it releases the txe cleanly because the
	 * generic readmsg clamped bytes_read_total_len to match what was
	 * submitted.
	 */
	wr_id = (uint64_t) g_ibv_submitted_wr_id_vec[0];
	inflight_pke = efa_proto_cq_get_pke_from_wr_id_solicited(wr_id);
	efa_proto_ep_record_tx_op_completed(efa_proto_ep, inflight_pke);
	efa_proto_pke_handle_rma_completion(inflight_pke);

	/* The txe was released by the completion path. No leak. */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 0);
	assert_int_equal(efa_proto_ep->efa_outstanding_tx_ops,
			 efa_proto_ep->efa_max_outstanding_tx_ops - 1);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);
	assert_true(dlist_empty(&peer->outstanding_tx_pkts));

	efa_unit_test_buff_destruct(&recv_buff);
}

/**
 * @brief Retry variant of the RDMA read partial-post test.
 *
 * Mirror of test_efa_proto_rma_partial_post_retry_no_double_free for the
 * read path. Proves that when fi_readmsg() fails mid-multi-segment,
 * a subsequent retry does not reuse (and thereby corrupt) a freed txe
 * that the in-flight segment's completion still references.
 */
void test_efa_proto_rma_partial_post_retry_no_double_free_read(
		void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	struct efa_proto_peer *peer;
	struct efa_unit_test_buff recv_buff;
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	struct efa_proto_pke *inflight_pke;
	fi_addr_t addr;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	size_t max_rdma_size_orig;
	uint32_t vendor_part_id_orig;
	uint64_t first_wr_id;
	void *desc;
	int ret;

	/* Skip test on platforms that don't support RDMA read. */
	if (!efa_device_support_rdma_read()) {
		skip();
		return;
	}

	efa_unit_test_resource_construct_rdm_shm_disabled(resource);
	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep,
				  base_ep.util_ep.ep_fid);

	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(efa_proto_ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_READ;
	vendor_part_id_orig = g_efa_selected_device_list[0].ibv_attr.vendor_part_id;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = 0xEFA1;
	peer->device_version = 0xEFA1;

	efa_proto_ep->use_device_rdma = true;

	efa_unit_test_buff_construct(&recv_buff, resource, 128);
	desc = fi_mr_desc(recv_buff.mr);

	max_rdma_size_orig = efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size;
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = 64;

	/*
	 * Saturate tx queue so each call's first segment posts once and the
	 * second segment hits -FI_EAGAIN.
	 */
	efa_proto_ep->efa_outstanding_tx_ops = efa_proto_ep->efa_max_outstanding_tx_ops - 1;

	g_efa_unit_test_mocks.efa_qp_post_read = &efa_mock_efa_qp_post_read_return_mock;
	will_return(efa_mock_efa_qp_post_read_return_mock, 0);

	iov.iov_base = recv_buff.buff;
	iov.iov_len = 128;
	rma_iov.addr = 0x87654321;
	rma_iov.len = 128;
	rma_iov.key = 123456;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr,
					&rma_iov, 1, NULL, 0);

	/* First attempt: posts segment 1, fails on segment 2. */
	ret = fi_readmsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	first_wr_id = (uint64_t) g_ibv_submitted_wr_id_vec[0];

	/*
	 * Retry BEFORE the in-flight completion arrives. Queue is still
	 * saturated so the retry's segment 1 immediately returns -FI_EAGAIN
	 * (nothing posted). The retry must not disturb the first in-flight
	 * txe.
	 */
	ret = fi_readmsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EAGAIN);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 1);
	assert_int_equal(peer->efa_outstanding_tx_ops, 1);

	/*
	 * Restore spoofed device state now that fi_readmsg has consumed it.
	 * Done before the final assertions so a failure there does not
	 * leak into subsequent tests.
	 */
	efa_proto_ep_domain(efa_proto_ep)->device->max_rdma_size = max_rdma_size_orig;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = vendor_part_id_orig;

	/*
	 * Drive the in-flight completion. Pre-fix, txe1 was freed by the
	 * first fi_readmsg's error path; the completion handler's writes
	 * to txe->bytes_read_completed UAF the freed slab slot (which the
	 * retry may have re-used).
	 */
	inflight_pke = efa_proto_cq_get_pke_from_wr_id_solicited(first_wr_id);
	efa_proto_ep_record_tx_op_completed(efa_proto_ep, inflight_pke);
	efa_proto_pke_handle_rma_completion(inflight_pke);

	/* Clean drain: both txes released, peer/ep state clean. */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 0);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);
	assert_true(dlist_empty(&peer->outstanding_tx_pkts));

	efa_unit_test_buff_destruct(&recv_buff);
}


/**
 * @brief Test that efa_proto_rma_should_read_using_rdma returns false
 *        when peer has p2p_supported=false
 */
void test_efa_proto_rma_should_read_using_rdma_peer_p2p_false(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;
	uint32_t vendor_part_id_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_READ;
	vendor_part_id_orig = g_efa_selected_device_list[0].ibv_attr.vendor_part_id;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = 0xEFA1;

	ep->use_device_rdma = true;

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_READ;
	peer.device_version = 0xEFA1;
	peer.p2p_supported = false;

	result = efa_proto_rma_should_read_using_rdma(ep, &peer, true);
	assert_false(result);

	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = vendor_part_id_orig;
	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that efa_proto_rma_should_read_using_rdma returns true
 *        when peer has p2p_supported=true
 */
void test_efa_proto_rma_should_read_using_rdma_peer_p2p_true(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;
	uint32_t vendor_part_id_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_READ;
	vendor_part_id_orig = g_efa_selected_device_list[0].ibv_attr.vendor_part_id;
	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = 0xEFA1;

	ep->use_device_rdma = true;

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_READ;
	peer.device_version = 0xEFA1;
	peer.p2p_supported = true;

	result = efa_proto_rma_should_read_using_rdma(ep, &peer, true);
	assert_true(result);

	g_efa_selected_device_list[0].ibv_attr.vendor_part_id = vendor_part_id_orig;
	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that efa_proto_rma_should_write_using_rdma returns false
 *        when peer has p2p_supported=false
 */
void test_efa_proto_rma_should_write_using_rdma_peer_p2p_false_returns_false(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	bool result;
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_WRITE;

	ep->use_device_rdma = true;
	ep->homogeneous_peers = false;

	peer.flags = EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer.extra_info[0] = EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE;
	peer.p2p_supported = false;
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = efa_proto_rma_should_write_using_rdma(ep, &txe, &peer, true);
	assert_false(result);

	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that efa_proto_rma_should_read_using_rdma works for homogeneous
 *        peers without requiring a handshake, using local ep p2p state.
 *
 * When ep has FI_HMEM with hmem_p2p_opt=DISABLED, should return false
 * even without handshake received.
 */
void test_efa_proto_rma_should_read_using_rdma_homogeneous_no_p2p(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_READ;

	ep->use_device_rdma = true;
	ep->homogeneous_peers = true;
	ep->base_ep.info->caps |= FI_HMEM;
	ep->hmem_p2p_opt = FI_HMEM_P2P_DISABLED;

	/* Peer has no handshake - homogeneous path should not require it */
	peer.flags = 0;

	result = efa_proto_rma_should_read_using_rdma(ep, &peer, true);
	assert_false(result);

	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that efa_proto_rma_should_read_using_rdma returns true for
 *        homogeneous peers when local ep supports p2p (no FI_HMEM).
 */
void test_efa_proto_rma_should_read_using_rdma_homogeneous_with_p2p(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_READ;

	ep->use_device_rdma = true;
	ep->homogeneous_peers = true;

	/* No FI_HMEM → always p2p. No handshake needed for homogeneous. */
	peer.flags = 0;

	result = efa_proto_rma_should_read_using_rdma(ep, &peer, true);
	assert_true(result);

	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that efa_proto_rma_should_write_using_rdma works for self peer
 *        without requiring a handshake, using local ep p2p state.
 */
void test_efa_proto_rma_should_write_using_rdma_self_no_p2p(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_peer peer = {0};
	struct efa_proto_ope txe = {0};
	struct efa_proto_ep *ep;
	uint32_t efa_device_caps_orig;
	bool result;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);
	ep = container_of(resource->ep, struct efa_proto_ep,
			  base_ep.util_ep.ep_fid);

	efa_device_caps_orig = g_efa_selected_device_list[0].device_caps;
	g_efa_selected_device_list[0].device_caps |= EFADV_DEVICE_ATTR_CAPS_RDMA_WRITE;

	ep->use_device_rdma = true;
	ep->base_ep.info->caps |= FI_HMEM;
	ep->hmem_p2p_opt = FI_HMEM_P2P_DISABLED;

	/* Self peer - no handshake needed */
	peer.is_self = true;
	peer.flags = 0;
	txe.fi_flags = 0;
	txe.iov_count = 1;
	txe.rma_iov_count = 1;

	result = efa_proto_rma_should_write_using_rdma(ep, &txe, &peer, true);
	assert_false(result);

	g_efa_selected_device_list[0].device_caps = efa_device_caps_orig;
}

/**
 * @brief Test that a successful inject RDMA write bumps the write counter
 *
 * The inject entry points (fi_inject_write / fi_inject_writedata) set 
 * NO_COMPLETION
 * on the txe to suppress the success CQ entry per inject semantics, but
 * the op still counts as a completed transfer, so the FI_WRITE counter
 * must be incremented when the device write completes.
 *
 * This test binds a counter with FI_WRITE, issues fi_inject_write over
 * device RDMA (mocked efa_qp_post_write), drives the completion through
 * the real completion handler, and asserts: counter == 1, no CQ entry,
 * txe released.
 */
void test_efa_proto_rma_inject_write_bumps_tx_counter(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_proto_ep *efa_proto_ep;
	struct efa_proto_peer *peer;
	struct efa_proto_pke *inflight_pke;
	struct fid_cntr *cntr;
	struct fi_cntr_attr cntr_attr = {0};
	struct fi_cq_data_entry cq_entry;
	fi_addr_t addr;
	struct efa_ep_addr raw_addr;
	size_t raw_addr_len = sizeof(raw_addr);
	uint64_t wr_id;
	char buf[32] = {0};
	bool shm_permitted = false;
	int ret;

	/* Skip test on platforms that don't support RDMA write. */
	if (!efa_device_support_rdma_write()) {
		skip();
		return;
	}

	/*
	 * Mirror efa_unit_test_resource_construct_rdm_shm_disabled(), but
	 * bind a counter before enabling the endpoint.
	 */
	resource->hints = efa_unit_test_alloc_hints(FI_EP_RDM, EFA_FABRIC_NAME);
	assert_non_null(resource->hints);
	efa_unit_test_resource_construct_with_hints(resource, FI_EP_RDM,
						    FI_VERSION(1, 14),
						    resource->hints, false, true);
	ret = fi_setopt(&resource->ep->fid, FI_OPT_ENDPOINT,
			FI_OPT_SHARED_MEMORY_PERMITTED, &shm_permitted,
			sizeof(shm_permitted));
	assert_int_equal(ret, 0);

	ret = fi_cntr_open(resource->domain, &cntr_attr, &cntr, NULL);
	assert_int_equal(ret, 0);
	ret = fi_ep_bind(resource->ep, &cntr->fid, FI_WRITE);
	assert_int_equal(ret, 0);

	ret = fi_enable(resource->ep);
	assert_int_equal(ret, 0);

	efa_proto_ep = container_of(resource->ep, struct efa_proto_ep,
				  base_ep.util_ep.ep_fid);

	/* Set up peer with RDMA write support */
	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;
	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	peer = efa_proto_ep_get_peer_explicit(efa_proto_ep, addr);
	peer->flags |= EFA_PROTO_PEER_HANDSHAKE_RECEIVED;
	peer->extra_info[0] |= EFA_PROTO_EXTRA_FEATURE_RDMA_WRITE |
				EFA_PROTO_EXTRA_FEATURE_UNSOLICITED_WRITE_RECV;

	efa_proto_ep->use_device_rdma = true;

	/* Mock: the device write posts successfully */
	g_efa_unit_test_mocks.efa_qp_post_write = &efa_mock_efa_qp_post_write_return_mock;
	will_return(efa_mock_efa_qp_post_write_return_mock, 0);

	assert_int_equal(g_ibv_submitted_wr_id_cnt, 0);
	ret = fi_inject_write(resource->ep, buf, sizeof(buf), addr,
			      0x87654321, 123456);
	assert_int_equal(ret, 0);
	assert_int_equal(g_ibv_submitted_wr_id_cnt, 1);

	/* No counter update before the device completion arrives */
	assert_int_equal(fi_cntr_read(cntr), 0);

	/* Drive the device completion through the real completion handler */
	wr_id = (uint64_t) g_ibv_submitted_wr_id_vec[0];
	inflight_pke = efa_proto_cq_get_pke_from_wr_id_solicited(wr_id);
	efa_proto_ep_record_tx_op_completed(efa_proto_ep, inflight_pke);
	efa_proto_pke_handle_rma_completion(inflight_pke);

	/* The write counter must be bumped exactly once... */
	assert_int_equal(fi_cntr_read(cntr), 1);

	/* ...without a CQ entry (inject semantics)... */
	assert_int_equal(fi_cq_read(resource->cq, &cq_entry, 1), -FI_EAGAIN);

	/* ...and the txe must be released (no leak) */
	assert_int_equal(efa_unit_test_get_ope_list_length(efa_proto_ep, EFA_PROTO_TXE), 0);
	assert_int_equal(peer->efa_outstanding_tx_ops, 0);

	/* ep must be closed before the counter */
	fi_close(&resource->ep->fid);
	resource->ep = NULL;
	fi_close(&cntr->fid);
}

/**
 * @brief Only works on nodes with EFA devices
 *
 * fi_writemsg to an fi_addr removed by fi_av_remove returns an error instead
 * of crashing.
 *
 * @param[in]	state		struct efa_resource that is managed by the framework
 */
void test_efa_proto_rma_writemsg_to_removed_addr(void **state)
{
	struct efa_resource *resource = *state;
	struct efa_unit_test_buff local_buff;
	struct efa_ep_addr raw_addr = {0};
	size_t raw_addr_len = sizeof(raw_addr);
	struct iovec iov;
	struct fi_msg_rma msg = {0};
	struct fi_rma_iov rma_iov;
	fi_addr_t addr;
	void *desc;
	int ret;

	efa_unit_test_resource_construct(resource, FI_EP_RDM, EFA_FABRIC_NAME);

	ret = fi_getname(&resource->ep->fid, &raw_addr, &raw_addr_len);
	assert_int_equal(ret, 0);
	raw_addr.qpn = 1;
	raw_addr.qkey = 0x1234;

	ret = fi_av_insert(resource->av, &raw_addr, 1, &addr, 0, NULL);
	assert_int_equal(ret, 1);

	assert_int_equal(fi_av_remove(resource->av, &addr, 1, 0), 0);

	efa_unit_test_buff_construct(&local_buff, resource, 4096 /* buff_size */);
	desc = fi_mr_desc(local_buff.mr);
	iov.iov_base = local_buff.buff;
	iov.iov_len = local_buff.size;
	rma_iov.addr = 0x87654321;
	rma_iov.len = local_buff.size;
	rma_iov.key = 123456;
	efa_unit_test_construct_msg_rma(&msg, &iov, &desc, 1, addr, &rma_iov, 1,
					NULL, 0);

	ret = fi_writemsg(resource->ep, &msg, 0);
	assert_int_equal(ret, -FI_EINVAL);

	efa_unit_test_buff_destruct(&local_buff);
}
