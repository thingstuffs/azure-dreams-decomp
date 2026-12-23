#include "common.h"
#include "frontend/card/service.h"
#include "main/data.h"

/* Returns whether text matches a record prefix, comparing at most 21 bytes. */
s32 card_devkit_has_directory_name_prefix(s32 count, const u8 *text)
{
    s32 record_index;
    s32 matched;
    s32 mismatch;
    s32 i;

    matched = 0;
    for (record_index = 0; record_index < count; record_index++) {
        mismatch = 0;
        for (i = 0; i < 21; i++) {
            if (text[i] == 0) {
                break;
            }
            if (text[i] != dev_card_directory[record_index].name[i]) {
                mismatch++;
                break;
            }
        }
        if (mismatch == 0) {
            matched = 1;
            break;
        }
    }
    return matched;
}
