/* Stub seccomp BPF filter for loongarch64 system — allows all syscalls. */
#include <linux/seccomp.h>
#include <stddef.h>

const struct sock_filter loongarch64_system_filter[] = {
    BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
};
const size_t loongarch64_system_filter_size = 1;
