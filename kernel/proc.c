#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"

struct cpu cpus[NCPU];

static struct proc proc;

extern char trampoline[]; // trampoline.S

void
procinit(void)
{
  proc.kstack = KSTACK(0);
}

// Must be called with interrupts disabled,
// to prevent race with process being moved
// to a different CPU.
int
cpuid()
{
  int id = r_tp();
  return id;
}

// Return this CPU's cpu struct.
// Interrupts must be disabled.
struct cpu*
mycpu(void)
{
  int id = cpuid();
  struct cpu *c = &cpus[id];
  return c;
}

// Return the current struct proc *, or zero if none.
struct proc*
myproc(void)
{
  push_off();
  struct cpu *c = mycpu();
  struct proc *p = c->proc;
  pop_off();
  return p;
}

// 本阶段只有首进程，分配失败时无法继续启动。
static struct proc*
allocproc(void)
{
  struct proc *p = &proc;

  p->pid = 1;
  if((p->trapframe = (struct trapframe *)kalloc()) == 0)
    panic("allocproc: trapframe");
  memset(p->trapframe, 0, PGSIZE);

  if((p->pagetable = proc_pagetable(p)) == 0)
    panic("allocproc: pagetable");

  // 首次 swtch 恢复这份 context 后：ra 决定从 usertrapret 继续执行，sp 是内核栈顶。
  memset(&p->context, 0, sizeof(p->context));
  p->context.ra = (uint64)usertrapret;
  p->context.sp = p->kstack + PGSIZE;

  return p;
}

// Create a user page table for a given process, with no user memory,
// but with trampoline and trapframe pages.
pagetable_t
proc_pagetable(struct proc *p)
{
  pagetable_t pagetable;

  // An empty page table.
  pagetable = uvmcreate();
  if(pagetable == 0)
    return 0;

  // map the trampoline code (for system call return)
  // at the highest user virtual address.
  // only the supervisor uses it, on the way
  // to/from user space, so not PTE_U.
  if(mappages(pagetable, TRAMPOLINE, PGSIZE,
              (uint64)trampoline, PTE_R | PTE_X) < 0){
    uvmfree(pagetable, 0);
    return 0;
  }

  // map the trapframe page just below the trampoline page, for
  // trampoline.S.
  if(mappages(pagetable, TRAPFRAME, PGSIZE,
              (uint64)(p->trapframe), PTE_R | PTE_W) < 0){
    uvmunmap(pagetable, TRAMPOLINE, 1, 0);
    uvmfree(pagetable, 0);
    return 0;
  }

  return pagetable;
}

// 任务书给出的首进程机器码：执行两次 12 号 ecall，然后原地循环。
uchar initcode[] = {
  0x13, 0x01, 0x01, 0xff, 0x23, 0x34, 0x11, 0x00,
  0x23, 0x30, 0x81, 0x00, 0x13, 0x04, 0x01, 0x01,
  0x13, 0x05, 0x40, 0x01, 0x97, 0x00, 0x00, 0x00,
  0xe7, 0x80, 0x80, 0x01, 0x13, 0x05, 0x40, 0x01,
  0x97, 0x00, 0x00, 0x00, 0xe7, 0x80, 0xc0, 0x00,
  0x6f, 0x00, 0x00, 0x00, 0x93, 0x08, 0xc0, 0x00,
  0x73, 0x00, 0x00, 0x00, 0x67, 0x80, 0x00, 0x00
};

// Set up first user process.
void
userinit(void)
{
  struct proc *p = allocproc();

  uvmfirst(p->pagetable, initcode, sizeof(initcode));

  // 第 0 页是程序，第 1、2 页是清零的全局数据，第 3 页是用户栈。
  p->sz = uvmalloc(p->pagetable, PGSIZE, 4 * PGSIZE, PTE_W);
  if(p->sz == 0)
    panic("userinit: uvmalloc");
  p->trapframe->epc = 0;
  p->trapframe->sp = p->sz;

  // CPU 0 直接切换到首进程的内核栈，再由 usertrapret() 进入 U 模式。
  struct cpu *c = mycpu();
  c->proc = p;
  swtch(&c->context, &p->context);
}
