# Answers

## Exercises

1. Contributors:
a. Jonathan Rodriguez Gomez

2. Race-condition implementation:

FIXME
thread_runner function:

```
int thread_runner(void *data) {
  int cpu, i ;
    cpu = get_cpu();
    printk(KERN_ALERT "Loop reached!\n"
           "CPU: %d\n", cpu);
    put_cpu();

    for (i = 0; i < ITERS; ++i) ++shared_data;

    cpu = get_cpu();
    printk(KERN_ALERT "Loop terminated!\n"
           "CPU: %d\n", cpu);
    put_cpu();
  do {
    set_current_state(TASK_INTERRUPTIBLE);
    schedule();
  } while (!kthread_should_stop());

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
  int cpu, i;
    cpu = get_cpu();
    printk(KERN_ALERT "Loop reached! CPU: %d\n", cpu);
    put_cpu();

    for (i = 0; i < ITERS; ++i) atomic_add(1, &shared_data);

    cpu = get_cpu();
    printk(KERN_ALERT "Loop terminated! CPU: %d\n", cpu);
    put_cpu();

  do {
    set_current_state(TASK_INTERRUPTIBLE);
    schedule();
  } while (!kthread_should_stop());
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
[  217.735126] Loop reached! CPU: 0
[  217.735132] Loop reached! CPU: 2
[  217.735580] Loop reached! CPU: 1
[  217.742033] Loop reached! CPU: 3
[  218.013203] Loop terminated! CPU: 3
[  218.219218] Loop terminated! CPU: 2
[  218.224693] Loop terminated! CPU: 0
[  218.231234] Loop terminated! CPU: 1
```

Time Elapsed: 0.489201

```
[  232.767183] Loop reached! CPU: 0
[  232.767189] Loop reached! CPU: 2
[  232.767314] Loop reached! CPU: 1
[  232.768062] Loop reached! CPU: 3
[  233.080497] Loop terminated! CPU: 3
[  233.270097] Loop terminated! CPU: 1
[  233.271630] Loop terminated! CPU: 0
[  233.273695] Loop terminated! CPU: 2
```

Time Elapsed: 0.505633

```
[  235.233986] Loop reached! CPU: 0
[  235.233995] Loop reached! CPU: 2
[  235.235428] Loop reached! CPU: 1
[  235.243417] Loop reached! CPU: 3
[  235.524748] Loop terminated! CPU: 3
[  235.705173] Loop terminated! CPU: 0
[  235.715088] Loop terminated! CPU: 1
[  235.721089] Loop terminated! CPU: 2
```

Time Elapsed: 0.477672

## Optional

9.
thread_runner:
```
int thread_runner(void *data) {
  int cpu, i;
  cpu = get_cpu();
  printk(KERN_ALERT "Loop reached! CPU: %d\n", cpu);
  put_cpu();
  for (i = 0; i < ITERS; ++i) {
      mutex_lock(&mutex);
      shared_data += 1;
      mutex_unlock(&mutex);
  }

  cpu = get_cpu();
  printk(KERN_ALERT "Loop terminated! CPU: %d\n", cpu);
  put_cpu();

  do {
    set_current_state(TASK_INTERRUPTIBLE);
    schedule();
  } while (!kthread_should_stop());
  return 0;
}
```

mod_init
```
static int mod_init(void) {
  int cpu;
  mutex_lock(&mutex);
  shared_data = 0;
  mutex_unlock(&mutex);

  printk(KERN_ALERT "module initialized");

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    thread_task_arr[cpu] = NULL;
    thread_task_arr[cpu] =
        kthread_create(thread_runner, NULL, "thread_runner()");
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

mod_exit
```
static void mod_exit(void) {
  int cpu;

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    kthread_stop(thread_task_arr[cpu]);
  }

  mutex_lock(&mutex);
  printk(KERN_ALERT "shared_data=%d\n", shared_data);
  mutex_unlock(&mutex);
  printk(KERN_ALERT "monitor module is being unloaded\n");
}
```

10. Crude Timing of thread_runner:


```
[  579.405407] Loop reached! CPU: 1
[  579.405417] Loop reached! CPU: 0
[  579.417874] Loop reached! CPU: 2
[  579.423473] Loop reached! CPU: 3
[  580.446373] Loop terminated! CPU: 0
[  580.499906] Loop terminated! CPU: 1
[  581.239805] Loop terminated! CPU: 3
[  581.245122] Loop terminated! CPU: 2
```
Time Elapsed: 1.821649

```
[  585.620644] Loop reached! CPU: 0
[  585.620649] Loop reached! CPU: 1
[  585.620663] Loop reached! CPU: 3
[  585.620768] Loop reached! CPU: 2
[  587.409762] Loop terminated! CPU: 2
[  587.474239] Loop terminated! CPU: 3
[  587.487774] Loop terminated! CPU: 1
[  587.511755] Loop terminated! CPU: 0
```
Time Elapsed: 1.890987

```
[  592.360148] Loop reached! CPU: 1
[  592.360156] Loop reached! CPU: 3
[  592.361475] Loop reached! CPU: 2
[  592.364641] Loop reached! CPU: 0
[  593.317445] Loop terminated! CPU: 3
[  593.510187] Loop terminated! CPU: 1
[  594.136672] Loop terminated! CPU: 0
[  594.173957] Loop terminated! CPU: 2
```
Time Elapsed: 1.809316
