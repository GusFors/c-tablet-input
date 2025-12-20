#ifndef CONFIG_HANDLER_H
#define CONFIG_HANDLER_H
#include "../display.h"
#include "../tablet_input.h"

#ifdef __cplusplus
extern "C" {
#endif

struct tablet_config get_tablet_mmconfig(int vendor, int product, char *matched_name);
void print_tablet_config(struct tablet_config cfg);

#ifdef __cplusplus
}
#endif

#endif
