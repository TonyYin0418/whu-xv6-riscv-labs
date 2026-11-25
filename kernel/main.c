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
    consoleinit();
    printfinit();
    kinit();         // physical page allocator
    kvminit();       // create kernel page table
    kvminithart();   // turn on paging
    procinit();      // process table
    printf("cpu %d is booting!\n", cpuid());  // 开启分页后还能输出，说明页表没问题
    trapinit();      // trap vectors
    trapinithart();  // install kernel trap vector
    plicinit();      // set up interrupt controller
    plicinithart();  // ask PLIC for device interrupts
    binit();         // buffer cache
    iinit();         // inode table
    virtio_disk_init(); // emulated hard disk
    userinit();      // first user process
    // 启动屏障：CPU0 先发布共享初始化结果，其它 CPU 等待后再使用；
    // volatile 防止等待循环被优化，两侧内存屏障保证访问顺序。
    __sync_synchronize();
    started = 1;
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    kvminithart();   // turn on paging
    printf("cpu %d is booting!\n", cpuid());
    trapinithart();  // install kernel trap vector
    plicinithart();  // ask PLIC for device interrupts
  }

  // 各 CPU 在自己的启动栈上进入调度器，由调度器开启中断。
  scheduler();
}
