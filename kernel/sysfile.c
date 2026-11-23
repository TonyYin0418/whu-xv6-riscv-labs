#include "types.h"
#include "riscv.h"
#include "defs.h"

uint64
sys_write(void)
{
  uint64 src;
  int n;

  // 本阶段没有打开文件表，所有 write() 直接写向串口。
  argaddr(1, &src);
  argint(2, &n);
  if(n < 0)
    return -1;
  return consolewrite(1, src, n);
}
