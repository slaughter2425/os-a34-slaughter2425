#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

void
showstats(void)
{
  struct vmstat st;

  if (vmstat(&st) < 0) {
    printf("vmstat failed\n");
    exit(1);
  }

  printf("sz: %lu\n", st.sz);
  printf("resident: %lu\n", st.resident);
  printf("lazy: %lu\n", st.lazy);
  printf("ptpages: %lu\n", st.ptpages);
  printf("freepages: %lu\n", st.freepages);
}

int
main(void)
{
  printf("Before allocation:\n");
  showstats();

  char *p = sbrklazy(3 * 4096);

  if (p == (char *)-1) {
    printf("sbrk failed\n");
    exit(1);
  }

  printf("\nAfter allocating three lazy pages:\n");
  showstats();

  p[0] = 'A';

  printf("\nAfter accessing one lazy page:\n");
  showstats();

  exit(0);
}