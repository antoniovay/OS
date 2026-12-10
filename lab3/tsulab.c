#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/printk.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/timekeeping.h>
#include <linux/time.h>
#include <linux/math64.h>
#include <linux/version.h>

#define PROC_NAME "tsulab"

#define SESSION_YEAR  2027
#define SESSION_MONTH 1
#define SESSION_DAY   11
#define TOMSK_UTC_OFFSET (7 * 3600)

static struct proc_dir_entry *proc_file;

static ssize_t procfile_read(struct file *file, char __user *buffer, size_t buffer_length, loff_t *offset) {
    char message[160];
    time64_t now;
    time64_t target;
    s64 diff;
    s64 days;
    s32 rem;
    size_t length;

    if (*offset != 0)
        return 0;
    
    now = ktime_get_real_seconds();
    target = mktime64(SESSION_YEAR, SESSION_MONTH, SESSION_DAY, 0, 0, 0) - TOMSK_UTC_OFFSET;
    diff = target - now;

    if (diff <= 0) {
        scnprintf(message, sizeof(message), "The session has already started\n");
    }
    
    else {
        days = div_s64_rem(diff, 86400, &rem);
        scnprintf(message, sizeof(message),
                  "Seconds until the session: %lld (%lld d %d h %d m %d s)\n",
                  (long long)diff,
                  (long long)days,
                  rem / 3600,
                  (rem % 3600) / 60,
                  rem % 60);
    }

    length = min(strlen(message), buffer_length);
    if (copy_to_user(buffer, message, length))
        return -EFAULT;
    *offset += length;
    return length;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static const struct proc_ops proc_file_ops = {
    .proc_read = procfile_read,
};
#else
static const struct file_operations proc_file_ops = {
    .read = procfile_read,
};
#endif

static int __init tsulab_init(void) {
    proc_file = proc_create(PROC_NAME, 0444, NULL, &proc_file_ops);
    if (!proc_file) {
        pr_err("tsulab: cannot create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }
    pr_info("Welcome to the Tomsk State University\n");
    return 0;
}

static void __exit tsulab_exit(void) {
    proc_remove(proc_file);
    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antony");
MODULE_DESCRIPTION("TSU lab: /proc/tsulab shows seconds until the session");