/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0-only */
/* SPDX-FileCopyrightText: Copyright Amazon.com, Inc. or its affiliates. All rights reserved. */

#if HAVE_CONFIG_H
#include <config.h>
#endif /* HAVE_CONFIG_H */

#ifndef _EFA_PROTO_RMA_H_
#define _EFA_PROTO_RMA_H_

#include <rdma/fi_rma.h>

int efa_proto_rma_verified_copy_iov(struct efa_proto_ep *ep, struct efa_rma_iov *rma,
			      size_t count, uint32_t flags,
			      struct iovec *iov, void **desc);

extern struct fi_ops_rma efa_proto_rma_ops;

struct efa_proto_ope *
efa_proto_rma_alloc_txe(struct efa_proto_ep *efa_proto_ep,
		      struct efa_proto_peer *peer,
		      const struct fi_msg_rma *msg_rma,
		      uint32_t op,
		      uint64_t fi_flags,
		      uint32_t internal_flags);

ssize_t efa_proto_rma_choose_read_protocol(struct efa_proto_ep *ep,
					 struct efa_proto_ope *txe);

ssize_t efa_proto_rma_choose_write_protocol(struct efa_proto_ep *ep,
					  struct efa_proto_ope *txe);

ssize_t efa_proto_rma_post_write(struct efa_proto_ep *ep, struct efa_proto_ope *txe);

ssize_t efa_proto_rma_post_write_proto(struct efa_proto_ep *ep,
				     struct efa_proto_ope *txe,
				     struct efa_proto_proto *proto);

ssize_t efa_proto_rma_post_read(struct efa_proto_ep *ep, struct efa_proto_ope *txe);

/**
 * @brief Determine if one-sided fi_read should use device RDMA read.
 *
 * For one-sided fi_read, there is no NACK fallback. The sender must
 * know upfront whether the peer's buffers are NIC-accessible (p2p).
 *
 * @param[in] ep	Endpoint
 * @param[in] peer	Peer to read from
 * @param[in] use_p2p	Whether local p2p is available
 * @return bool		Whether device RDMA read should be used
 */
static inline
bool efa_proto_rma_should_read_using_rdma(struct efa_proto_ep *ep,
					struct efa_proto_peer *peer,
					bool use_p2p)
{
	return efa_proto_interop_rdma_read(ep, peer) &&
	       efa_both_support_p2p(ep, peer, use_p2p);
}

/**
 * @brief Maximum payload of a single device RDMA write WQE.
 *
 * A write larger than this is split into multiple WQEs of at most this size.
 * The cap is the smaller of the configured segment size and what the device
 * accepts for one RDMA operation.
 */
static inline
size_t efa_proto_rma_write_wqe_cap(struct efa_proto_ep *ep)
{
	return MIN(efa_env.efa_write_segment_size,
		   efa_proto_ep_domain(ep)->device->max_rdma_size);
}

static inline
bool efa_proto_rma_should_write_using_rdma(struct efa_proto_ep *ep, struct efa_proto_ope *txe,
					  struct efa_proto_peer *peer, bool use_p2p)
{
	if (txe->fi_flags & FI_REMOTE_CQ_DATA) {
		/*
		 * Because EFA is unordered and EFA iov descriptions can be more
		 * expressive than the IBV sge's, we only implement
		 * FI_REMOTE_CQ_DATA using RDMA_WRITE_WITH_IMM when a single iov
		 * is given, otherwise we use sends to emulate it.
		 */
		if (txe->iov_count > 1 || txe->rma_iov_count > 1)
			return false;
		/*
		 * A writedata larger than one WQE would be segmented into
		 * several WRITE_WITH_IMM WQEs. Each segment carries the
		 * immediate data, so the target would receive one CQE per
		 * segment, each reporting only the segment length instead of
		 * the full payload length (and a debug build would trip the
		 * single-WQE assert in efa_proto_pke_write()). Use the emulated
		 * write path instead: it delivers exactly one FI_REMOTE_CQ_DATA
		 * completion with the full length.
		 */
		if (txe->total_len > efa_proto_rma_write_wqe_cap(ep))
			return false;
		/**
		 * Unsolicited write recv is a feature that makes rdma-write with
		 * imm not consume an rx buffer on the responder side, and this
		 * feature requires consistent support status on both sides.
		 */
		if (!ep->homogeneous_peers &&
		    (efa_proto_ep_support_unsolicited_write_recv(ep) != efa_proto_peer_support_unsolicited_write_recv(peer))) {
			char err_msg[EFA_ERROR_MSG_BUFFER_LENGTH] = {0};
			(void) efa_proto_construct_msg_with_local_and_peer_information(ep, peer, err_msg, "", EFA_ERROR_MSG_BUFFER_LENGTH);
			EFA_INFO(FI_LOG_EP_DATA,
				"Inconsistent support status detected on unsolicited write recv.\n"
				"My support status: %d, peer support status: %d. %s.\n"
				"This is usually caused by inconsistent efa driver, libfabric, or rdma-core versions.\n"
				"Libfabric will use emulated write protocols and the performance is suboptimal.\n"
				"Please use consistent software versions on both hosts, or disable the unsolicited write "
				"recv feature by setting environment variable FI_EFA_USE_UNSOLICITED_WRITE_RECV=0\n",
				ep->base_ep.qp->unsolicited_write_recv_enabled, efa_proto_peer_support_unsolicited_write_recv(peer),
				err_msg);
			return false;
		}
	}

	return efa_both_support_rdma_write(ep, peer) &&
	       efa_both_support_p2p(ep, peer, use_p2p);
}

/**
 * @brief Whether a writedata should use the native "notified write".
 *
 * Above the WQE cap a single-iov FI_REMOTE_CQ_DATA write is carried by native
 * plain RDMA writes plus one NOTIFY control packet (so the target still sees
 * exactly one full-length completion) instead of the slower emulated write.
 * Allowed only when the device supports RDMA write + p2p, the peer positively
 * advertises the feature, and the op is neither delivery-complete nor inject
 * (DC stays on the emulated DC protocols; inject is tiny).
 */
static inline
bool efa_proto_rma_should_write_notified(struct efa_proto_ep *ep,
				       struct efa_proto_ope *txe,
				       struct efa_proto_peer *peer, bool use_p2p)
{
	if (!(txe->fi_flags & FI_REMOTE_CQ_DATA))
		return false;
	if (txe->fi_flags & (FI_DELIVERY_COMPLETE | FI_INJECT))
		return false;
	if (txe->iov_count > 1 || txe->rma_iov_count > 1)
		return false;
	if (txe->total_len <= efa_proto_rma_write_wqe_cap(ep))
		return false;

	return efa_both_support_rdma_write(ep, peer) &&
	       efa_both_support_p2p(ep, peer, use_p2p) &&
	       efa_both_support_write_notify(ep, peer);
}

bool efa_proto_rma_should_write_using_longread(struct efa_proto_ep *ep,
					     struct efa_proto_ope *txe,
					     struct efa_proto_peer *peer,
					     bool use_p2p);

#endif
