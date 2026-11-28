#include<linux/module.h>
#include<linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include<linux/uaccess.h>

#define BUFFER_SIZE 1024

static char device_buffer[BUFFER_SIZE];
static size_t data_size = 0;

MODULE_LICENSE("GPL");
MODULE_AUTHOR("--surya");
MODULE_DESCRIPTION("a char module to implement read and wtite");

static dev_t dev;
static struct cdev cdev;

int surya_open(struct inode *inode,struct file *file){
    printk(KERN_INFO "device opened succesfully\n");
    return 0;
}

static ssize_t surya_write(struct file *file, const char __user *buffer,
                            size_t count, loff_t *offset)
{
    size_t byte;
    if(*offset < 0 || *offset >= BUFFER_SIZE){
        printk(KERN_ERR "offset size exceeded!\n");
        return 0;
    }
    byte=min(count,BUFFER_SIZE - *offset);
    if(byte==0){
        return 0;
    }
    if (copy_from_user(device_buffer + *offset,
                       buffer, byte))
        return 0;
    *offset += byte;

    if(*offset> data_size){
        data_size =* offset;
    }
    printk(KERN_INFO "Written %zu bytes\n", byte);
    return byte;
}

static ssize_t surya_read(struct file *file, char __user *buffer,
                            size_t count, loff_t *offset)
{
    size_t byte;
    if(*offset < 0 || *offset >= data_size){
        printk(KERN_ERR "offset size exceeded!\n");
        return 0;
    }
    byte = min(count,data_size-*offset);
    if (copy_to_user(buffer,
                     device_buffer + *offset,
                     byte))
        return -EFAULT;
    *offset += byte;
    printk(KERN_INFO "Read %zu bytes\n", byte);
    return byte;
}
static int surya_release(struct inode *inode,
                         struct file *file)
{
    printk(KERN_INFO "Device closed\n");
    return 0;
}
static const struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = surya_open,
    .read    = surya_read,
    .write   = surya_write,
    .release = surya_release,
};                                        
static int __init init_begin(void){
    printk("module in kernal-entered\n");
    int result;
    result=alloc_chrdev_region(&dev,0,1,"surya_device");
    if(result<0){
        printk(KERN_ERR "device allocation failed\n");
        return result;
    }
    printk(KERN_INFO "MAJOR:%d  MINOR:%d\n",MAJOR(dev),MINOR(dev));
    cdev_init(&cdev,&fops);
    result = cdev_add(&cdev, dev, 1);
    if (result < 0) {
        printk(KERN_ERR "cdev registration failed\n");
        unregister_chrdev_region(dev, 1);
        return result;
    }
    printk("Surya device registered successfully\n");
    return 0;
}

static void __exit init_close(void){

    printk(KERN_INFO "exit from device\n");
    cdev_del(&cdev);
    unregister_chrdev_region(dev,1);   
    printk(KERN_INFO "allocation removed\n");

}
module_init(init_begin);
module_exit(init_close);
