#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/errno.h>

SYSCALL_DEFINE2(revstr, char __user *, str, size_t, n)
{
    char *kbuf;
    size_t i;
    char tmp;

    kbuf = kmalloc(n + 1, GFP_KERNEL);
    if (!kbuf)
        return -ENOMEM;

    if (copy_from_user(kbuf, str, n)) {
        kfree(kbuf);
        return -EFAULT;
    }

    kbuf[n] = '\0';

    pr_info("The origin string: %s\n", kbuf);

    for (i = 0; i < n / 2; i++) {
        tmp = kbuf[i];
        kbuf[i] = kbuf[n - 1 - i];
        kbuf[n - 1 - i] = tmp;
    }

    pr_info("The reversed string: %s\n", kbuf);

    if (copy_to_user(str, kbuf, n)) {
        kfree(kbuf);
        return -EFAULT;
    }

    kfree(kbuf);
    return 0;
}
