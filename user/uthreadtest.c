#include "kernel/types.h"
#include "user/user.h"

void thread_init(void);
int thread_create(void (*fn)(void *), void *arg);
void thread_yield(void);
int thread_join(int tid);
int thread_self(void);

void worker(void *arg)
{
  printf("Thread %d running\n", thread_self());
}

int main(void)
{
  thread_init();

  for (int i = 1; i <= 7; i++) {
    printf("Created thread: %d\n",
           thread_create(worker, 0));
  }

  printf("Extra thread: %d\n",
         thread_create(worker, 0));

  printf("Join self: %d\n", thread_join(0));
  printf("Join invalid: %d\n", thread_join(9));

  for (int i = 1; i <= 7; i++) {
    thread_join(i);
  }

  printf("Join removed thread: %d\n", thread_join(1));

  int tid = thread_create(worker, 0);
  printf("Reused thread ID: %d\n", tid);

  thread_join(tid);

  exit(0);
}