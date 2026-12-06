#include "types.h"
#include "x86.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"

// Constantes para codificar el codigo de salida en los bits 8 al 15
#define EXIT_STATUS_MASK  0xff
#define EXIT_STATUS_SHIFT 8

int
sys_fork(void)
{
  return fork();
}

int
sys_exit(void)
{
  int status;

  // Extraer el codigo de salida; si falla, terminar con 0
  if(argint(0, &status) < 0)
    status = 0;
  // Desplazar el valor de salida a los bits 8 al 15
  exit((status & EXIT_STATUS_MASK) << EXIT_STATUS_SHIFT);
  return 0;  // not reached
}

int
sys_wait(void)
{
  int addr;
  int *status;

  // Si el argumento es NULL (0), no se valida con argptr y se ignora el estado
  if(argint(0, &addr) < 0)
    return -1;
  if(addr == 0)
    return wait(NULL);
  // Comprobar que el puntero de estado apunta a memoria válida de usuario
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
  uint addr;
  int n;
  struct proc *curproc = myproc();

  if(argint(0, &n) < 0)
    return -1;

  addr = curproc->sz;

  if(n < 0){
    if(addr + (uint)n > addr)
      return -1;
    if(growproc(n) < 0)
      return -1;
  } else {
    if(addr + (uint)n >= KERNBASE || addr + (uint)n < addr)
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
sys_getprio(void)
{
  int pid;

  if(argint(0, &pid) < 0)
    return -1;

  return getprio(pid);
}

int
sys_setprio(void)
{
  int pid;
  int proc_prio;

  if(argint(0, &pid) < 0 || argint(1, &proc_prio) < 0)
    return -1;

  return setprio(pid, (unsigned int)proc_prio);
}
