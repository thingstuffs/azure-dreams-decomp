#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "frontend/card/save_image.h"
#include "main.h"

/* Compute and store the XOR checksum of the buffer's data words. */
void card_boot_store_save_xor_checksum(CardSaveImage *save) {
    s32 words_left;
    s32 checksum = 0;
    s32 *word = save->data.words;

    for (words_left = 0x177D; words_left >= 0; words_left--) {
        checksum ^= *word++;
    }
    save->checksum = checksum;
}
