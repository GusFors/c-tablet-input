#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "../display.h"
#include "../tablet_input.h"
#include "config_handler.h"

struct tablet_config get_tablet_mmconfig(int vendor, int product, char *matched_name) {
  FILE *conf_file;
  conf_file = fopen("./conf/mmtablets.conf", "r");

  if (conf_file == NULL) {
    printf("Err when opening file");
    exit(1);
  }

  struct tablet_config tablet_conf = {0};
  char line[128] = "";
  bool vend_match = false;
  bool prod_match = false;
  double w = 0;
  double h = 0;
  double x = 0;
  double y = 0;
  uint16_t res = 100;

  while ((fgets(line, 128, conf_file)) != NULL) {
    if (line[0] == '#')
      continue;

    char *key = strtok(line, "=");
    char *strvalue = strtok(NULL, "=");

    if (vend_match == 1 && prod_match == 1 && strvalue == NULL)
      break;

    if (line[0] == '[') {
      printf("\nNew conf entry: %s", key);
      strlcpy(matched_name, "Absolute uinput Tablet ", 64);

      size_t len = strlen(key);
      if (key[len - 1] == '\n')
        key[len - 1] = '\0';

      strlcat(matched_name, key, 64);
      vend_match = false;
      prod_match = false;
      memset(&tablet_conf, 0, sizeof(tablet_conf));
    }

    if (strvalue != NULL) {
      double value = strtod(strvalue, NULL);

      if (strcmp("width", key) == 0) {
        w = value;
      } else if (strcmp("height", key) == 0) {
        h = value;
      } else if (strcmp("xoffset", key) == 0) {
        x = value;
      } else if (strcmp("yoffset", key) == 0) {
        y = value;
      } else if (strcmp("xbyte", key) == 0) {
        tablet_conf.xbyte = (uint8_t)value;
      } else if (strcmp("ybyte", key) == 0) {
        tablet_conf.ybyte = (uint8_t)value;
      } else if (strcmp("buttonbyte", key) == 0) {
        tablet_conf.buttonbyte = (uint8_t)value;
      } else if (strcmp("hoverbyte", key) == 0) {
        tablet_conf.hoverbyte = (uint8_t)value;
      } else if (strcmp("byteid", key) == 0) {
        tablet_conf.byteid = (uint8_t)value;
      } else if (strcmp("vendor", key) == 0 && value == vendor) {
        vend_match = true;
      } else if (strcmp("product", key) == 0 && value == product) {
        prod_match = true;
      } else if (strcmp("res", key) == 0) {
        res = (uint16_t)value;
      } else if (strcmp("featuremode", key) == 0) {
        char *reportid = strtok(strvalue, ",");
        char *mode = strtok(NULL, ",");

        tablet_conf.featuremode[0] = (uint8_t)strtoul(reportid, NULL, 16);
        tablet_conf.featuremode[1] = (uint8_t)strtoul(mode, NULL, 16);

        printf("reportid %#02hhx, mode: %#02hhx\n", tablet_conf.featuremode[0], tablet_conf.featuremode[1]);
      }

      printf("%s=%f\n", key, value);
    }
  }

  fclose(conf_file);

  if (vend_match == 1 && prod_match == 1) {
    printf("matched vendor: %d, matched product: %d\n", vend_match, prod_match);
  } else {
    printf("\nfailed to find a matching tablet config\n");
    exit(EXIT_FAILURE);
  }

  double left = (x - w / 2) * res;
  double right = (x + w / 2) * res;
  double top = (y - h / 2) * res;
  double bottom = (y + h / 2) * res;

  tablet_conf.left = (int)left;
  tablet_conf.right = (int)right;
  tablet_conf.top = (int)top;
  tablet_conf.bottom = (int)bottom;

  printf("\nconverted config\n");
  print_tablet_config(tablet_conf);

  return tablet_conf;
}

void print_tablet_config(struct tablet_config cfg) {
  printf("left: %d\nright: %d\n", cfg.left, cfg.right);
  printf("top: %d\nbottom: %d\n", cfg.top, cfg.bottom);
}
