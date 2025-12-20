#include "device.h"
#include <fcntl.h>
#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <linux/uinput.h>
#include <linux/hidraw.h>

int create_absolute_uinput_device(const char *name, int x_max, int y_max) {
  int fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);

  if (fd < 0) {
    perror("uinput open err");
    exit(EXIT_FAILURE);
  }

  ioctl(fd, UI_SET_PROPBIT, INPUT_PROP_DIRECT);
  ioctl(fd, UI_SET_PROPBIT, INPUT_PROP_POINTER);

  ioctl(fd, UI_SET_EVBIT, EV_KEY);
  ioctl(fd, UI_SET_KEYBIT, BTN_LEFT);
  ioctl(fd, UI_SET_KEYBIT, BTN_MIDDLE); // prevent left+right middle click
  ioctl(fd, UI_SET_KEYBIT, BTN_RIGHT);
  ioctl(fd, UI_SET_EVBIT, EV_ABS);

  struct uinput_setup utablet_setup;
  memset(&utablet_setup, 0, sizeof(utablet_setup));
  snprintf(utablet_setup.name, UINPUT_MAX_NAME_SIZE, "%s", name);

  utablet_setup.id.bustype = BUS_USB;
  utablet_setup.id.version = 0;
  utablet_setup.id.vendor = 0x0;
  utablet_setup.id.product = 0x0;
  ioctl(fd, UI_DEV_SETUP, &utablet_setup);

  struct uinput_abs_setup abs_xprops;
  memset(&abs_xprops, 0, sizeof(abs_xprops));

  abs_xprops.code = ABS_X;
  abs_xprops.absinfo.minimum = 0;
  abs_xprops.absinfo.maximum = x_max;
  ioctl(fd, UI_ABS_SETUP, &abs_xprops);

  struct uinput_abs_setup abs_yprops;
  memset(&abs_yprops, 0, sizeof(abs_yprops));

  abs_yprops.code = ABS_Y;
  abs_yprops.absinfo.minimum = 0;
  abs_yprops.absinfo.maximum = y_max;
  ioctl(fd, UI_ABS_SETUP, &abs_yprops);

  ioctl(fd, UI_DEV_CREATE);
  printf("created uinput device: %s\n", name);

  return fd;
}

int open_device_hidraw(const char *hidraw_path) {
  char tabletbuf_path[64];
  strlcpy(tabletbuf_path, hidraw_path, 64);

  int fdn = open(tabletbuf_path, O_RDONLY | O_SYNC);

  if (fdn < 0) {
    printf("Unable to open device with path %s:", tabletbuf_path);
    perror("\nread err");
    exit(EXIT_FAILURE);
  }

  printf("open and reading reports from: %s\n", tabletbuf_path);

  return fdn;
}

struct device_info detect_device_hidraw_path(bool verbose) {
  DIR *hidraw_dir;
  struct dirent *hid_entry;
  struct device_info tablet;
  memset(&tablet, 0, sizeof(tablet));

  hidraw_dir = opendir("/sys/class/hidraw");

  if (hidraw_dir == NULL) {
    printf("error opening dir\n");
    exit(EXIT_FAILURE);
  }

  int found_device = 0;
  int first_input = 0;

  while ((hid_entry = readdir(hidraw_dir)) != NULL) {
    if (hid_entry->d_type == DT_LNK) {

      if (verbose)
        printf("dir: %s\n", hid_entry->d_name);

      char catpath[256] = "/sys/class/hidraw/";
      strlcat(catpath, hid_entry->d_name, 256);
      strlcat(catpath, "/device/uevent", 256);

      FILE *uevent_file;
      uevent_file = fopen(catpath, "r");

      char line[128] = "";
      long vendor = 0;
      long product = 0;
      int inputnum = -1;

      while ((fgets(line, 128, uevent_file)) != NULL) {
        char *key = strtok(line, "=");
        char *value = strtok(NULL, "=");

        if (verbose)
          printf("key:%s, value:%s", key, value);

        if (key == NULL || value == NULL)
          continue;

        if (strcmp(key, "HID_PHYS") == 0) {
          inputnum = value[strlen(value) - 2] - '0';

          if (inputnum == 0 && (vendor == 1386 || vendor == 1329)) {
            first_input = 1;
            printf("\nfirst input match\n");
            break;
          }
        }

        if (strcmp(key, "HID_ID") == 0) {
          char *valueid_split;
          valueid_split = strtok(value, ":");

          while (valueid_split != NULL) {
            long conv = strtol(valueid_split, NULL, 16);

            if ((conv == 1386 || conv == 1329)) {
              vendor = conv;
              valueid_split = strtok(NULL, ":");
              product = strtol(valueid_split, NULL, 16);
              found_device = 1;
            }

            valueid_split = strtok(NULL, ":");
          }

          if ((vendor == 1386 || vendor == 1329)) {
            printf("vendor: %ld, product: %ld, path: %s ", vendor, product, hid_entry->d_name);
            tablet.vendor = (int16_t)vendor;
            tablet.product = (int16_t)product;

            char path[128] = "/dev/";
            strlcat(path, hid_entry->d_name, 128);
            strlcpy(tablet.hidraw_path, path, 128);
          }
        }
      }
      fclose(uevent_file);
    }

    if (found_device && first_input == 1)
      break;
  }

  closedir(hidraw_dir);

  if (tablet.product == 0) {
    printf("failed to find tablet hidraw\n");
    exit(EXIT_FAILURE);
  }

  return tablet;
}
