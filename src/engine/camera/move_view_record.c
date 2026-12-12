#include "common.h"
#include "engine/camera.h"
#include "shared/game_work.h"

/* Transfer the active or queued slot and disarm the source. */
void move_view_record(ViewSlot *dst, ViewSlot *src) {
    dst->callback = src->callback;
    __builtin_memcpy(&dst->unk_04, &src->unk_04, sizeof(*dst) - sizeof(dst->callback));
    src->callback = 0;
}
