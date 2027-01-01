#ifndef PYPSP_INPUT_H
#define PYPSP_INPUT_H

#include <stdint.h>

void pypsp_input_init(void);
void pypsp_input_update(void);
uint32_t pypsp_input_held(void);
uint32_t pypsp_input_pressed(void);
uint32_t pypsp_input_released(void);
void pypsp_input_analog(float *x, float *y);

#endif
