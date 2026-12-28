#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mm.h>
#include <linux/sched/mm.h>
#include <linux/slab.h>
#include <linux/version.h>

#define GYK_MAGIC 0x47
#define GYK_READ  _IOWR(GYK_MAGIC, 1, struct kread_req)

struct kread_req {
    pid_t pid;
    uint64_t va;
    void __user *out;
    size_t size;
};

static long gyk_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
    struct kread_req req;
    struct mm_struct *mm;
    void *kbuf;
    int ret = 0;

    if (cmd != GYK_READ) return -EINVAL;
    if (copy_from_user(&req, (void __user *)arg, sizeof(req))) return -EFAULT;
    if (req.size == 0 || req.size > 0x1000) return -EINVAL;

    mm = get_task_mm(pid_task(find_vpid(req.pid), PIDTYPE_PID));
    if (!mm) return -ESRCH;

    kbuf = kzalloc(req.size, GFP_KERNEL);
    if (!kbuf) { mmput(mm); return -ENOMEM; }

    ret = access_process_vm(mm, req.va, kbuf, req.size, FOLL_FORCE);
    if (ret != req.size) { kfree(kbuf); mmput(mm); return -EIO; }

    if (copy_to_user(req.out, kbuf, req.size)) ret = -EFAULT;
    else ret = 0;

    kfree(kbuf);
    mmput(mm);
    return ret;
}

static const struct file_operations gyk_fops = {
    .owner = THIS_MODULE,
    .unlocked_ioctl = gyk_ioctl,
};

static struct miscdevice gyk_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "gyk",
    .fops  = &gyk_fops,
    .mode  = 0666,
};

static int __init gyk_init(void)
{
    int ret = misc_register(&gyk_dev);
    if (ret) pr_err("gyk: misc_register failed %d\n", ret);
    return ret;
}

static void __exit gyk_exit(void)
{
    misc_deregister(&gyk_dev);
}

module_init(gyk_init);
module_exit(gyk_exit);
MODULE_LICENSE("GPL");
