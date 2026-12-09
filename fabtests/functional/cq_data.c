/*
 * Copyright (c) 2013-2015 Intel Corporation.  All rights reserved.
 * Copyright (c) 2016, Cisco Systems, Inc. All rights reserved.
 * Copyright (c) 2026 Amazon.com, Inc. or its affiliates. All rights reserved.
 *
 * This software is available to you under the BSD license below:
 *
 *     Redistribution and use in source and binary forms, with or
 *     without modification, are permitted provided that the following
 *     conditions are met:
 *
 *      - Redistributions of source code must retain the above
 *        copyright notice, this list of conditions and the following
 *        disclaimer.
 *
 *      - Redistributions in binary form must reproduce the above
 *        copyright notice, this list of conditions and the following
 *        disclaimer in the documentation and/or other materials
 *        provided with the distribution.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>

#include <rdma/fi_errno.h>
#include <rdma/fi_endpoint.h>
#include <rdma/fi_cm.h>

#include <shared.h>

/* -W: drive the writedata path with fi_writemsg(FI_REMOTE_CQ_DATA)
 * instead of fi_writedata(). */
static bool use_writemsg;
/* -L: post the writes from a source MR registered with FI_WRITE only,
 * so the target cannot RDMA-read it. */
static bool src_write_only;
/* -X: register the target MR with FI_MR_RELAXED_ORDERING. */
static bool target_relaxed_ordering;

/* Deterministic, position-dependent payload byte. size_t math so the
 * pattern keeps varying well past 4 GiB. */
static inline unsigned char cq_data_pattern(size_t pos)
{
	return (unsigned char) (0xab ^ pos ^ (pos >> 8) ^
				(pos >> 16) ^ (pos >> 24) ^ (pos >> 32));
}

#define CQ_DATA_SENTINEL 0x5a

static void cq_data_fill_pattern(char *b, size_t size)
{
	size_t i;

	for (i = 0; i < size; i++)
		b[i] = (char) cq_data_pattern(i);
}

static void cq_data_fill_sentinel(char *b, size_t size)
{
	memset(b, CQ_DATA_SENTINEL, size);
}

/* Returns 0 if the whole buffer matches the pattern, otherwise -FI_EIO
 * and the first mismatching offset in *bad_off. */
static int cq_data_check_pattern(const char *b, size_t size, size_t *bad_off)
{
	size_t i;

	for (i = 0; i < size; i++) {
		if ((unsigned char) b[i] != cq_data_pattern(i)) {
			*bad_off = i;
			return -FI_EIO;
		}
	}
	return 0;
}

static uint64_t cq_data_mask(void)
{
	uint64_t mask = UINT64_MAX;

	if (fi->domain_attr->cq_data_size < sizeof(uint64_t))
		mask ^= mask << (fi->domain_attr->cq_data_size * 8);
	return mask;
}

/* -L: a second MR over the payload source, registered with FI_WRITE only.
 * The default MR keeps serving the key exchange. */
static struct fid_mr *src_mr;
static void *src_desc;

/* Block until one rx CQ entry (or an error completion) is available. */
static int cq_data_wait_one_rx(struct fi_cq_data_entry *comp)
{
	uint64_t start = ft_gettime_ms();
	uint64_t limit = (uint64_t) (timeout > 0 ? timeout : 60) * 1000;
	int ret;

	do {
		ret = fi_cq_read(rxcq, comp, 1);
		if (ret > 0)
			return FI_SUCCESS;
		if (ret == -FI_EAVAIL)
			return ft_cq_readerr(rxcq);
		if (ret < 0 && ret != -FI_EAGAIN) {
			FT_PRINTERR("fi_cq_read", ret);
			return ret;
		}
		if (ft_gettime_ms() - start > limit) {
			FT_ERR("timed out waiting for target CQ entry");
			return -FI_ETIMEDOUT;
		}
	} while (1);
}

