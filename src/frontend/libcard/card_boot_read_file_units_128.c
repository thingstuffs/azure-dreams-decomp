#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

#include "sdk/libapi.h"

/* Reads a file range in 128-byte units and returns whether the full read succeeded. */
s32 card_boot_read_file_units_128(char *path, void *buffer, s32 unit_count, s32 unit_offset) {
    s32 result;
    s32 fd;

    result = 0;
    fd = open(path, 1);
    if (fd != -1) {
        unit_count <<= 7;
        if ((unit_offset == 0) || (lseek(fd, unit_offset << 7, result) != -1)) {
            result = read(fd, buffer, unit_count);
            result = result == unit_count;
        }
        close(fd);
    }
    return result;
}
