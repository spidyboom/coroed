#include <assert.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include "coroed/api/task.h"

enum {
  LONG_TASKS = 8,       // Ровно по числу воркеров - все заняты
  SHORT_TASKS = 64,     // Много коротких задач
  LONG_STEPS = 100000,  // Очень длинные
  SHORT_STEPS = 3,      // Очень короткие
  WARMUP_STEPS = 500,   // Даём длинным занять воркеры
};

static atomic_int_least64_t clock_steps = 0;
static atomic_int_least64_t short_turnaround[SHORT_TASKS];
static int long_ids[LONG_TASKS];
static int short_ids[SHORT_TASKS];

TASK_DEFINE(long_task, int, id) {
  for (int64_t i = 0; i < LONG_STEPS; ++i) {
    atomic_fetch_add(&clock_steps, 1);
    YIELD;
  }
}

TASK_DEFINE(short_task, int, id) {
  int64_t start = atomic_load(&clock_steps);
  for (int64_t i = 0; i < SHORT_STEPS; ++i) {
    atomic_fetch_add(&clock_steps, 1);
    YIELD;
  }
  int64_t finish = atomic_load(&clock_steps);
  atomic_store(&short_turnaround[*id], finish - start);
}

TASK_DEFINE(feedback_root, void, ignored) {
  // Запускаем длинные задачи (все воркеры заняты)
  for (int i = 0; i < LONG_TASKS; ++i) {
    long_ids[i] = i;
    GO(long_task, &long_ids[i]);
  }

  // Длинные задачи занимают воркеры
  for (int64_t i = 0; i < WARMUP_STEPS; ++i) {
    atomic_fetch_add(&clock_steps, 1);
    YIELD;
  }

  // Запускаем короткие задачи (воркеры заняты длинными)
  for (int i = 0; i < SHORT_TASKS; ++i) {
    short_ids[i] = i;
    atomic_store(&short_turnaround[i], 0);
    GO(short_task, &short_ids[i]);
  }
}

void test_feedback_scheduler() {
  atomic_store(&clock_steps, 0);

  tasks_init();
  tasks_submit(feedback_root, NULL);
  tasks_start();
  tasks_wait();

  // Считаем средний turnaround коротких задач
  int64_t sum = 0;
  for (int i = 0; i < SHORT_TASKS; ++i) {
    int64_t turnaround = atomic_load(&short_turnaround[i]);
    assert(turnaround > 0 && "short task did not finish");
    sum += turnaround;
  }
  double avg_turnaround = (double)sum / SHORT_TASKS;

  printf("\n--- feedback scheduler test ---\n");
  printf("Config: %d long tasks (%d steps) occupy all workers\n",
         LONG_TASKS, LONG_STEPS);
  printf("Then %d short tasks (%d steps) arrive\n", SHORT_TASKS, SHORT_STEPS);
  printf("\nAverage turnaround of short tasks: %.2f steps\n", avg_turnaround);
  printf("Ideal (no waiting): %.2f steps\n", (double)SHORT_STEPS);
  printf("Slowdown: %.2fx\n", avg_turnaround / SHORT_STEPS);
  assert(avg_turnaround < 100 && "short tasks should execute quickly with feedback");

  tasks_destroy();
}