/* After the expected completions, poll a CQ for drain_ms and fail if any
 * further entry shows up (a duplicate or a per-segment completion). */
static int cq_data_drain_extra(struct fid_cq *cq, int drain_ms,
			       const char *what)
{
	struct fi_cq_data_entry comp;
	uint64_t deadline = ft_gettime_ms() + drain_ms;
	int ret, extra = 0;

	while (ft_gettime_ms() < deadline) {
		ret = fi_cq_read(cq, &comp, 1);
		if (ret > 0) {
			extra++;
			FT_ERR("unexpected extra %s CQ entry: flags 0x%" PRIx64
			       ", len %zu, data 0x%" PRIx64,
			       what, comp.flags, comp.len, comp.data);
		} else if (ret == -FI_EAVAIL) {
			ft_cq_readerr(cq);
			extra++;
		} else if (ret < 0 && ret != -FI_EAGAIN) {
			FT_PRINTERR("fi_cq_read", ret);
			return ret;
		}
	}

	if (extra) {
		FT_ERR("%d extra %s CQ entries after the full transfer", extra,
		       what);
		return -FI_EIO;
	}
	fprintf(stdout, "no extra %s CQ entries: success\n", what);
	return FI_SUCCESS;
}

static int cq_data_server_writedata(size_t size, int iters)
{
	struct fi_cq_data_entry comp;
	uint64_t mask = cq_data_mask();
	size_t bad_off;
	int i, ret;

	for (i = 0; i < iters; i++) {
		ret = cq_data_wait_one_rx(&comp);
		if (ret)
			return ret;

		if (comp.flags !=
		    (FI_RMA | FI_REMOTE_WRITE | FI_REMOTE_CQ_DATA)) {
			FT_ERR("iter %d: wrong flags 0x%" PRIx64
			       " (expected FI_RMA|FI_REMOTE_WRITE|FI_REMOTE_CQ_DATA)",
			       i, comp.flags);
			return -FI_EBADFLAGS;
		}
		if (comp.len != size) {
			FT_ERR("iter %d: wrong len %zu (expected %zu)", i,
			       comp.len, size);
			return -FI_EIO;
		}
		if ((comp.data & mask) != (remote_cq_data & mask)) {
			FT_ERR("iter %d: wrong CQ data 0x%" PRIx64
			       " (expected 0x%" PRIx64 ")",
			       i, comp.data & mask, remote_cq_data & mask);
			return -FI_EIO;
		}

		ret = cq_data_check_pattern(rx_buf, size, &bad_off);
		if (ret) {
			FT_ERR("iter %d: data mismatch at offset %zu "
			       "(got 0x%02x, expected 0x%02x)", i, bad_off,
			       (unsigned char) rx_buf[bad_off],
			       cq_data_pattern(bad_off));
			return ret;
		}

		fprintf(stdout,
			"iter %d: target CQ entry verified (len %zu, data ok, "
			"full %zu-byte buffer ok)\n", i, size, size);
	}

	/* Let the client finish, then make sure nothing extra lands. */
	ret = ft_sync();
	if (ret)
		return ret;

	return cq_data_drain_extra(rxcq, 300, "target");
}

static int cq_data_client_writedata(size_t size, int iters,
				    struct fi_rma_iov *remote)
{
	uint64_t before;
	void *default_desc = mr_desc;
	int i, ret;

	cq_data_fill_pattern(tx_buf, size);

	if (src_write_only) {
		ret = ft_reg_mr(fi, tx_buf, size, FI_WRITE, FT_MR_KEY + 1,
				opts.iface, opts.device, &src_mr, &src_desc);
		if (ret) {
			FT_PRINTERR("ft_reg_mr", ret);
			return ret;
		}
	}

	fprintf(stdout,
		"Posting %d %s with CQ data: 0x%" PRIx64 ", size %zu\n", iters,
		use_writemsg ? "writemsg" : "writedata", remote_cq_data, size);

