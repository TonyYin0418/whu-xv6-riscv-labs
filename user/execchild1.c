#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  write(3, 0, 0);  // 触发内核的盘块读写测试。
  // 一直占用 CPU，用来验证定时器抢占和 kill。
  for(;;)
    ;
}
