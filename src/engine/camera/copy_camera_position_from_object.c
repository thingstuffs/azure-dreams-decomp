#include "shared/game_work.h"
#include "shared/entity.h"
/* gcc 2.8.1 -O2 — own TU (copy_camera_position_from_object: callback fwd-decl conflict) */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

/* Outer struct passed in; only the pointer at offset 0x20 is used. */
typedef struct {
    u8 pad0[0x20];
    ObjectPosition *position_source;
} InStruct;

/*
 * Copies three nested 16-bit fields into the global state.
 *
 * Destination global struct; only offsets 0xBC/0xBE/0xC0 are written. Size forces hi/lo access.
 */
void copy_camera_position_from_object(InStruct *object)
{
    ObjectPosition *source = object->position_source;

    g_game_work.view.camera_position.camera_position_x = source->x.w.i;
    g_game_work.view.camera_position.camera_position_y = source->y.w.i;
    g_game_work.view.camera_position.camera_position_z = source->z.w.i;
}
