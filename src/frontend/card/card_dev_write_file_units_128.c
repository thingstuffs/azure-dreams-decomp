#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Writes 128-byte blocks to a file, optionally creating it first. */
s32 card_dev_write_file_units_128(const char *filename, void *buffer, s32 unit_count, s32 unit_offset,
                                  s32 skip_create) {
    s32 success;
    s32 fd;
    s32 byte_count;

    success = 0;
    switch (skip_create) {
    case CARD_CREATE_BEFORE_WRITE:
        fd = card_server_open(filename, 0x30200);
        if (fd == -1) {
            break;
        }
        card_server_close(fd);
    /* fallthrough */
    default:
        fd = card_server_open(filename, 2);
        if (fd != -1) {
            if ((unit_offset == 0) || (card_server_lseek(fd, unit_offset << 7, 0) != -1)) {
                byte_count = unit_count << 7;
                if (card_server_write(fd, buffer, byte_count) == byte_count) {
                    success = 1;
                }
            }
            card_server_close(fd);
        }
    }
    return success;
}
