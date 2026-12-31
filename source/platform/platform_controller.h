#ifndef PLATFORM_CONTROLLER_H
#define PLATFORM_CONTROLLER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint32_t platform_controller_scan(void);
uint32_t platform_controller_buttons_down(int channel);
uint32_t platform_controller_buttons_held(int channel);
int16_t platform_controller_stick_x(int channel);
int16_t platform_controller_stick_y(int channel);

#ifdef __cplusplus
}
#endif

#endif
