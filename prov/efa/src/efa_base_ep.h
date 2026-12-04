/* SPDX-License-Identifier: BSD-2-Clause OR GPL-2.0-only */
/* SPDX-FileCopyrightText: Copyright Amazon.com, Inc. or its affiliates. All rights reserved. */

#ifndef EFA_BASE_EP_H
#define EFA_BASE_EP_H

#include <arpa/inet.h>
#include <infiniband/verbs.h>
#include <infiniband/efadv.h>

#include "ofi.h"
#include "ofi_util.h"
#include "efa_av.h"
#include "efa_cacheline.h"
#include "efa_thread_annotations.h"
#include "proto/efa_proto_protocol.h"
#include "efa_data_path_direct_structs.h"

#define EFA_QP_DEFAULT_SERVICE_LEVEL 0
#define EFA_QP_LOW_LATENCY_SERVICE_LEVEL 8
#define EFA_ERROR_MSG_BUFFER_LENGTH 1024

/* 0x80000000 and up is the privileged Q Key range, which is not usable by
 * unprivileged endpoints. Both the provider generated QKEYs and the ones
 * supplied by the application must stay below it. */
#define EFA_QKEY_PRIVILEGED_MASK 0x80000000

/* Default rnr_retry for efa-proto ep.
 * If first attempt to send a packet failed,
 * this value controls how many times firmware
 * retries the send before it report an RNR error
 * (via rdma-core error cq entry).
 * The valid number is from
 *      0 (no retry)
 * to
 *      EFA_RNR_INFINITY_RETRY (retry infinitely)
 */
#define EFA_PROTO_DEFAULT_RNR_RETRY	(3)
/**
 * Infinite retry.
 * NOTICE: this is the default rnr_retry
 * mode for SRD qp. So modifying qp_attr.rnr_retry
 * to this value has the same behavior as
 * not modifying qp's rnr_retry attribute
 */
#define EFA_RNR_INFINITE_RETRY		(7)

#define efa_rx_flags(efa_base_ep) ((efa_base_ep)->util_ep.rx_op_flags)
#define efa_tx_flags(efa_base_ep) ((efa_base_ep)->util_ep.tx_op_flags)

/*
 * Members are ordered by use, so the ones every post reads share the first
 * cache lines, and by size, so there are no holes. ibv_qp is only used to
 * create and destroy the QP, so it goes last.
 */
struct efa_qp {
	struct ibv_qp_ex *ibv_qp_ex;
	struct efa_base_ep *base_ep;
	uint32_t qp_num;
	uint32_t qkey;
	uint16_t max_inline_send;
	uint16_t max_inline_write;
	bool data_path_direct_enabled;
	bool unsolicited_write_recv_enabled;
#if HAVE_EFA_DATA_PATH_DIRECT
	/* QP generation counter, kept here and not in data_path_direct_qp so
	 * it fills the space after the members above instead of adding padding
	 * at the end of data_path_direct_qp. */
	uint16_t gen;
	struct efa_data_path_direct_qp data_path_direct_qp;
#endif
	struct ibv_qp *ibv_qp;
};

/* Cache line 0 holds what every post reads; the send queue state that follows
 * it is split so the lock and doorbell pointers share line 0 with it. */
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, ibv_qp_ex, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, base_ep, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, qp_num, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, qkey, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, max_inline_send, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, max_inline_write, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_enabled, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, unsolicited_write_recv_enabled, 0);
#if HAVE_EFA_DATA_PATH_DIRECT
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, gen, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.wrid, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.wrid_idx_pool, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.wqlock, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.db, 0);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.wqe_size, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.max_batch, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.phase, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.pc, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.desc_mask, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.wrid_idx_pool_next, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.gen_mask, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.shifted_gen, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.wq.req_id_64_bit, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.desc, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.num_wqe_pending, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.num_uncommitted_wqes, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.sq.action_block_offset, 1);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.wrid, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.wrid_idx_pool, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.wqlock, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.db, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.wqe_size, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.max_batch, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.phase, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.pc, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.desc_mask, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.wrid_idx_pool_next, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.gen_mask, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.shifted_gen, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.wq.req_id_64_bit, 2);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_qp, data_path_direct_qp.rq.buf, 2);
#endif

/*
 * Query the device's maximum inline data for a QP configuration. qp_flags and
 * flags are the EFADV_INLINE_DATA_ATTR_* bits describing the QP whose inline
 * size is queried: a QP that carries completion actions with data has a smaller
 * inline region, because the action block occupies part of the WQE. Returns the
 * max inline size (>= 0) or a negative errno (-FI_ENOSYS on builds without
 * efadv completion-action support). Shared by QP creation (to clamp the
 * requested inline size) and fi_getopt (to report the effective inline size).
 *
 * Defined in efa_base_ep.c so the efadv attr types stay confined to a TU
 * compiled with the efa provider's rdma-core include path.
 */
int efa_query_max_inline_data(struct ibv_context *ctx, uint32_t flags);

