#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/random.h>

#define NUM_JOBS 5
#define MAX_ACTIVE 2

struct lab_work {
    struct work_struct work;
    unsigned int id;
    unsigned int stages;
    unsigned int delay;
};

static struct workqueue_struct *queue;
static struct lab_work jobs[NUM_JOBS];

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *job;
    unsigned int stage;

    job = container_of(work, struct lab_work, work);

    for (stage = 1; stage <= job->stages; stage++) {
        pr_info("tsulab: job %u: stage %u/%u\n",
                job->id, stage, job->stages);

        msleep(job->delay);
    }

    pr_info("tsulab: job %u completed\n", job->id);
}

static int __init tsulab_init(void)
{
    unsigned int i;

    queue = alloc_workqueue("tsulab_queue",
                            WQ_UNBOUND, MAX_ACTIVE);

    if (!queue)
        return -ENOMEM;

    for (i = 0; i < NUM_JOBS; i++) {
        jobs[i].id = i + 1;
        jobs[i].stages = 3 + get_random_u32() % 4;
        jobs[i].delay = 1000 + get_random_u32() % 2001;

        INIT_WORK(&jobs[i].work, lab_work_handler);
        queue_work(queue, &jobs[i].work);
    }

    pr_info("tsulab: module loaded, %u jobs queued\n",
            NUM_JOBS);

    return 0;
}

static void __exit tsulab_exit(void)
{
    pr_info("tsulab: waiting for jobs to finish\n");

    flush_workqueue(queue);
    destroy_workqueue(queue);

    pr_info("tsulab: all %u jobs completed\n", NUM_JOBS);
    pr_info("tsulab: module unloaded\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Farzad Afzalli");
MODULE_DESCRIPTION("Long-running jobs using Linux workqueue");
MODULE_VERSION("1.0");
