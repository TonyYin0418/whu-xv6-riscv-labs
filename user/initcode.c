#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int pid, to_be_killed, status;

  to_be_killed = fork();
  if(to_be_killed == 0){
    char *argv[] = {"execchild1", 0};
    exec(argv[0], argv);
    printf("exec %s failed\n", argv[0]);
    exit(-1);
  }
  if(to_be_killed < 0)
    printf("fork: child 1 failed\n");

  // 子进程 2 重跑上一阶段的堆测试，通过退出状态报告结果。
  pid = fork();
  if(pid == 0){
    char *argv[] = {"execchild2", 0};
    exec(argv[0], argv);
    printf("exec %s failed\n", argv[0]);
    exit(-1);
  }
  if(pid < 0)
    printf("fork: child 2 failed\n");

  // 子进程 3 每隔 10 个 tick 醒来一次，最后终止忙循环的子进程。
  pid = fork();
  if(pid == 0){
    for(int i = 1; i <= 3; i++){
      if(sleep(10) < 0)
        exit(-1);
      printf("[pid: %d] sleep test - %ds. uptime: %d\n", getpid(), i, uptime());
    }
    exit(to_be_killed > 0 ? kill(to_be_killed) : -1);
  }
  if(pid < 0){
    printf("fork: child 3 failed\n");
    if(to_be_killed > 0)
      kill(to_be_killed);
  }

  // wait() 等待子进程退出并回收它，首进程自身保持运行。
  while((pid = wait(&status)) >= 0)
    printf("wait: pid %d, status %d\n", pid, status);

  for(;;)
    ;
}
