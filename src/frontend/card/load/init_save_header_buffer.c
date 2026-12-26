#include "frontend/card/save_image.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card/load.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"


/* Initialize the destination from templates, apply index data, and set the mode flag. */
void init_save_header_buffer(CardDevSaveWork *save, int index, int mode)
{
    unsigned char index_data[16];
    CardDevSaveWork *dest_start;

    dest_start = save;
    memcpy(dest_start, card_dev_save_header_template, 0x200);
    memcpy(dest_start->header.title_and_reserved, card_dev_save_title_template, 39);
    func_8003830C(index + 1, index_data);
    strcat_8007BF50(dest_start->header.title_and_reserved, index_data);
    CARD_DEV_SAVE_WORK->dungeon_save_marker = (mode == 2);
}
