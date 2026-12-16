#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/timekeeping.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Farzad Afzalli");
MODULE_DESCRIPTION("TSU Laboratory Work 3");

static struct proc_dir_entry *proc_file;

static int tsulab_show(struct seq_file *m, void *v)
{
    seq_printf(m, "System uptime: %lld seconds\n",
               (long long)ktime_get_boottime_seconds());

    return 0;
}

static int __init tsulab_init(void)
{
    proc_file = proc_create_single("tsulab", 0444, NULL, tsulab_show);

    if (!proc_file)
        return -ENOMEM;

    pr_info("Welcome to the Tomsk State University\n");

    return 0;
}

static void __exit tsulab_exit(void)
{
    proc_remove(proc_file);

    pr_info("Tomsk State University forever!\n");
}

module_init(tsulab_init);
module_exit(tsulab_exit);
