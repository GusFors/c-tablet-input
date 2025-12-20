#ifndef DEVICE_H
#define DEVICE_H

#include "tablet_input.h"
#include <stdint.h>
#include <stdbool.h>

struct device_info {
  int16_t vendor;
  int16_t product;
  char hidraw_path[128];
};

#ifdef __cplusplus
extern "C" {
#endif

int create_absolute_uinput_device(const char *name, int x_max, int y_max);
int open_device_hidraw(const char *hidraw_path);
struct device_info detect_device_hidraw_path(bool verbose);

#ifdef __cplusplus
}
#endif

#endif
