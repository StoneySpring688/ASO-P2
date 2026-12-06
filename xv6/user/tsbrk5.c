#include "types.h"
#include "user.h"

int i = 1;

void test1()
{
  char* a = sbrk (0);

  printf (1, "Debe fallar ahora:\n");
  *(a+1) = 1;  // Debe fallar
}

void test2()
{
  // Página de guarda:
  printf (1, "Si no fallo antes (mal), ahora tambien debe fallar:\n");
  char* a = (char*)((int)&i + 4095);
  printf (1, "%d\n", a);
  *a = 1;
}

void test3()
{
  // Acceder al núcleo
  printf (1, "Si no fallo antes (mal), ahora tambien debe fallar:\n");
  char* a = (char*)0x80000001;
  *(a+1) = 1;  // Debe fallar (si lo anterior no ha fallado)
}


int
main(int argc, char *argv[])
{
  int num = 0;
  if (argc > 1)
    num = atoi(argv[1]);

  switch (num)
  {
  case 1:
    printf (1, "Este programa primero intenta acceder mas alla de sz.\n");

    // Más allá de sz
    test1();
    break;

  case 2:
    // Guarda
    test2();
    break;

  case 3:
    // Núcleo
    test3();
    break;

  default:
    printf (1, "Este programa primero intenta acceder mas alla de sz.\n");

    // Más allá de sz
    test1();

    // Guarda
    test2();

    // Núcleo
    test3();
    break;
  }
  exit (0);
}
