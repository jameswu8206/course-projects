#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/list.h>
#include <linux/errno.h>
#include <linux/string.h>

struct tempbuf_entry {
    struct list_head list;
    char *data;
    size_t len;
};
//this list exists forever, no matter system call ends or not, even when it's empty
static LIST_HEAD(tempbuf_list);
enum tempbuf_mode {
    TEMPBUF_PRINT = 0,
    TEMPBUF_ADD = 1,
    TEMPBUF_REMOVE = 2,
};

SYSCALL_DEFINE3(tempbuf,
                int, mode,
                void __user *, data,
                size_t, size)
{
    if (!data || size == 0)
        return -EFAULT;

    switch (mode) {
    case TEMPBUF_ADD: {
		struct tempbuf_entry *entry;
		char *kdata;

		kdata = kmalloc(size + 1, GFP_KERNEL);
		if (!kdata)
			return -ENOMEM;

		if (copy_from_user(kdata, data, size)) {
			kfree(kdata);
			return -EFAULT;
		}

		kdata[size] = '\0';//string ends with this

		entry = kmalloc(sizeof(*entry), GFP_KERNEL);
		if (!entry) {
			kfree(kdata);
			return -ENOMEM;
		}

		entry->data = kdata;
		entry->len = size;

		list_add_tail(&entry->list, &tempbuf_list);

		pr_info("[tempbuf] Added: %s\n", entry->data);
		//no kfree like revstr since the item lives there
		return 0;
	}

    case TEMPBUF_REMOVE:{
		struct tempbuf_entry *entry, *tmp;
		char *kdata;

		kdata = kmalloc(size+1,GFP_KERNEL);
		//not enough memory
		if(!kdata){
			return -ENOMEM;
		}
		//error case in copy from user input, e.g. bad input
		if(copy_from_user(kdata,data,size)){
			kfree(kdata);
			return -EFAULT;
		}
		kdata[size] = '\0';
		//this act like a for loop
		//for each entry in the list, check if there is a match
		list_for_each_entry_safe(entry, tmp, &tempbuf_list, list) {
			if (entry->len == size &&
				memcmp(entry->data, kdata, size) == 0) {

				list_del(&entry->list);

				pr_info("[tempbuf] Removed: %s\n", entry->data);

				kfree(entry->data);
				kfree(entry);
				kfree(kdata);

				return 0;
			}
		}

		kfree(kdata);
		return -ENOENT;
	}
	//trasverse, concat all entry , copy to user, user buff
    case TEMPBUF_PRINT: {
		struct tempbuf_entry *entry;
		//last bit for \0
		char kbuf[513];
		size_t pos = 0;

		kbuf[0] = '\0';

		list_for_each_entry(entry, &tempbuf_list, list) {
			if (pos > 0)
				kbuf[pos++] = ' ';

			memcpy(kbuf + pos, entry->data, entry->len);
			pos += entry->len;
		}

		kbuf[pos] = '\0';

		pr_info("[tempbuf] %s\n", kbuf);

		if (size == 0)
			return -EFAULT;

		kbuf[min(pos, size - 1)] = '\0';

		if (copy_to_user(data, kbuf, min(pos, size - 1) + 1))
			return -EFAULT;

		return min(pos, size - 1);
	}

    default:
        return -EINVAL;
    }

    return 0;
}
