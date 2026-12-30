#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"


/* Reads a file range in 128-byte units and returns whether the full read succeeded. */
s32 card_dev_read_file_units_128(const char *file_path, void *buffer, s32 unit_count, s32 unit_offset) {
    s32 fd;
    s32 success;
    s32 byte_count;
    s32 error;

    success = 0;
    fd = card_server_open(file_path, 1);
    error = -1;
    if (fd != error) {
        byte_count = unit_count << 7;
        if (unit_offset == 0 || card_server_lseek(fd, unit_offset << 7, 0) != error) {
            if (card_server_read(fd, buffer, byte_count) == byte_count) {
                success = 1;
            }
        }
        card_server_close(fd);
    }
    return success;
}
