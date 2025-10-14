#include "kernel/param.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/syscall.h"
#include "kernel/memlayout.h"
#include "kernel/riscv.h"

#define BUF_SIZE 1024
#define CHILD_NUM 8

// ------------------- 工具函数 -------------------
uint64 now() {
    return uptime();  // 返回系统tick数
}

void print_divider(const char* name) {
    printf("\n================== %s ==================\n", name);
}

// ------------------- 基础系统调用测试 -------------------
void basic_test() {
    char buf[32];
    print_divider("Basic syscall test");
    uint64 start = now();

    write(1, "Hello xv6!\n", 11);
    read(0, buf, 10);
    getpid();
    printf("Basic syscall OK\n");

    uint64 end = now();
    printf("[basic_test] cost: %d ticks\n", (int)(end - start));
}

// ------------------- 高频系统调用测试 -------------------
void test_frequent_syscalls() {
    print_divider("Frequent syscall test");
    int iterations = 10000;
    uint64 start = now();

    for (int i = 0; i < iterations; i++) {
        write(1, "X", 1);
        getpid();
    }

    uint64 end = now();
    printf("[frequent_syscalls] %d iterations, cost: %d ticks\n",
           iterations, (int)(end - start));
}

// ------------------- 大文件写入测试 -------------------
void test_large_transfer() {
    printf("Large file write test\n");
    char buf[BUF_SIZE];
    int fd;

    for (int i = 0; i < BUF_SIZE; i++)
        buf[i] = 'A' + (i % 26);

    fd = open("testfile", O_CREATE | O_WRONLY);
    if (fd < 0) {
        printf("Create file failed\n");
        exit(1);
    }

    uint64 start = now();
    int iterations = 500;
    for (int i = 0; i < iterations; i++) {
        if (write(fd, buf, BUF_SIZE) != BUF_SIZE) {
            printf("Write failed at %d\n", i);
            break;
        }
    }

    uint64 end = now();
    close(fd);
    printf("[large_transfer] %d * %dB writes, cost: %d ticks\n",
           iterations, BUF_SIZE, (int)(end - start));
}

// ------------------- 多进程并发压力测试 -------------------
void worker(int id)
{
    char buf[200];
    for (int i = 0; i < sizeof(buf); i++)
        buf[i] = 'A' + (id % 26);

    char fname[16];
    fname[0] = 'w';
    fname[1] = '_';
    fname[2] = '0' + (id % 10);
    fname[3] = 0;  // null 结尾

    int fd = open(fname, O_CREATE | O_WRONLY);
    if (fd < 0) {
        printf("open %s failed\n", fname);
        exit(1);
    }

    for (int i = 0; i < 100; i++)
        write(fd, buf, sizeof(buf));

    close(fd);
    exit(0);
}



void test_multithread() {
    print_divider("Concurrent multi-process stress test");
    uint64 start = now();

    for (int i = 0; i < CHILD_NUM; i++) {
        if (fork() == 0) {
            worker(i);
        }
    }

    for (int i = 0; i < CHILD_NUM; i++)
        wait(0);

    uint64 end = now();
    printf("[multi-process] %d children finished, cost: %d ticks\n",
           CHILD_NUM, (int)(end - start));
}


// ------------------- 主函数 -------------------
int main(int argc, char *argv[]) {
    //basic_test();
    //test_frequent_syscalls();
    //test_large_transfer();
    test_multithread();

    printf("\nAll tests completed.\n");
    exit(0);
}

