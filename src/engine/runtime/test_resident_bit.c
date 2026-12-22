#include "common.h"

#include "engine/object.h"
#include "engine/runtime.h"

// Forwards a signed 16-bit value to test_resident_bitmap_bit.
s32 test_resident_bit(s16 bit_id) {
    return test_resident_bitmap_bit(bit_id);
}
