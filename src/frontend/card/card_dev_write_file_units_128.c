#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"


/* Writes 128-byte blocks to a file, optionally creating it first. */
s32 card_dev_write_file_units_128(const void *filename, void *buffer, s32 block_count, s32 block_offset, s32 skip_create) {
    s32 success;
    s32 fd;
    s32 byte_count;

    success = 0;
    switch (skip_create) {
    case 0:
        fd = open_8007CA58(filename, 0x30200);
        if (fd == -1) {
            break;
        }
        close_8007CA98(fd);
    /* fallthrough */
    default:
        fd = open_8007CA58(filename, 2);
        if (fd != -1) {
            if ((block_offset == 0) || (lseek_8007CA68(fd, block_offset << 7, 0) != -1)) {
                byte_count = block_count << 7;
                if (write_8007CA88(fd, buffer, byte_count) == byte_count) {
                    success = 1;
                }
            }
            close_8007CA98(fd);
        }
    }
    return success;
}
