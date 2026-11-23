#include "types.h"
#include "riscv.h"
#include "defs.h"

// 逐字节从用户页表复制，由 UART 发送缓冲区负责异步输出。
int
consolewrite(int user_src, uint64 src, int n)
{
  int i;

  for(i = 0; i < n; i++){
    char c;
    if(either_copyin(&c, user_src, src+i, 1) == -1)
      break;
    uartputc(c);
  }

  return i;
}
