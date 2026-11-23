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
    kinit();         // physical page allocator
    kvminit();       // create kernel page table
    kvminithart();   // turn on paging
    procinit();      // set up the first process's kernel stack address
    printf("cpu %d is booting!\n", cpuid());  // 开启分页后还能输出，说明页表没问题
    trapinit();      // trap vectors
    trapinithart();  // install kernel trap vector
    plicinit();      // set up interrupt controller
    plicinithart();  // ask PLIC for device interrupts
    // 启动屏障：CPU0 先发布共享初始化结果，其它 CPU 等待后再使用；
    // volatile 防止等待循环被优化，两侧内存屏障保证访问顺序。
    __sync_synchronize();
    started = 1;
    // 先放行其它 CPU，再进入不会返回的首进程。
    userinit();
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    kvminithart();   // turn on paging
    printf("cpu %d is booting!\n", cpuid());
    trapinithart();  // install kernel trap vector
    plicinithart();  // ask PLIC for device interrupts
  }

  intr_on();  // 初始化都做完了再开中断
  while(1)
    ;
}
