#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/workqueue.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/list.h>
#include <linux/delay.h>
#include <linux/random.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/timekeeping.h>
#include <linux/time.h>
#include <linux/version.h>

#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 6, 0)
#error "This module needs Linux 5.6 or newer"
#endif

#define PROC_NAME  "tsulab"
#define STAGE_MS   1000
#define WORKS_MIN  3
#define WORKS_MAX  5
#define STAGES_MIN 3
#define STAGES_MAX 6

#define SESSION_YEAR  2027
#define SESSION_MONTH 1
#define SESSION_DAY   11
#define TOMSK_UTC_OFFSET (7 * 3600)

enum lab_work_state {
    LAB_CREATED,
    LAB_QUEUED,
    LAB_RUNNING,
    LAB_DONE,
    LAB_CANCELLED
};

static const char *const state_names[] = {
    "created", "queued", "running", "done", "cancelled"
};

struct lab_work {
    struct work_struct work;
    struct list_head node;
    unsigned int id;
    unsigned int stages;
    unsigned int completed;
    enum lab_work_state state;
    bool cancel_requested;
};

static struct workqueue_struct *lab_wq;
static struct proc_dir_entry *proc_file;
static DEFINE_MUTEX(items_lock);
static LIST_HEAD(items);

static unsigned int lab_random(unsigned int range)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 18, 0)
    return get_random_u32() % range;
#else
    return prandom_u32() % range;
#endif
}

static void lab_work_handler(struct work_struct *work)
{
    struct lab_work *item = container_of(work, struct lab_work, work);
    unsigned int stage;

    mutex_lock(&items_lock);
    item->state = LAB_RUNNING;
    mutex_unlock(&items_lock);
    pr_info("tsulab: work %u started, %u stages\n", item->id, item->stages);

    for (stage = 0; stage < item->stages; ++stage) {
        if (READ_ONCE(item->cancel_requested)) {
            mutex_lock(&items_lock);
            item->state = LAB_CANCELLED;
            mutex_unlock(&items_lock);
            pr_info("tsulab: work %u cancelled after %u of %u stages\n",
                    item->id, stage, item->stages);
            return;
        }
        pr_info("tsulab: work %u: stage %u of %u\n",
                item->id, stage + 1, item->stages);
        msleep(STAGE_MS);
        mutex_lock(&items_lock);
        item->completed = stage + 1;
        mutex_unlock(&items_lock);
    }

    mutex_lock(&items_lock);
    item->state = LAB_DONE;
    mutex_unlock(&items_lock);
    pr_info("tsulab: work %u finished\n", item->id);
}

static int lab_show(struct seq_file *file, void *unused)
{
    struct lab_work *item;
    unsigned int counts[5] = { 0 };
    time64_t diff;

    diff = mktime64(SESSION_YEAR, SESSION_MONTH, SESSION_DAY, 0, 0, 0)
           - TOMSK_UTC_OFFSET - ktime_get_real_seconds();
    if (diff > 0)
        seq_printf(file, "Seconds until the session: %lld\n", (long long)diff);
    else
        seq_puts(file, "The session has already started\n");

    mutex_lock(&items_lock);
    list_for_each_entry(item, &items, node)
        counts[item->state]++;
    seq_printf(file, "created: %u\nqueued: %u\nrunning: %u\ndone: %u\ncancelled: %u\n",
               counts[LAB_CREATED], counts[LAB_QUEUED], counts[LAB_RUNNING],
               counts[LAB_DONE], counts[LAB_CANCELLED]);
    list_for_each_entry(item, &items, node)
        seq_printf(file, "work %u: %s, %u of %u stages\n",
                   item->id, state_names[item->state], item->completed, item->stages);
    mutex_unlock(&items_lock);
    return 0;
}

static int lab_open(struct inode *inode, struct file *file)
{
    return single_open(file, lab_show, NULL);
}

static const struct proc_ops lab_proc_ops = {
    .proc_open    = lab_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static void lab_shutdown(void)
{
    struct lab_work *item, *tmp;
    unsigned int done = 0, cancelled = 0;

    if (proc_file)
        proc_remove(proc_file);

    mutex_lock(&items_lock);
    list_for_each_entry(item, &items, node)
        WRITE_ONCE(item->cancel_requested, true);
    mutex_unlock(&items_lock);

    list_for_each_entry(item, &items, node) {
        if (cancel_work_sync(&item->work)) {
            mutex_lock(&items_lock);
            item->state = LAB_CANCELLED;
            mutex_unlock(&items_lock);
        }
    }

    list_for_each_entry_safe(item, tmp, &items, node) {
        if (item->state == LAB_DONE)
            done++;
        else
            cancelled++;
        list_del(&item->node);
        kfree(item);
    }

    if (lab_wq) {
        destroy_workqueue(lab_wq);
        lab_wq = NULL;
    }

    pr_info("tsulab: all works finished or cancelled: done=%u cancelled=%u\n", done, cancelled);
}

static int __init tsulab_init(void)
{
    unsigned int count, max_active, i;
    struct lab_work *item;
    int ret = -ENOMEM;

    count = WORKS_MIN + lab_random(WORKS_MAX - WORKS_MIN + 1);
    max_active = 2 + lab_random(2);

    lab_wq = alloc_workqueue("tsulab_wq", WQ_UNBOUND, max_active);
    if (!lab_wq) {
        pr_err("tsulab: cannot create workqueue\n");
        return -ENOMEM;
    }

    proc_file = proc_create(PROC_NAME, 0444, NULL, &lab_proc_ops);
    if (!proc_file) {
        pr_err("tsulab: cannot create /proc/%s\n", PROC_NAME);
        goto fail;
    }

    pr_info("Welcome to the Tomsk State University\n");
    pr_info("tsulab: queue created, max_active=%u, works=%u\n", max_active, count);

    for (i = 1; i <= count; i++) {
        item = kzalloc(sizeof(*item), GFP_KERNEL);
        if (!item)
            goto fail;
        item->id = i;
        item->stages = STAGES_MIN + lab_random(STAGES_MAX - STAGES_MIN + 1);
        item->state = LAB_CREATED;
        INIT_WORK(&item->work, lab_work_handler);
        mutex_lock(&items_lock);
        list_add_tail(&item->node, &items);
        item->state = LAB_QUEUED;
        mutex_unlock(&items_lock);
        if (!queue_work(lab_wq, &item->work)) {
            mutex_lock(&items_lock);
            item->state = LAB_CANCELLED;
            mutex_unlock(&items_lock);
            pr_err("tsulab: work %u was not queued\n", i);
            continue;
        }
        pr_info("tsulab: work %u queued, %u stages\n", item->id, item->stages);
    }

    return 0;
fail:
    lab_shutdown();
    return ret;
}

static void __exit tsulab_exit(void)
{
    lab_shutdown();
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anton");
MODULE_DESCRIPTION("TSU lab 4: long works in a private workqueue");