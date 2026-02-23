# Answers

## Exercises

1. Contributors:
   a. Jonathan Rodriguez Gomez

2. Kernel threads:

thread_runner function:

```
#define CPU_COUNT 4

// thread values
static struct task_struct *thread_task_arr [CPU_COUNT];

int thread_runner(void *data) {
  int cpu;
  do {
    cpu = get_cpu();
    printk(KERN_ALERT "Loop reached!\n"
           "CPU: %d\n"
           "Number of Voluntary Context Switches: %ld\n"
           "Number of InVoluntary Context Switches: %ld\n",
           cpu,
           current->nvcsw,
           current->nivcsw);
    put_cpu();
    set_current_state(TASK_INTERRUPTIBLE);
    schedule();
  } while (!kthread_should_stop());

  printk(KERN_ALERT "Loop terminated, exiting thread!\n");
  return 0;
}
```

module_init:
```
static int init(void) {
  int cpu;

  printk(KERN_ALERT "module initialized");

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    thread_task_arr[cpu] = NULL;
    thread_task_arr[cpu] = kthread_create(thread_runner, NULL, "thread_runner()");
    if (IS_ERR(thread_task_arr[cpu])) {
        return PTR_ERR(thread_task_arr[cpu]);
    }

    kthread_bind(thread_task_arr[cpu], cpu);
  }

  // separate thread start from creation to prevent previous thread from no
  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    wake_up_process(thread_task_arr[cpu]);
  }

  return 0;
}
```

module_exit:
```
static void exit(void) {
  int cpu;

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    kthread_stop(thread_task_arr[cpu]);
  }

  printk(KERN_ALERT "monitor module is being unloaded\n");
}
```

3. Data race vs no data race explanation:
   a. If there's no data race each thread will access shared_data one at a time and will execute to completion while the other threads wait. This guarantees that each operation happens without interruption and that threads do not act on the same data non-atomically.
   b. If there's a data race, two threads might execute concurrently, perform the read operation on shared_data and both output shared_data+1, in which case the final result would be 1 less than it should be. This can happen multiple times drastically changing the result of the calculation.

