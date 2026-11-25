#include <stdarg.h>

#include "kernel/types.h"

extern int fork(void);
extern void exit(int) __attribute__((noreturn));
extern int wait(int *);
extern int kill(int);
extern int getpid(void);
extern char *sbrk(int);
extern int sleep(int);
extern int uptime(void);
extern int write(int, const void *, int);

// Memory allocator by Kernighan and Ritchie,
// The C programming Language, 2nd ed.  Section 8.7.

typedef long Align;

union header {
  struct {
    union header *ptr;
    uint size;
  } s;
  Align x;
};

typedef union header Header;

static Header base;
static Header *freep;

void
free(void *ap)
{
  Header *bp, *p;

  bp = (Header*)ap - 1;
  for(p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr)
    if(p >= p->s.ptr && (bp > p || bp < p->s.ptr))
      break;
  if(bp + bp->s.size == p->s.ptr){
    bp->s.size += p->s.ptr->s.size;
    bp->s.ptr = p->s.ptr->s.ptr;
  } else
    bp->s.ptr = p->s.ptr;
  if(p + p->s.size == bp){
    p->s.size += bp->s.size;
    p->s.ptr = bp->s.ptr;
  } else
    p->s.ptr = bp;
  freep = p;
}

static Header*
add_heaptop(uint nu)
{
  char *p;
  Header *hp;

  // 向内核批量申请，再把新区域合并到空闲链表中。
  if(nu < 4096)
    nu = 4096;
  p = sbrk(nu * sizeof(Header));
  if(p == (char*)-1)
    return 0;
  hp = (Header*)p;
  hp->s.size = nu;
  free((void*)(hp + 1));
  return freep;
}

void*
malloc(uint nbytes)
{
  Header *p, *prevp;
  uint nunits;

  nunits = (nbytes + sizeof(Header) - 1)/sizeof(Header) + 1;
  if((prevp = freep) == 0){
    base.s.ptr = freep = prevp = &base;
    base.s.size = 0;
  }
  for(p = prevp->s.ptr; ; prevp = p, p = p->s.ptr){
    if(p->s.size >= nunits){
      if(p->s.size == nunits)
        prevp->s.ptr = p->s.ptr;
      else {
        p->s.size -= nunits;
        p += p->s.size;
        p->s.size = nunits;
      }
      freep = prevp;
      return (void*)(p + 1);
    }
    if(p == freep)
      if((p = add_heaptop(nunits)) == 0)
        return 0;
  }
}

static const char digits[] = "0123456789ABCDEF";

static void
putc(int fd, char c)
{
  write(fd, &c, 1);
}

static void
printint(int fd, long long xx, int base, int sgn)
{
  char buf[20];
  int i, neg;
  uint x;

  neg = 0;
  if(sgn && xx < 0){
    neg = 1;
    x = -xx;
  } else {
    x = xx;
  }

  i = 0;
  do{
    buf[i++] = digits[x % base];
  }while((x /= base) != 0);
  if(neg)
    buf[i++] = '-';

  while(--i >= 0)
    putc(fd, buf[i]);
}

static void
printptr(int fd, uint64 x) {
  int i;
  putc(fd, '0');
  putc(fd, 'x');
  for (i = 0; i < (sizeof(uint64) * 2); i++, x <<= 4)
    putc(fd, digits[x >> (sizeof(uint64) * 8 - 4)]);
}

// Print to the given fd. Only understands %d, %x, %p, %s.
static void
vprintf(int fd, const char *fmt, va_list ap)
{
  char *s;
  int c0, c1, c2, i, state;

  state = 0;
  for(i = 0; fmt[i]; i++){
    c0 = fmt[i] & 0xff;
    if(state == 0){
      if(c0 == '%'){
        state = '%';
      } else {
        putc(fd, c0);
      }
    } else if(state == '%'){
      c1 = c2 = 0;
      if(c0) c1 = fmt[i+1] & 0xff;
      if(c1) c2 = fmt[i+2] & 0xff;
      if(c0 == 'd'){
        printint(fd, va_arg(ap, int), 10, 1);
      } else if(c0 == 'l' && c1 == 'd'){
        printint(fd, va_arg(ap, uint64), 10, 1);
        i += 1;
      } else if(c0 == 'l' && c1 == 'l' && c2 == 'd'){
        printint(fd, va_arg(ap, uint64), 10, 1);
        i += 2;
      } else if(c0 == 'u'){
        printint(fd, va_arg(ap, int), 10, 0);
      } else if(c0 == 'l' && c1 == 'u'){
        printint(fd, va_arg(ap, uint64), 10, 0);
        i += 1;
      } else if(c0 == 'l' && c1 == 'l' && c2 == 'u'){
        printint(fd, va_arg(ap, uint64), 10, 0);
        i += 2;
      } else if(c0 == 'x'){
        printint(fd, va_arg(ap, int), 16, 0);
      } else if(c0 == 'l' && c1 == 'x'){
        printint(fd, va_arg(ap, uint64), 16, 0);
        i += 1;
      } else if(c0 == 'l' && c1 == 'l' && c2 == 'x'){
        printint(fd, va_arg(ap, uint64), 16, 0);
        i += 2;
      } else if(c0 == 'p'){
        printptr(fd, va_arg(ap, uint64));
      } else if(c0 == 's'){
        if((s = va_arg(ap, char*)) == 0)
          s = "(null)";
        for(; *s; s++)
          putc(fd, *s);
      } else if(c0 == '%'){
        putc(fd, '%');
      } else {
        // Unknown % sequence.  Print it to draw attention.
        putc(fd, '%');
        putc(fd, c0);
      }
      state = 0;
    }
  }
}

static void
printf(const char *fmt, ...)
{
  va_list ap;

  va_start(ap, fmt);
  vprintf(1, fmt, ap);
  va_end(ap);
}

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
  int pid, to_be_killed, status;

  // 子进程 1 一直占用 CPU，用来验证定时器抢占和 kill。
  to_be_killed = fork();
  if(to_be_killed == 0){
    write(3, 0, 0);  // 触发内核的盘块读写测试。
    for(;;)
      ;
  }
  if(to_be_killed < 0)
    printf("fork: child 1 failed\n");

  // 子进程 2 重跑上一阶段的堆测试，通过退出状态报告结果。
  pid = fork();
  if(pid == 0){
    int result = heaptest();
    printf("[pid: %d] heap test %s\n", getpid(), result == 0 ? "passed" : "failed");
    exit(result);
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
