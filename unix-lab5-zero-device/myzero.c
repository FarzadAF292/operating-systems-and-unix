#include <linux/module.h>
#include <linux/init.h>
#include <linux/blkdev.h>
#include <linux/bio.h>
#include <linux/highmem.h>

#define DEVICE_NAME "myzero"
#define DEVICE_SIZE (64 * 1024 * 1024)

static int major;
static struct gendisk *zero_disk;

static void myzero_submit_bio(struct bio *bio)
{
    struct bio_vec bvec;
    struct bvec_iter iter;
    void *buffer;

    if (bio_op(bio) != REQ_OP_READ) {
        bio_io_error(bio);
        return;
    }

    bio_for_each_segment(bvec, bio, iter) {
        buffer = kmap_local_page(bvec.bv_page);

        memset(buffer + bvec.bv_offset, 0, bvec.bv_len);

        kunmap_local(buffer);
    }

    bio_endio(bio);
}

static const struct block_device_operations myzero_ops = {
    .owner = THIS_MODULE,
    .submit_bio = myzero_submit_bio,
};

static int __init myzero_init(void)
{
    int ret;

    struct queue_limits limits = {
        .logical_block_size = SECTOR_SIZE,
        .physical_block_size = SECTOR_SIZE,
        .features = BLK_FEAT_SYNCHRONOUS,
    };

    major = register_blkdev(0, DEVICE_NAME);

    if (major < 0)
        return major;

    zero_disk = blk_alloc_disk(&limits, NUMA_NO_NODE);

    if (IS_ERR(zero_disk)) {
        ret = PTR_ERR(zero_disk);
        unregister_blkdev(major, DEVICE_NAME);
        return ret;
    }

    zero_disk->major = major;
    zero_disk->first_minor = 0;
    zero_disk->minors = 1;
    zero_disk->fops = &myzero_ops;
    zero_disk->flags |= GENHD_FL_NO_PART;

    strscpy(zero_disk->disk_name, DEVICE_NAME,
            DISK_NAME_LEN);

    set_capacity(zero_disk, DEVICE_SIZE / SECTOR_SIZE);
    set_disk_ro(zero_disk, true);

    ret = add_disk(zero_disk);

    if (ret) {
        put_disk(zero_disk);
        unregister_blkdev(major, DEVICE_NAME);
        return ret;
    }

    pr_info("myzero: device loaded, major=%d\n", major);

    return 0;
}

static void __exit myzero_exit(void)
{
    del_gendisk(zero_disk);
    put_disk(zero_disk);
    unregister_blkdev(major, DEVICE_NAME);

    pr_info("myzero: device unloaded\n");
}

module_init(myzero_init);
module_exit(myzero_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Farzad Afzalli");
MODULE_DESCRIPTION("Read-only zero block device");
MODULE_VERSION("1.0");
