#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <linux/input.h>
#include <linux/input-event-codes.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <linux/hidraw.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <stdbool.h>
#include "display.h"
#include "tablet_input.h"
#include "device.h"

int btn_state = 0b00000000;
int last_btn_state = 0b11010000;

#define PEN_BUTTON0 0b00000001
#define PEN_BUTTON1 0b00000010
#define PEN_BUTTON2 0b00000100
#define EVENT_SIZE 24 // sizeof(struct input_event)

size_t create_input(uint16_t ev_type, uint16_t ev_code, int ev_value, struct input_event *ev_ptr) {
  ev_ptr->type = ev_type, ev_ptr->code = ev_code, ev_ptr->value = ev_value, ev_ptr->time.tv_sec = 0, ev_ptr->time.tv_usec = 0;
  return EVENT_SIZE;
}

void tabletbtn_input_event(int tablet_fd, int x, int y, int btn) {
  size_t num_bytes = 0; // bytes to write to fd
  struct input_event position_events[5];
  memset(&position_events, 0, sizeof(position_events));

  struct input_event sync_event;
  memset(&sync_event, 0, sizeof(sync_event));

  sync_event.type = EV_SYN;
  sync_event.value = 0;
  sync_event.code = SYN_REPORT;

  num_bytes += create_input(EV_KEY, BTN_TOOL_PEN, 1, &position_events[0]);
  num_bytes += create_input(EV_ABS, ABS_X, x, &position_events[1]);
  num_bytes += create_input(EV_ABS, ABS_Y, y, &position_events[2]);

  if (btn != last_btn_state) {
    if (((btn ^ last_btn_state) & PEN_BUTTON0)) {
      num_bytes += create_input(EV_KEY, BTN_LEFT, btn & PEN_BUTTON0, &position_events[num_bytes / EVENT_SIZE]);
    }

    if (((btn ^ last_btn_state) & PEN_BUTTON1)) {
      num_bytes += create_input(EV_KEY, BTN_RIGHT, (btn & PEN_BUTTON1) >> 1, &position_events[num_bytes / EVENT_SIZE]);
    }

    if (((btn ^ last_btn_state) & PEN_BUTTON2)) {
      num_bytes += create_input(EV_KEY, BTN_RIGHT, (btn & PEN_BUTTON2) >> 2, &position_events[num_bytes / EVENT_SIZE]);
    }

    DEBUG_PRINT("btn_state changed:%08b, changed buttons:%08b\n", btn, btn ^ last_btn_state);
    DEBUG_PRINT("btn_state: %08b\n", ((btn ^ last_btn_state) & 0b00000111));
  }

  write(tablet_fd, position_events, num_bytes);
  write(tablet_fd, &sync_event, sizeof(sync_event));

  last_btn_state = btn;
}

int area_boundary_input_clamp(unsigned int max_width, unsigned int max_height, double *x, double *y) {
  if (*x > max_width)
    *x = max_width;

  if (*x < 0)
    *x = 0;

  if (*y < 0)
    *y = 0;

  if (*y > max_height)
    *y = max_height;

  if (*x == 0 && *y == 0)
    return 0;

  return 1;
}

void parse_tablet_buffer(int buffer_fd, int tablet_fd, struct tablet_config tablet, struct display_config display) {
  int x = 0;
  int y = 0;
  double x_scaled = 0;
  double y_scaled = 0;

  ssize_t r;
  int active = 1;

  uint8_t buf[64];
  memset(buf, 0x0, sizeof(buf));

  while (active) {
    r = read(buffer_fd, buf, 32);

    if (r < 0) {
      perror("\nread err");
      exit(EXIT_FAILURE);
    }

    DEBUG_REPORT(buf, r);

    if (tablet.byteid ? tablet.byteid == buf[0] : buf[0] <= 0x10) {
      x = (buf[tablet.xbyte]) | ((buf[tablet.xbyte + 1]) << 8);
      y = (buf[tablet.ybyte]) | ((buf[tablet.ybyte + 1]) << 8);

      x_scaled = (x - tablet.left) * tablet.xscale;
      y_scaled = (y - tablet.top) * tablet.yscale;

      if (area_boundary_input_clamp(display.primary_width, display.primary_height, &x_scaled, &y_scaled))
        tabletbtn_input_event(tablet_fd, (int)x_scaled + display.offset_x, (int)y_scaled + display.offset_y, buf[tablet.buttonbyte]);
    }
  }
}

void init_tablet(const char *name, const char *hidraw_path, struct tablet_config tablet, struct display_config display) {
  int tablet_input_fd = create_absolute_uinput_device(name, display.total_width, display.total_height);
  int buffer_fd = open_device_hidraw(hidraw_path);

  if (tablet.featuremode[0]) {
    // or override conf
    uint8_t rep[2] = {tablet.featuremode[0], tablet.featuremode[1]};
    printf("setting device feature to tablet mode 0x%d, 0x%d\n", rep[0], rep[1]);
    ioctl(buffer_fd, HIDIOCSFEATURE(2), rep);
  }

  switch (tablet.parser) {
  case STANDARD_PARSER:
    printf("Using standard parser\n");
    parse_tablet_buffer(buffer_fd, tablet_input_fd, tablet, display);
    break;
  default:
    parse_tablet_buffer(buffer_fd, tablet_input_fd, tablet, display);
  }
}

void print_hex_buffer(uint8_t *buf, unsigned int len) {
  for (unsigned int i = 0; i < len; i++) {
    printf("%02hhx ", buf[i]);
  }
  printf("\n");
}
