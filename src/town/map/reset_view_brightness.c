#include "common.h"
#include "town/map.h"
#include "town/data.h"

/* Clears the word addressed by view_gray_command. */
void clear_view_gray_command(void) {
    *view_gray_command = 0;
}