	for (i = 0; i < iters; i++) {
		before = tx_cq_cntr;
		/* The post helpers use the global desc. */
		if (src_write_only)
			mr_desc = src_desc;
		if (use_writemsg)
			ret = ft_post_rma_writemsg(tx_buf, size, remote,
						   &tx_ctx, FI_REMOTE_CQ_DATA);
		else
			ret = ft_post_rma(FT_RMA_WRITEDATA, tx_buf, size,
					  remote, &tx_ctx);
		mr_desc = default_desc;
		if (ret)
			return ret;

		ret = ft_get_tx_comp(tx_seq);
		if (ret)
			return ret;

		if (tx_cq_cntr != before + 1) {
			FT_ERR("iter %d: expected exactly 1 TX completion, got %" PRIu64,
			       i, tx_cq_cntr - before);
			return -FI_EIO;
		}
	}

	/* No duplicate / error TX completions for the writes. */
	ret = cq_data_drain_extra(txcq, 100, "TX");
	if (ret)
		return ret;

	fprintf(stdout, "Done\n");
	return ft_sync();
}

static int cq_data_senddata(size_t size)
{
	struct fi_cq_data_entry comp = {0};
	uint64_t mask = cq_data_mask();
	int ret;

	if (opts.dst_addr) {
		fprintf(stdout, "Posting send with CQ data: 0x%" PRIx64 "\n",
			remote_cq_data);
		ret = ft_post_tx(ep, remote_fi_addr, size, remote_cq_data,
				 &tx_ctx);
		if (ret)
			return ret;

		ret = ft_get_tx_comp(tx_seq);
		fprintf(stdout, "Done\n");
		return ret;
	}

	fprintf(stdout, "Waiting for CQ data from client\n");
	ret = fi_cq_read(rxcq, &comp, 1);
	while (ret == 0 || ret == -FI_EAGAIN)
		ret = fi_cq_read(rxcq, &comp, 1);

	if (ret < 0) {
		if (ret == -FI_EAVAIL)
			return ft_cq_readerr(rxcq);
		FT_PRINTERR("fi_cq_read", ret);
		return ret;
	}

	if ((comp.flags & FI_REMOTE_CQ_DATA) &&
	    (comp.flags & ~FI_REMOTE_CQ_DATA) == (FI_MSG | FI_RECV)) {
		if ((comp.data & mask) != (remote_cq_data & mask)) {
			fprintf(stdout, "error, Expected data:0x%" PRIx64
				", Received data:0x%" PRIx64 "\n",
				remote_cq_data, comp.data);
			return -FI_EIO;
		}
		fprintf(stdout, "remote_cq_data: success\n");
		if (comp.len != size) {
			fprintf(stdout, "error, Expected len:%zu, Received len:%zu\n",
				size, comp.len);
			return -FI_EIO;
		}
		fprintf(stdout, "fi_cq_data_entry verification: success\n");
		return FI_SUCCESS;
	}

	fprintf(stdout, "error, incorrect CQ flags\n");
	return -FI_EBADFLAGS;
}

static int run_test(void)
{
	size_t size = opts.transfer_size;
	int iters = (opts.options & FT_OPT_ITER) ? opts.iterations : 1;
	struct fi_rma_iov remote;
	int ret;

	if (opts.cqdata_op == FT_CQDATA_WRITEDATA) {
		/* Target pre-fills with a sentinel before the keys (and so
		 * the ability to write) are exchanged. */
		if (!opts.dst_addr)
			cq_data_fill_sentinel(rx_buf, size);

		ret = ft_exchange_keys(&remote);
		if (ret)
			return ret;

		if (opts.dst_addr)
			return cq_data_client_writedata(size, iters, &remote);
		return cq_data_server_writedata(size, iters);
	}

	return cq_data_senddata(size);
}

