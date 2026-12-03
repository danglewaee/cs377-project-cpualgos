#include "kernel/types.h"
#include "kernel/pmetrics.h"
#include "user/user.h"
static void
wait_at_gate(char name, int ready_fd, int gate_fd)
{
  char token = 'r';
  if (write(ready_fd, &token, 1) != 1 ||
      read(gate_fd, &token, 1) != 1)
    exit(1);

  printf("%c resumed\n", name);
  exit(0);
}

static void
test_queue_order(void)
{
  int ready[2], gate_a[2], gate_b[2];

  if (pipe(ready) < 0 || pipe(gate_a) < 0 || pipe(gate_b) < 0)
    exit(1);

  int a = fork();
  if (a < 0)
    exit(1);
  if (a == 0)
    wait_at_gate('A', ready[1], gate_a[0]);

  int b = fork();
  if (b < 0)
    exit(1);
  if (b == 0)
    wait_at_gate('B', ready[1], gate_b[0]);

  char token;
  for (int i = 0; i < 2; i++) {
    if (read(ready[0], &token, 1) != 1)
      exit(1);
  }

  printf("Queue order test: waking B, then A\n");
  if (write(gate_b[1], &token, 1) != 1 ||
      write(gate_a[1], &token, 1) != 1)
    exit(1);

  int status;
  for (int i = 0; i < 2; i++) {
    if (wait(&status) < 0 || status != 0)
      exit(1);
  }
}
int
main(void)
{
  int a = fork();
  if (a < 0) {
    fprintf(2, "fork A failed\n");
    exit(1);
  }
  if (a == 0) {
    printf("A start\n");
    int start = uptime();
    while (uptime() - start < 3) {
    }
    printf("A end (3 timer ticks elapsed)\n");
    exit(0);
  }

  int b = fork();
  if (b < 0) {
    fprintf(2, "fork B failed\n");
    exit(1);
  }
  if (b == 0) {
    printf("B start\n");
    printf("B end\n");
    exit(0);
  }

  for (int i = 0; i < 2; i++) {
    int status;
    struct pmetrics m;
    if (waitmetrics(&status, &m) < 0) {
      fprintf(2, "waitmetrics failed\n");
      exit(1);
    }

    printf("%s pid=%d turnaround=%lu response=%lu waiting=%lu\n",
           m.pid == a ? "A" : "B", m.pid,
           m.turnaround, m.response, m.waiting);
    printf("  CPU time=%lu dispatches=%lu\n",
           m.run_time, m.dispatch_count);
  }

  test_queue_order();
  exit(0);
}