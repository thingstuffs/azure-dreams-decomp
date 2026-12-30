#include "common.h"
#include "engine/input.h"
#include "engine/scene.h"
#include "sdk/libapi.h"

#define PAD_FIRST_MASK 0xFFFF

/* Returns inverted input bits packed from the two valid input records. */
s32 read_combined_controller_buttons(s32 unused_mode) {
    s32 input_bits;

    input_bits = -1;
    if (controller_port_one_reply[PAD_REPLY_STATUS] == PAD_REPLY_OK) {
        if (controller_port_one_reply[PAD_REPLY_ID] >= 0x20 &&
            controller_port_one_reply[PAD_REPLY_ID] <= 0x70) {
            input_bits = 0xFFFF0000;
            input_bits |= controller_port_one_reply[PAD_REPLY_BUTTONS_LOW] |
                          (controller_port_one_reply[PAD_REPLY_BUTTONS_HIGH] << 8);
        }
    }
    if ((controller_port_two_reply[PAD_REPLY_STATUS] == PAD_REPLY_OK) &&
        (controller_port_two_reply[PAD_REPLY_ID] >= 0x20 &&
         controller_port_two_reply[PAD_REPLY_ID] <= 0x70)) {
        input_bits = (input_bits & PAD_FIRST_MASK) | ((controller_port_two_reply[PAD_REPLY_BUTTONS_LOW] |
                                                       (controller_port_two_reply[PAD_REPLY_BUTTONS_HIGH] << 8))
                                                      << 16);
    }
    return ~input_bits;
}
