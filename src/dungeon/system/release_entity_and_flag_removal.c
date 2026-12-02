#include "shared/object_flags.h"
#include "shared/runtime_dispatch.h"
#include "common.h"


typedef s32 (*Func)(s32, s32);

typedef struct S_80025480_0_pre {
    u16 unk_00;
} S_80025480_0_pre;   /* the 0x2 bytes before arg0 in release_entity_and_flag_removal, addressed as arg0[-1] */


typedef struct {
    s32 view_context;
    s32 field_4;
    s32 field_8;
    s32 field_C;
    s32 callback_context;
    s32 field_14;
    s32 view_mode;
} Entity;

extern void release_entity_children(Entity *);
extern Func release_entity_mode_callbacks[];
extern struct { s32 v; s32 pad[2]; } D_800814A0;

/* Process an entity and set entity and global flags when the mode or callback permits. */
void release_entity_and_flag_removal(Entity *entity) {
    if (entity) {
        release_entity_children(entity);
        if (runtime_dispatch_state.mode == 1 || release_entity_mode_callbacks[entity->view_mode](entity->view_context, entity->callback_context)) {
            ((S_80025480_0_pre *)entity)[-1].unk_00 |= 0x8000;
            D_800814A0.v |= OBJECT_REMOVE_PENDING;
        }
    }
}
