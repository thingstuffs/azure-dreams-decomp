#ifndef ENGINE_MESSAGE_DATA_H
#define ENGINE_MESSAGE_DATA_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct ScriptController;
extern struct ScriptController runtime_script_state;
extern u8 message_window_default_script[];
extern const char message_window_primary_sync_format[0x10];
extern const char message_window_tail_sync_format[0x10];
extern const char message_window_detail_sync_format[0x10];
struct MessageWindowImage;
extern struct MessageWindowImage message_window_object_template;
/* The two update routines of a person object. */
void message_motion_type_a(void *body, ObjectPosition *position, SpriteFrameState *sprite);
void message_motion_type_b(void *body, ObjectPosition *position, SpriteFrameState *sprite);
extern u8 *message_control_string_table[];

#endif
