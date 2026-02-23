# Answers

## Exercises

1. Contributors:
a. Jonathan Rodriguez Gomez

2. Race-condition implementation:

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

4. Testing race condition:

Attempt 1:
```
[  336.007584] shared_data=2279481
```

Attempt 2:
```
[  342.376397] shared_data=2063645
```

Attempt 3:
```
[  353.606631] shared_data=2059566
```

5. Race-free implemementation:

thread_runner function:
```
int thread_runner(void *data) {
  int cpu, i ;
  do {
    cpu = get_cpu();

    printk(KERN_ALERT "Loop reached!\n"
           "CPU: %d\n", cpu);
    put_cpu();

    for (i = 0; i < ITERS; ++i) atomic_add(1, &shared_data);

    set_current_state(TASK_INTERRUPTIBLE);
    schedule();
  } while (!kthread_should_stop());

  printk(KERN_ALERT "Loop terminated, exiting thread!\n");
  return 0;
}
```

module_init:
```
static int mod_init(void) {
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
static void mod_exit(void) {
  int cpu;

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    kthread_stop(thread_task_arr[cpu]);
  }

  printk(KERN_ALERT "shared_data=%d\n", shared_data);
  printk(KERN_ALERT "monitor module is being unloaded\n");
}
```

6. Evidence of memory-safety:

Attempt 1:
```
[  150.365378] shared_data=4000000
```
Attempt 2:
```
[  160.563672] shared_data=4000000
```
Attempt 3:
```
[  166.975078] shared_data=4000000
```

7. Crude timestamp measurements.

```
[  788.380514] Loop reached! CPU: 0
[  788.380524] Loop reached! CPU: 1
[  788.384923] Loop reached! CPU: 3
[  788.386482] Loop reached! CPU: 2

[...]


[  790.020686] Loop terminated! CPU: 0
[  790.020831] Loop terminated! CPU: 1
[  790.020935] Loop terminated! CPU: 2
[  790.021034] Loop terminated! CPU: 3
```

## Optional
