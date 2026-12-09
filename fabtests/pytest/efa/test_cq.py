import pytest
from efa.efa_common import has_rdma

# this test must be run in serial mode because it will open the maximal number
# of cq that efa device can support
@pytest.mark.pr_ci
@pytest.mark.serial
@pytest.mark.fabric(params=["efa", "efa-direct"])
@pytest.mark.unit
def test_cq(cmdline_args, fabric):
    from common import UnitTest
    test = UnitTest(cmdline_args, f"fi_cq_test -f {fabric}")
    test.run()

@pytest.mark.pr_ci
@pytest.mark.functional
@pytest.mark.fabric(params=["efa", "efa-direct"])
@pytest.mark.parametrize("operation_type", ["senddata", "writedata"])
def test_cq_data(cmdline_args, operation_type, fabric):
    from common import ClientServerTest
    if fabric == "efa-direct" and operation_type == "writedata" and not has_rdma(cmdline_args, operation_type):
        pytest.skip("FI_RMA is not supported. Skip writedata test on efa-direct.")
    test = ClientServerTest(cmdline_args, f"fi_cq_data -e rdm -o " + operation_type, fabric=fabric)
    test.run()


# Large fi_writedata regression for the efa RDM protocol.
# A writedata payload above the 1 GiB per-segment cap is split into native RDMA
# writes; the target must still see exactly one completion with the full length
# and CQ data. These sizes straddle the 1 GiB (1073741824) cap and add a 2 GiB
# case. Heavy, so run serially with a longer timeout.
CQ_DATA_WRITE_SIZES = [1073741823, 1073741824, 1073741825, 2147483648]


@pytest.mark.serial
@pytest.mark.functional
@pytest.mark.fabric(params=["efa"])
@pytest.mark.parametrize("write_api", ["writedata", "writemsg"])
@pytest.mark.parametrize("message_size", CQ_DATA_WRITE_SIZES)
def test_cq_data_large_writedata(cmdline_args, message_size, write_api, fabric):
    from common import ClientServerTest
    command = "fi_cq_data -e rdm -o writedata"
    if write_api == "writemsg":
        command += " -W"
    timeout = max(600, cmdline_args.timeout)
    test = ClientServerTest(cmdline_args, command, message_size=message_size,
                            timeout=timeout, fabric=fabric)
    test.run()


# The two MR-registration variants of the writedata path, at the default size.
@pytest.mark.functional
@pytest.mark.fabric(params=["efa"])
@pytest.mark.parametrize("mr_variant", [("src_write_only", "-L"),
                                        ("target_relaxed", "-X")])
def test_cq_data_writedata_mr_variant(cmdline_args, mr_variant, fabric):
    from common import ClientServerTest
    _, flag = mr_variant
    command = f"fi_cq_data -e rdm -o writedata {flag}"
    test = ClientServerTest(cmdline_args, command, fabric=fabric)
    test.run()


# 2 GiB read / write / send-recv over existing benchmarks. Window 1 keeps the
# buffer at ~2 GiB; heavy, so serial with a longer timeout.
@pytest.mark.serial
@pytest.mark.functional
@pytest.mark.fabric(params=["efa"])
@pytest.mark.parametrize("rma_op", ["read", "write"])
def test_rma_2gib(cmdline_args, rma_op, fabric):
    from common import ClientServerTest
    timeout = max(600, cmdline_args.timeout)
    test = ClientServerTest(cmdline_args, f"fi_rma_bw -e rdm -o {rma_op} -W 1",
                            iteration_type=1, message_size=2147483648,
                            timeout=timeout, fabric=fabric)
    test.run()


@pytest.mark.serial
@pytest.mark.functional
@pytest.mark.fabric(params=["efa"])
def test_msg_2gib(cmdline_args, fabric):
    from common import ClientServerTest
    timeout = max(600, cmdline_args.timeout)
    test = ClientServerTest(cmdline_args, "fi_msg_bw -e rdm -W 1",
                            iteration_type=1, message_size=2147483648,
                            timeout=timeout, fabric=fabric)
    test.run()
