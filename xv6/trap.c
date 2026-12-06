/*
 * Alberto Zapata Mira, 54633511R, Ángel Luis Perales
 * Eva María López Medina, 21061273N, Germán Vicente Tomás
 */

#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "x86.h"
#include "traps.h"
#include "spinlock.h"

// Interrupt descriptor table (shared by all CPUs).
struct gatedesc idt[256];
extern uint vectors[];  // in vectors.S: array of 256 entry pointers
struct spinlock tickslock;
uint ticks;

// Page fault error code bits (x86) and exit trap mask
#define FEC_PR          0x1   // Page fault caused by protection violation
#define FEC_U           0x4   // Page fault occurred in user mode
#define FEC_RSVD        0x8   // Page fault caused by reserved bit violation
#define FEC_IF          0x10  // Page fault caused by instruction fetch
#define EXIT_TRAP_MASK  0x7f

// Handle a lazy-allocation page fault.
// Returns 0 if handled, -1 if the fault must follow the default trap path.
static int
handle_pgflt(struct trapframe *tf)
{
  struct proc *curproc = myproc();
  uint va = rcr2();
  char *mem;

  if(curproc == 0)
    return -1;
  // Must be a non-present page without reserved-bit errors
  if((tf->err & (FEC_PR | FEC_RSVD)) != 0)
    return -1;
  // In kernel mode, never resolve instruction fetches from user heap
  if((tf->err & FEC_U) == 0 && (tf->err & FEC_IF) != 0)
    return -1;
  // Address must be within the valid user address range (excluding page 0)
  if(va < PGSIZE || va >= curproc->sz)
    return -1;

  mem = kalloc();
  if(mem == 0){
    cprintf("lazy alloc out of memory\n");
    if((tf->cs & 3) == DPL_USER){
      curproc->killed = tf->trapno + 1;
      return 0;
    }
    return -1;
  }
  memset(mem, 0, PGSIZE);
  if(mappages(curproc->pgdir, (char*)PGROUNDDOWN(va), PGSIZE,
              V2P(mem), PTE_W|PTE_U) < 0){
    cprintf("lazy alloc mappages failed\n");
    kfree(mem);
    if((tf->cs & 3) == DPL_USER){
      curproc->killed = tf->trapno + 1;
      return 0;
    }
    return -1;
  }
  return 0;
}

void
tvinit(void)
{
  int i;

  for(i = 0; i < 256; i++)
    SETGATE(idt[i], 0, SEG_KCODE<<3, vectors[i], 0);
  SETGATE(idt[T_SYSCALL], 1, SEG_KCODE<<3, vectors[T_SYSCALL], DPL_USER); // gestión de interrupciones de llamadas al sistema, xv6-2:diapositiva_3

  initlock(&tickslock, "time");
}

void
idtinit(void)
{
  lidt(idt, sizeof(idt));
}

//PAGEBREAK: 41
void
trap(struct trapframe *tf)
{
  if(tf->trapno == T_SYSCALL){
    if(myproc()->killed)
      exit(myproc()->killed & EXIT_TRAP_MASK);
    myproc()->tf = tf;
    syscall();
    if(myproc()->killed)
      exit(myproc()->killed & EXIT_TRAP_MASK);
    return;
  }

  switch(tf->trapno){
  case T_IRQ0 + IRQ_TIMER:
    if(cpuid() == 0){
      acquire(&tickslock);
      ticks++;
      wakeup(&ticks);
      release(&tickslock);
    }
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE:
    ideintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_IDE+1:
    // Bochs generates spurious IDE1 interrupts.
    break;
  case T_IRQ0 + IRQ_KBD:
    kbdintr();
    lapiceoi();
    break;
  case T_IRQ0 + IRQ_COM1:
    uartintr();
    lapiceoi();
    break;
  case T_IRQ0 + 7:
  case T_IRQ0 + IRQ_SPURIOUS:
    cprintf("cpu%d: spurious interrupt at %x:%x\n",
            cpuid(), tf->cs, tf->eip);
    lapiceoi();
    break;
  case T_PGFLT:
    if(handle_pgflt(tf) == 0)
      break;
    // Fall through to default trap handling if not a valid lazy-alloc fault.

  //PAGEBREAK: 13
  default:
    if(myproc() == 0 || (tf->cs&3) == 0){
      // In kernel, it must be our mistake.
      cprintf("unexpected trap %d from cpu %d eip %x (cr2=0x%x)\n",
              tf->trapno, cpuid(), tf->eip, rcr2());
      panic("trap");
    }
    // In user space, assume process misbehaved.
    cprintf("pid %d %s: trap %d err %d on cpu %d "
            "eip 0x%x addr 0x%x--kill proc\n",
            myproc()->pid, myproc()->name, tf->trapno,
            tf->err, cpuid(), tf->eip, rcr2());
    myproc()->killed = tf->trapno + 1;
  }

  // Force process exit if it has been killed and is in user space.
  // (If it is still executing in the kernel, let it keep running
  // until it gets to the regular system call return.)
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit(myproc()->killed & EXIT_TRAP_MASK);

  // Force process to give up CPU on clock tick.
  // If interrupts were on while locks held, would need to check nlock.
  if(myproc() && myproc()->state == RUNNING &&
     tf->trapno == T_IRQ0+IRQ_TIMER)
    yield();

  // Check if the process has been killed since we yielded
  if(myproc() && myproc()->killed && (tf->cs&3) == DPL_USER)
    exit(myproc()->killed & EXIT_TRAP_MASK);
}
