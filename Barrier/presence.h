#ifndef PRESENCE_H
#define PRESENCE_H

#include <stdbool.h>
#include <stdint.h>

extern bool vehicle_present;   /* auto sobre el microinterruptor (con antirrebote) */

void presence_init(void);
void presence_read(void);

#endif
