#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "date.h"

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  int status;

  if(argint(0, &status) < 0)
    status = 0;
  exit((status & 0xff) << 8);
  return 0;  // not reached
}

int
sys_wait(void)
{
  int addr;
  int *status;

  if(argint(0, &addr) < 0)
    return -1;
  if(addr == 0)
    return wait(NULL);
  if(argptr(0, (void**)&status, sizeof(*status)) < 0)
    return -1;
  return wait(status);
}

int
sys_kill(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;
  return kill(pid);
}

int
sys_getpid(void)
{
  return myproc()->pid;
}

int
sys_sbrk(void)
{
  int addr;
  int n;
  struct proc *curproc = myproc();

  if(argint(0, &n) < 0)
    return -1;

  addr = curproc->sz;

  if(n < 0){ // si se busca liberar memoria
    if(growproc(n) < 0) // si falla la desasignacion
      return -1;
  }else{
    if (addr + n >= KERNBASE || addr + n < addr) // no se entre al espacio de la pila del kernel o no se desborde por debajo
      return -1;
    curproc->sz += n;
  }

  return addr;
}

int
sys_sleep(void)
{
  int n;
  uint ticks0;

  if(argint(0, &n) < 0)
    return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(myproc()->killed){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

// return how many clock tick interrupts have occurred
// since start.
int
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// ejercicios boletin

int
sys_date(void)
{
  struct rtcdate *d;

  // Extrae el primer argumento (índice 0) y verifica que 'sizeof(*d)' bytes
  // a partir de 'd' pertenecen a memoria válida de usuario.
  if(argptr(0, (void*)&d, sizeof(*d)) < 0)
    return -1;

  cmostime(d);
  return 0;
}

int
sys_getprio(void){
  int pid;

  if(argint(0, &pid) < 0)
    return -1;

  return getprio(pid);
}

int
sys_setprio(void){
  int pid;
  int proc_prio;

  if(argint(0, &pid) < 0 || argint(1, &proc_prio) < 0)
    return -1;
  
  return setprio(pid, (unsigned int)proc_prio);
}
