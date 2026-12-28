#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

int read_mem(pid_t pid, uint64_t va, void *buf, size_t n) {
    struct iovec local = { buf, n };
    struct iovec remote = { (void *)va, n };
    return process_vm_readv(pid, &local, 1, &remote, 1, 0);
}

int main(int argc, char **argv) {
    if (argc < 3) { printf("usage: %s <pid> <base_hex>\n", argv[0]); return 1; }
    pid_t pid = atoi(argv[1]);
    uint64_t base = strtoull(argv[2], NULL, 16);
    uint8_t buf[8];
    memset(buf, 0, 8);
    int ret = read_mem(pid, base, buf, 8);
    printf("ret=%d bytes=%02x %02x %02x %02x\n", ret, buf[0], buf[1], buf[2], buf[3]);
    return 0;
}
