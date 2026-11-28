#ifndef HW_MODULE_IOCTL_H
#define HW_MODULE_IOCTL_H

#include <linux/ioctl.h>

#define HW_IOC_MAGIC  'h'
#define HW_IOC_GET_OPEN_COUNT  _IOR(HW_IOC_MAGIC, 1, int)
#define HW_IOC_RESET_OPEN_COUNT _IO(HW_IOC_MAGIC, 2)

#endif
