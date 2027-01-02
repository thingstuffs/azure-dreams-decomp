#include "common.h"

#include "engine/window.h"
#include "slus/data.h"

/* Gives the user name window its value. Its member of TownServiceTable returns an int, because the caller was compiled
 * so; the routine sets no result. */
void set_user_name_win(s32 window_value) {
    user_name_window_value[0] = window_value;
}
