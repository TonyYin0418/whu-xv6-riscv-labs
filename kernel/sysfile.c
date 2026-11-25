#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "buf.h"

static int
blocktest(void)
{
  struct buf *b = bread(ROOTDEV, 1);
  struct superblock *sb = (struct superblock *)b->data;

  printf("Super Block info:\n");
  printf("\tmagic: %x\n", sb->magic);
  printf("\tsize: %d\n", sb->size);
  printf("\tnblocks: %d\n", sb->nblocks);
  printf("\tninodes: %d\n", sb->ninodes);
  printf("\tnlog: %d\n", sb->nlog);
  printf("\tlogstart: %d\n", sb->logstart);
  printf("\tinodestart: %d\n", sb->inodestart);
  printf("\tbmapstart: %d\n\n", sb->bmapstart);
  brelse(b);

  // 镜像生成时先分配根目录，再分配 README，因此首块固定为 47。
  b = bread(ROOTDEV, 47);
  char *c = (char *)b->data;
  c[BSIZE - 1] = '\0';
  printf("README (1KB):\n%s\n\n", c);

  for(int i = 0; i < BSIZE - 1; i++){
    if(c[i] == '\n' && c[i + 1] == '\n'){
      memset(c + i, 0, BSIZE - i);
      break;
    }
  }
  bwrite(b);
  brelse(b);

  b = bread(ROOTDEV, 47);
  printf("README (modified):\n%s\n\n", (char *)b->data);
  brelse(b);
  return 0;
}

uint64
sys_write(void)
{
  uint64 src;
  int fd, n;

  // 约定 3 为盘块测试入口，标准描述符仍直接连接控制台。
  argint(0, &fd);
  argaddr(1, &src);
  argint(2, &n);
  if(n < 0)
    return -1;
  if(fd < 3)
    return consolewrite(1, src, n);
  if(fd == 3)
    return blocktest();
  return 0;
}

uint64
sys_exec(void)
{
  char path[MAXPATH], *argv[MAXARG];
  int i, ret = -1;
  uint64 uargv, uarg;

  argaddr(1, &uargv);
  if(argstr(0, path, MAXPATH) < 0)
    return -1;
  memset(argv, 0, sizeof(argv));

  // exec 可能替换用户页表，先把参数字符串复制到内核页。
  for(i = 0; i < NELEM(argv); i++){
    if(fetchaddr(uargv + sizeof(uint64)*i, &uarg) < 0)
      break;
    if(uarg == 0){
      ret = exec(path, argv);
      break;
    }
    argv[i] = kalloc();
    if(argv[i] == 0 || fetchstr(uarg, argv[i], PGSIZE) < 0)
      break;
  }

  for(i = 0; i < NELEM(argv) && argv[i] != 0; i++)
    kfree(argv[i]);
  return ret;
}