/**
 * @brief Clamp an inline size to what the endpoint's QP can carry
 *
 * Completion actions put an action block in the send queue entry, which leaves
 * less inline room than the device's inline_buf_size_ex. This queries the
 * device's inline limit for the endpoint's QP configuration and returns the
 * smaller of that and @p size, or @p size itself when the query is
 * unavailable.
 *
 * @param[in] ep	efa base endpoint
 * @param[in] size	inline size to clamp
 * @return the clamped inline size in bytes
 */
size_t efa_base_ep_clamp_inline_size(struct efa_base_ep *ep, size_t size);

#if HAVE_INLINE_BUF_SIZE_EX
/*
 * Query the device's maximum send-queue depth for a wide-WQE configuration.
 * Wide WQEs consume more send-queue memory per entry, lowering the max depth.
 * sq_depth_flags selects which wide-WQE feature(s) apply
 * (EFADV_SQ_DEPTH_ATTR_INLINE_WRITE for large inline data,
 * EFADV_SQ_DEPTH_ATTR_COMP_ACTION_WITH_DATA for actions); max_inline_data is the inline
 * size the QP will use. Returns the max SQ depth (>= 0) or a negative errno.
 * Shared by QP creation (to clamp max_send_wr) and fi_getopt (to report the
 * effective tx size).
 */
int efa_query_max_sq_depth(struct ibv_context *ctx, uint32_t sq_depth_flags,
			   uint32_t max_inline_data);
#endif /* HAVE_INLINE_BUF_SIZE_EX */

struct efa_av;
struct efa_xpu_ep_state;

struct efa_recv_wr {
	/** @brief Work request struct used by rdma-core */
	struct ibv_recv_wr wr;

	/** @brief Scatter gather element array
	 *
	 * @details
	 * EFA device supports a maximum of 2 iov/SGE
	 */
	struct ibv_sge sge[2];
};

/*
 * FI_CONTEXT2 mode of an endpoint (and of the CQ it is bound to). efa-direct
 * can only use the caller-supplied context buffer when USE_CONTEXT2. Otherwise
 * the provider must not dereference the context buffer, so features that depend
 * on it (inject, selective completion, MR tracking) are disabled. UNASSIGNED is
 * used only by a CQ before its first endpoint is enabled; an endpoint is always
 * NO_CONTEXT or USE_CONTEXT2.
 */
enum context_mode {
	UNASSIGNED,
	NO_CONTEXT,
	USE_CONTEXT2,
};

/*
 * Members after util_ep are ordered by use and by size, so there are no
 * holes: cache line 6 holds what every post reads, line 7 what operation
 * tracking and the RMA limits need, and line 8 what only setup and teardown
 * use. util_ep has to stay first because libfabric casts a fid to the ep, and
 * it is 384 bytes, so line 6 starts right after it.
 */
struct efa_base_ep {
	struct util_ep util_ep;

	/* cache line 6: read by every post */
	struct efa_qp *qp;
	struct efa_av *av;
	struct efa_domain *domain;
	struct efa_recv_wr *efa_recv_wr_vec;
	size_t recv_wr_index;
	size_t max_msg_size;		/**< #FI_OPT_MAX_MSG_SIZE */
	size_t inject_msg_size;		/**< #FI_OPT_INJECT_MSG_SIZE */
	enum context_mode context_mode;
	bool efa_qp_enabled;
	bool is_wr_started;
	bool use_unsolicited_write_recv;

	/* Whether completion-action support is enabled on this endpoint
	 * (via FI_OPT_EFA_COMP_ACTION). Must be set before the endpoint is
	 * enabled because it governs QP send-queue allocation (wide WQEs). */
	bool comp_action_enabled;

	/* cache line 7: operation tracking and RMA limits.
	 *
	 * Pools and list for outstanding operation entries, one pool per
	 * direction. Each endpoint type fills them with its own entry
	 * type, efa_direct_ope for efa-direct and efa_proto_ope for efa-proto.
	 * Entries from both are linked via ope_list and used to warn on MR
	 * close while an operation that still references the MR is in flight. */
	struct ofi_bufpool *txe_pool;
	struct ofi_bufpool *rxe_pool;
	struct dlist_entry ope_list;
	size_t max_rma_size;		/**< #FI_OPT_MAX_RMA_SIZE */
	size_t inject_rma_size;		/**< #FI_OPT_INJECT_RMA_SIZE */
	struct fi_info *info;
	size_t rnr_retry;

	/* cache line 8: setup and teardown only */
	struct efa_ep_addr src_addr;

	/* XPU resources handed out by fi_ep_export_xpu(), released on close */
	struct efa_xpu_ep_state *xpu_state;

	/* entry for efa_domain->base_ep_list */
	struct dlist_entry base_ep_entry;

	bool util_ep_initialized;
	/* 7 bytes of trailing padding: sizeof is a multiple of 8 */
};

