/*
 * monitor_mod.c: This module interval parameters and prints out a log every
 * time said interval elapses. It also makes use of a single kernel thread
 * for the logging process.
 * AUTHORS:
 *  1. Arnav Sreenivasan <a.sreenivasan@wustl.edu>
 *  2. Jonathan Rodriguez Gomez <j.rodriguezgomez@wustl.edu>
 */

#include <linux/errno.h>
#include <linux/hrtimer.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/smp.h>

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

/* init function - logs that initialization happened, returns success */
static int monitor_init(void) {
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

/* exit function - logs that the module is being removed */
static void monitor_exit(void) {
  int cpu;

  for (cpu = 0; cpu < CPU_COUNT; ++cpu) {
    kthread_stop(thread_task_arr[cpu]);
  }

  printk(KERN_ALERT "monitor module is being unloaded\n");
}

module_init(monitor_init);
module_exit(monitor_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("CSE 4202 Team");
MODULE_DESCRIPTION("Studio 8");
