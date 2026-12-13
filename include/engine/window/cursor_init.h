#ifndef ENGINE_WINDOW_CURSOR_INIT_H
#define ENGINE_WINDOW_CURSOR_INIT_H

#include "common.h"
#include "records/Rec_D_80081FDC.h"

struct ObjectPosition;
struct SpriteFrameState;
struct ScriptController;
struct WindowOverlayBody;
struct MenuChoiceCursorStorage;

void init_cursor_display_object(struct MenuChoiceCursorStorage *object, Rec_D_80081FDC *display, struct WindowOverlayBody *overlay, s16 data_index, s16 table_offset, struct ScriptController *owner);
void init_cursor_sprite_object(struct MenuChoiceCursorStorage *storage, Rec_D_80081FDC *transform, struct WindowOverlayBody *overlay, s16 cursor_offset, s32 sprite_base, struct ScriptController *owner);

void handle_two_column_menu_input(struct WindowOverlayBody *menu, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
