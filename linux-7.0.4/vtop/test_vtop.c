#include <stdio.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <errno.h>

#define __vtop 600

int main() {
    int x = 17;
    unsigned long virtual_address = (unsigned long)&x;
    pid_t pid = getpid();

    printf("PID %d\n", pid);
    printf("Виртуальный адрес переменной x: 0x%lx\n", virtual_address);

    long physical_address = syscall(__vtop, pid, virtual_address);

    if (physical_address < 0) {
        perror("evtop");
        return 1;
    }

    printf("Физический адрес переменной x: 0x%lx\n", physical_address);

    return 0;
}
