#ifndef DISPLAY_OUTPUT_H
#define DISPLAY_OUTPUT_H

#include <stdint.h>

typedef enum
{
    DISPLAY_STATE_BOOT,
    DISPLAY_STATE_READY,
    DISPLAY_STATE_ADVERTISING,
    DISPLAY_STATE_CONNECTED,
    DISPLAY_STATE_POKEMON_IN_RANGE,
    DISPLAY_STATE_POKESTOP_IN_RANGE,
    DISPLAY_STATE_CAUGHT,
    DISPLAY_STATE_FLED,
    DISPLAY_STATE_BAG_FULL,
    DISPLAY_STATE_BALLS_EMPTY,
    DISPLAY_STATE_BOX_FULL,
    DISPLAY_STATE_ITEMS,
    DISPLAY_STATE_UNKNOWN,
} display_state_t;

void init_display_output(void);
void display_show_boot(const char *device_name, const uint8_t mac[6]);
void display_show_state(display_state_t state, const char *detail);

#endif /* DISPLAY_OUTPUT_H */