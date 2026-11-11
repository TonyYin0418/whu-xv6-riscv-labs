#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if(cpuid() == 0){
    uartinit();
    printfinit();
    printf("cpu %d is booting!\n", cpuid());
    // 启动屏障：CPU0 先发布共享初始化结果，其它 CPU 等待后再使用；
    // volatile 防止等待循环被优化，两侧内存屏障保证访问顺序。
    __sync_synchronize();
    started = 1;
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    printf("cpu %d is booting!\n", cpuid());
  }
  while(1)
    ;
}
