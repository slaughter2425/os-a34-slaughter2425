#include "kernel/types.h"
#include "user/user.h"

#define MAX_THREADS 8
#define STACK_SIZE 8192

#define UNUSED   0
#define RUNNABLE 1
#define RUNNING  2
#define EXITED   3

struct context {
  uint64 ra;
  uint64 sp;
  uint64 s0;
  uint64 s1;
  uint64 s2;
  uint64 s3;
  uint64 s4;
  uint64 s5;
  uint64 s6;
  uint64 s7;
  uint64 s8;
  uint64 s9;
  uint64 s10;
  uint64 s11;
};

struct thread {
  struct context context;
  int state;
  void *stack;
  void (*fn)(void *);
  void *arg;
};

static struct thread threads[MAX_THREADS];
static int current_thread;

extern void thread_switch(struct context *old,
                          struct context *new);

void thread_init(void){
  memset(threads, 0, sizeof(threads));

  current_thread = 0;
  threads[0].state = RUNNING;
}

void thread_exit(void) __attribute__((noreturn));

static void thread_start(void){
  struct thread *t = &threads[current_thread];

  t->fn(t->arg);

  thread_exit();
}

int thread_create(void (*fn)(void *), void *arg){
  for (int i = 1; i < MAX_THREADS; i++) {

    if (threads[i].state == UNUSED) {
      struct thread *t = &threads[i];

      t->stack = malloc(STACK_SIZE);

      if (t->stack == 0)
        return -1;

      memset(&t->context, 0, sizeof(t->context));

      t->fn = fn;
      t->arg = arg;

      t->context.ra = (uint64)thread_start;
      t->context.sp =
        ((uint64)t->stack + STACK_SIZE) & ~15UL;

      t->state = RUNNABLE;

      return i;
    }
  }

  return -1;
}

void thread_yield(void){
  int old = current_thread;

  for (int i = 1; i < MAX_THREADS; i++) {
    int next = (old + i) % MAX_THREADS;

    if (threads[next].state == RUNNABLE) {

      threads[old].state = RUNNABLE;
      threads[next].state = RUNNING;

      current_thread = next;

      thread_switch(&threads[old].context,
                    &threads[next].context);

      return;
    }
  }
}

//This marks the current thread as finished and switches to the next runnable thread. If no runnable threads remain, the process exits.
void thread_exit(void){
  int old = current_thread;

  threads[old].state = EXITED;

  for (int i = 1; i < MAX_THREADS; i++) {
    int next = (old + i) % MAX_THREADS;

    if (threads[next].state == RUNNABLE) {
      threads[next].state = RUNNING;
      current_thread = next;

      thread_switch(&threads[old].context,
                    &threads[next].context);
    }
  }

  exit(0);
}


//This waits for the specified thread to finish, frees its stack, and makes its slot available for reuse.
int thread_join(int tid){
  if (tid < 0 || tid >= MAX_THREADS ||
      tid == current_thread ||
      threads[tid].state == UNUSED)
    return -1;

  while (threads[tid].state != EXITED) {
    thread_yield();

    if (threads[tid].state == UNUSED)
      return -1;
  }

  free(threads[tid].stack);
  threads[tid].stack = 0;
  threads[tid].state = UNUSED;

  return 0;
}

//This simply returns the ID of the currently running thread.
int thread_self(void){
  return current_thread;
}

struct mutex {
  int locked;
};

void mutex_lock(struct mutex *m){
  while (__sync_lock_test_and_set(&m->locked, 1)) {
    thread_yield();
  }
}

void mutex_unlock(struct mutex *m){
  __sync_lock_release(&m->locked);
}