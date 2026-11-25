#include "kernel/types.h"
#include "user/user.h"

static int
heaptest(void)
{
  volatile char *heap = sbrk(0);
  int *p[10];

  // 跨页增长，再逐步收回，检查 sbrk 返回的旧堆顶和下界。
  if(sbrk(4097) != heap)
    return -1;
  heap[4096] = 42;
  if(sbrk(-1) != heap + 4097 || sbrk(1) != heap + 4096 || heap[4096] != 0)
    return -1;
  if(sbrk(-4097) != heap + 4097 || sbrk(-1) != (char*)-1 || sbrk(0) != heap)
    return -1;

  for(int i = 0; i < 10; i++){
    p[i] = malloc((i + 1) * 1000);
    if(p[i] == 0)
      return -1;
    p[i][0] = i;
  }
  free(p[0]);
  for(int i = 9; i >= 2; i--)
    free(p[i]);
  free(p[1]);
  return 0;
}

int
main(void)
{
  int result = heaptest();
  printf("[pid: %d] heap test %s\n", getpid(), result == 0 ? "passed" : "failed");
  exit(result);
}
