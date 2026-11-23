#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64
sys_sbrk(void)
{
  struct proc *p = myproc();
  uint64 addr = p->sz;  // 保存旧堆顶；sbrk 成功时返回它。
  int n;

  argint(0, &n);
  if(growproc(n) < 0){
    printf("sbrk(%d): 0x%lx -> -1\n", n, addr);
    return -1;
  }

  // 首进程还没有 write()，由内核展示堆边界的变化。
  printf("sbrk(%d): 0x%lx -> 0x%lx\n", n, addr, p->sz);
  return addr;
}