/*
 * util_ep is 384 bytes, so the members after it start cache line 6. It is 8
 * bytes larger with --enable-debug, which moves everything after it, so the
 * placement is only checked in release builds.
 */
#if !ENABLE_DEBUG
EFA_ASSERT_FIELD_STARTS_CACHELINE(struct efa_base_ep, qp);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, qp, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, av, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, domain, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, efa_recv_wr_vec, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, recv_wr_index, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, max_msg_size, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, inject_msg_size, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, context_mode, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, efa_qp_enabled, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, is_wr_started, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, use_unsolicited_write_recv, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, comp_action_enabled, 6);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, txe_pool, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, rxe_pool, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, ope_list, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, max_rma_size, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, inject_rma_size, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, info, 7);
EFA_ASSERT_FIELD_IN_CACHELINE(struct efa_base_ep, rnr_retry, 7);
EFA_ASSERT_MAX_CACHELINES(struct efa_base_ep, 9);
#endif

int efa_base_ep_bind_av(struct efa_base_ep *base_ep, struct efa_av *av);

void efa_base_ep_destruct(struct efa_base_ep *base_ep);

int efa_base_ep_enable(struct efa_base_ep *base_ep)
	OFI_TSA_REQUIRES(efa_qp_table_lock_sym);

int efa_base_ep_construct(struct efa_base_ep *base_ep,
			  struct fid_domain* domain_fid,
			  struct fi_info *info,
			  ofi_ep_progress_func progress,
			  void *context);

size_t efa_base_ep_get_max_sq_depth(struct efa_base_ep *base_ep);

int efa_base_ep_getname(fid_t fid, void *addr, size_t *addrlen);

int efa_ep_open2(struct fid_domain *domain_fid, struct fi_info *user_info,
		 struct fid_ep **ep_fid, uint64_t flags, void *context);

int efa_ep_open(struct fid_domain *domain_fid, struct fi_info *user_info,
		struct fid_ep **ep_fid, void *context);

int efa_qp_create(struct efa_qp **qp, struct ibv_qp_init_attr_ex *init_attr_ex,
		   uint32_t tclass, bool enable_unsolicited_write_recv,
		   bool comp_action_enabled);

void efa_qp_destruct(struct efa_qp *qp);

void efa_base_ep_close_util_ep(struct efa_base_ep *base_ep);

int efa_base_ep_destruct_qp(struct efa_base_ep *base_ep);

int efa_base_ep_destruct_qp_unsafe(struct efa_base_ep *base_ep)
	OFI_TSA_REQUIRES(efa_qp_table_lock_sym);

bool efa_qp_support_op_in_order_aligned_128_bytes(struct efa_qp *qp,
						       enum ibv_wr_opcode op);

void efa_base_ep_write_eq_error(struct efa_base_ep *ep,
				ssize_t err,
				ssize_t prov_errno);

const char *efa_base_ep_raw_addr_str(struct efa_base_ep *base_ep, char *buf,
				     size_t *buflen);

struct efa_ep_addr *efa_base_ep_get_peer_raw_addr(struct efa_base_ep *base_ep,
						  fi_addr_t addr);

const char *efa_base_ep_get_peer_raw_addr_str(struct efa_base_ep *base_ep,
					      fi_addr_t addr, char *buf,
					      size_t *buflen);

struct efa_cq *efa_base_ep_get_tx_cq(struct efa_base_ep *ep);

struct efa_cq *efa_base_ep_get_rx_cq(struct efa_base_ep *ep);

int efa_base_ep_check_qp_in_order_aligned_128_bytes(struct efa_base_ep *base_ep,
						   enum ibv_wr_opcode op_code);

int efa_base_ep_insert_cntr_ibv_cq_poll_list(struct efa_base_ep *ep);

void efa_base_ep_remove_cntr_ibv_cq_poll_list(struct efa_base_ep *ep);

int efa_base_ep_create_and_enable_qp(struct efa_base_ep *ep);

void efa_base_ep_construct_ibv_qp_init_attr_ex(struct efa_base_ep *ep,
						struct ibv_qp_init_attr_ex *attr_ex,
						struct ibv_cq_ex *tx_cq,
						struct ibv_cq_ex *rx_cq);

#if ENABLE_DEBUG
void efa_ep_addr_print(char *prefix, struct efa_ep_addr *addr);
#endif

static inline size_t efa_base_ep_get_rx_pool_size(struct efa_base_ep *base_ep)
{
	return MIN(base_ep->domain->device->rdm_info->rx_attr->size, base_ep->info->rx_attr->size);
}

/*
 * efa_base_ep_get_max_sq_depth() is the device-advertised depth, lowered for an
 * efa-direct endpoint whose send queue entries are wide, so that the QP is created
 * with that depth and fi_getopt(FI_OPT_TX_SIZE) reports the same one.
 */
static inline size_t efa_base_ep_get_tx_pool_size(struct efa_base_ep *base_ep)
{
	return MIN(efa_base_ep_get_max_sq_depth(base_ep), base_ep->info->tx_attr->size);
}

#endif
