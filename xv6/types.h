#ifndef XV6_TYPES_H
#define XV6_TYPES_H

typedef unsigned int   uint;
typedef unsigned short ushort;
typedef unsigned char  uchar;
typedef uint pde_t;

#define MAXPRIO      10            // Número de prioridades (colas)
#define HIGHEST_PRIO 0             // Máxima prioridad
#define NORM_PRIO    5             // Prioridad normal
#define LOWEST_PRIO  (MAXPRIO-1)   // Mínima prioridad

#ifndef NULL
#define NULL 0
#endif

#endif
