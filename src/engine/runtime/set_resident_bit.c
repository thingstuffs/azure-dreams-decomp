#include "common.h"

#include "engine/object.h"
#include "engine/runtime.h"

/* Forwards a signed 16-bit value to set_resident_bitmap_bit. */
void set_resident_bit(s16 bit_id) {
    set_resident_bitmap_bit(bit_id);
}
