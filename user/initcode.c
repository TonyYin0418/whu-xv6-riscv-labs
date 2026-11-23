#include "kernel/types.h"

extern char *sbrk(int);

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

int
main(void)
{
  volatile char *heap = sbrk(0);
  int *p[10];

  // 跨页增长，再逐步收回，检查 sbrk 返回的旧堆顶和下界。
  if(sbrk(4097) != heap)
    goto done;
  heap[4096] = 42;
  if(sbrk(-1) != heap + 4097 || sbrk(1) != heap + 4096 || heap[4096] != 0)
    goto done;
  if(sbrk(-4097) != heap + 4097 || sbrk(-1) != (char*)-1 || sbrk(0) != heap)
    goto done;

  for(int i = 0; i < 10; i++){
    p[i] = malloc((i + 1) * 1000);
    if(p[i] == 0)
      goto done;
    p[i][0] = i;
  }
  free(p[0]);
  for(int i = 9; i >= 2; i--)
    free(p[i]);
  free(p[1]);
  sbrk(0);  // 全部堆测试完成后报告当前堆顶。

done:
  for(;;)
    ;
}
