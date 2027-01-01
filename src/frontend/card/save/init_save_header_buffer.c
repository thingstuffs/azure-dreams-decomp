#include "frontend/card/save_image.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card/load.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"

/* Copy the save header and title templates, append the one-based slot number and mark the work buffer as a dungeon
 * save only in mode 2. */
void init_save_header_buffer(CardDevSaveWork *save, int index, int mode) {
    unsigned char slot_number[16];
    CardDevSaveWork *dest_start;

    dest_start = save;
    memcpy(dest_start, card_dev_save_header_template, 0x200);
    memcpy(dest_start->header.title_and_reserved, card_dev_save_title_template, 39);
    card_server_format_fullwidth_decimal(index + 1, slot_number);
    card_server_strcat(dest_start->header.title_and_reserved, slot_number);
    CARD_DEV_SAVE_WORK->dungeon_save_marker = (mode == CARD_REQUEST_DUNGEON_SAVE);
}
