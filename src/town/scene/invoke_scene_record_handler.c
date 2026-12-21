#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
/* Call the scene object's 0x268 method with the scene_handler_request_record record. */
s32 invoke_scene_record_handler(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    s32 (*handler)(s32 *, s32);
    void **slot;
    s8 *base;
    base = ((s8 *) ((town_scene_root))) + 0x20;
    slot = base;
    handler = *((s32 (**)(s32 *, s32)) (((s8 *) (*slot)) + 0x268));
    return handler(&scene_handler_request_record, 1);
}