static int run(void)
{
	int ret;

	if (hints->ep_attr->type == FI_EP_MSG)
		ret = ft_init_fabric_cm();
	else
		ret = ft_init_fabric();
	if (ret)
		return ret;

	ret = run_test();

	fi_shutdown(ep, 0);
	return ret;
}

int main(int argc, char **argv)
{
	int op, ret, cleanup_ret;
	int lopt_idx = 0;

	opts = INIT_OPTS;
	opts.options |= FT_OPT_SIZE | FT_OPT_ALIGN;
	/* cq_data does a single transfer per size; one window keeps the
	 * buffer allocation at ~transfer_size even for multi-GiB sizes. */
	opts.window_size = 1;
	opts.transfer_size = 1000;

	hints = fi_allocinfo();
	if (!hints)
		return EXIT_FAILURE;

	while ((op = getopt_long(argc, argv, "hUWLX" CS_OPTS INFO_OPTS API_OPTS,
				 long_opts, &lopt_idx)) != -1) {
		switch (op) {
		default:
			if (!ft_parse_long_opts(op, optarg))
				continue;
			ft_parseinfo(op, optarg, hints, &opts);
			ft_parsecsopts(op, optarg, &opts);
			ret = ft_parse_api_opts(op, optarg, hints, &opts);
			if (ret)
				return ret;
			break;
		case 'U':
			hints->tx_attr->op_flags |= FI_DELIVERY_COMPLETE;
			break;
		case 'W':
			use_writemsg = true;
			break;
		case 'L':
			src_write_only = true;
			break;
		case 'X':
			target_relaxed_ordering = true;
			break;
		case '?':
		case 'h':
			ft_csusage(argv[0],
				   "A client-server example that transfers CQ data.");
			FT_PRINT_OPTS_USAGE("-o <op>",
				"CQ data op: senddata|writedata (default: senddata)");
			FT_PRINT_OPTS_USAGE("-W",
				"writedata: use fi_writemsg(FI_REMOTE_CQ_DATA) instead of fi_writedata");
			FT_PRINT_OPTS_USAGE("-L",
				"writedata: register source MR with write access only (no read)");
			FT_PRINT_OPTS_USAGE("-X",
				"writedata: register target MR with FI_MR_RELAXED_ORDERING");
			ft_longopts_usage();
			return EXIT_FAILURE;
		}
	}

	if (optind < argc)
		opts.dst_addr = argv[optind];

	if ((use_writemsg || src_write_only || target_relaxed_ordering) &&
	    opts.cqdata_op != FT_CQDATA_WRITEDATA) {
		fprintf(stderr, "-W/-L/-X only apply to '-o writedata'\n");
		return EXIT_FAILURE;
	}

	if (opts.cqdata_op == FT_CQDATA_WRITEDATA) {
		/* Out-of-band sync keeps the drain step from consuming the
		 * target rx CQ, so stray per-segment completions are caught. */
		opts.options |= FT_OPT_OOB_SYNC;
		/* fi_mr_regattr() flag on the target's MRs, not an mr_mode bit */
		if (target_relaxed_ordering && !opts.dst_addr)
			ft_mr_reg_flags |= FI_MR_RELAXED_ORDERING;
	}

	hints->domain_attr->cq_data_size = 4;  /* required minimum */
	hints->mode |= FI_CONTEXT | FI_CONTEXT2 | FI_RX_CQ_DATA;

	hints->caps = FI_MSG;
	if (opts.cqdata_op == FT_CQDATA_WRITEDATA)
		hints->caps |= FI_RMA;

	hints->domain_attr->mr_mode = opts.mr_mode;
	hints->addr_format = opts.address_format;

	cq_attr.format = FI_CQ_FORMAT_DATA;

	ret = run();

	FT_CLOSE_FID(src_mr);
	cleanup_ret = ft_free_res();
	return ft_exit_code(ret ? ret : cleanup_ret);
}
