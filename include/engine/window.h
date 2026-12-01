#ifndef ENGINE_WINDOW_H
#define ENGINE_WINDOW_H
/* Prototypes of the functions defined in src/engine/window/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "engine/window/cursor_body.h"
#include "records/Rec_D_80081FDC.h"
#include "records/Rec_func_80036210_arg0.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

typedef struct {
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    s16 page_x;
    s16 page_y;
    u8 tex_width;
    u8 pad0D;
    u8 tex_height;
    u8 pad0F;
    u8 color;
    u8 pad11[3];
    s16 clut_x;
    s16 clut_y;
    u8 tex_x;
    u8 pad19;
    u8 tex_y;
    u8 pad1B;
} TEX_RECT;

typedef struct {
    u16 x;
    u16 y;
    u16 width;
    u16 height;
} RECTANGLE;

typedef struct {
    void *owner;
    u8 pad04[8];
    TEX_RECT textured;
    RECTANGLE solid;
} DRAW_DESC;

struct MessageWindowImage;
struct Container;
struct CursorState;
struct AttachedMessageWindowBody;
struct ObjectPosition;
struct SpriteFrameState;
struct Func80035AF8State;
struct Func80035BE0State;
struct Func80035C80Object;
struct Func80037C7CState;
struct MenuChoiceCursorStorage;
struct Object;
struct RuntimeObject;
struct S_800355EC_0;
struct S_80035614_0;
struct S_8003566C_0;
struct S_8003571C_0;
struct S_80035760_0;
struct S_800357B0_0;
struct S_800357D0_0;
struct Rec_func_80036210_arg0;
struct S_80036110_0;
struct S_8003626C_0;
struct S_800362A0_0;
struct S_80036484_0;
struct S_800364BC_0;
struct S_8003661C_0;
struct S_80036880_0;
struct S_80036900;
struct AnimatedMenuPanelBody;
struct AnimatedMenuPanelNode;
struct S_func_80035484_4;
struct S_func_80035484_5;
struct S_func_800362D0_0;
struct S_func_8003666C_0;
struct S_func_800368D0_0;
struct Source;

/* advance_cursor_extent.c */
void advance_cursor_extent(struct S_80036900 *state);

/* cleanup_window_object.c */
void cleanup_window_object(void *record);

/* confirm_list_menu_choice.c */
void confirm_list_menu_choice(struct S_80036880_0 *object, void *unused_arg1, void *unused_arg2);

/* confirm_menu_choice.c */
void confirm_menu_choice(struct CursorState *object, s32 unused_arg1, s32 unused_arg2);

/* confirm_timed_menu_choice.c */
void confirm_timed_menu_choice(struct S_8003661C_0 *object);

/* copy_window_params.c */
#include "engine/window/params.h"
void func_800375C0(struct Container *container, struct Source *source);

/* create_blinking_cursor_object.c */
void create_blinking_cursor_object(struct ObjectNodeHeader *node_addr, Rec_D_80081FDC *record, struct WindowCursorSource *config, s16 initial_mode, s32 initial_value, void *setup_id);

/* create_cursor_object.c */
void create_cursor_object(void *task_buffer, Rec_D_80081FDC *record, Rec_func_80036210_arg0 *source, s16 state_value, void *setup_arg);


/* create_runtime_task.c */
void initialize_message_window_runtime_task(void);

/* create_window_object.c */
void create_window_object(void *object_addr, struct S_func_80035484_4 *model, struct S_func_80035484_5 *config);

/* create_window_overlay_object.c */
void create_window_overlay_object(void *node_addr, void *display, struct MessageWindowImage *image, s32 *state_ref, s32 option, u8 *owner);

/* draw_window_rects.c */
void draw_window_rects(DRAW_DESC *desc);

/* entry_copy_window_offset_rectangle.c */
void select_menu_initializer_from_message_handler(Rec_func_80036210_arg0 *object);

/* entry_runtime_reset_state_on_trigger_bits.c */
void create_window_cursor_and_install_reset(Rec_func_80036210_arg0 *object);

/* entry_sd_call.c */
void handle_wrapping_menu_cursor_input(struct CursorState *cursor, s32 unused_1, s32 unused_2);

/* grow_window_extent.c */
void display_speaker_name_plate(struct Func80035AF8State *state);

/* init_cursor_color_object.c */
void init_cursor_color_object(struct MenuChoiceCursorStorage *object, Rec_D_80081FDC *model, struct WindowCursorSource *data, s16 index, s16 table_index, void *list);

/* init_cursor_sprite_object.c */
#include "engine/window/cursor_init.h"

/* init_menu_choice_object.c */
void init_menu_choice_object(struct S_func_800362D0_0 *object);

/* init_menu_choice_timed.c */
void init_menu_choice_timed(struct Object *object);

/* init_menu_choice_wide.c */
void init_menu_choice_wide(struct S_func_8003666C_0 *state);

/* init_menu_panel.c */
void init_menu_panel(struct AnimatedMenuPanelBody *state, s32 config_id, s32 resource_id, s16 x, s16 y, s32 size);

/* init_window_object.c */
void init_window_object(struct S_80035614_0 *object);

/* invoke_window_object_callback.c */
void invoke_window_object_callback(struct S_800355EC_0 *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* mark_menu_slot_used.c */
void mark_menu_slot_used(struct S_func_800368D0_0 *state);

/* mark_state_when_flag_50_set.c */
void advance_message_after_window_shrinks(struct S_800362A0_0 *state);

/* mark_state_when_flag_51_set.c */
void request_message_advance_on_second_flag(struct S_800364BC_0 *state);

/* queue_unwindowed_texture_draw_mode.c */
void queue_unwindowed_texture_draw_mode(s32 ot_index);

/* advance_window_close_counter.c */
void advance_window_close_counter(struct S_800357D0_0 *state);

/* runtime_assign_code_callback.c */
void wait_both_window_flags(struct S_800357B0_0 *object);

/* runtime_decrease_state_by_a.c */
void scroll_window_x_down_to_zero(struct S_8003571C_0 *object);

/* wait_menu_confirm_countdown.c */
void wait_menu_confirm_countdown(struct S_80036484_0 *state);

/* await_window_signal.c */
void await_window_signal(struct S_80035760_0 *state);

/* reset_state_on_button_press.c */
void reset_state_on_button_press(struct S_8003626C_0 *state);

/* scale_random_by_limit.c */
u32 scale_random_by_limit(s32 limit);

/* scroll_window_x.c */
void scroll_window_x(struct S_8003566C_0 *state);

/* scroll_window_y.c */
void scroll_window_y(struct S_80036110_0 *object);

/* set_user_name_win.c */
void set_user_name_win(s32 window_value);

/* install_speaker_name_plate_handler.c */
void install_speaker_name_plate_handler(struct Rec_func_80036210_arg0 *object);
void install_speaker_name_plate_handler(Rec_func_80036210_arg0 *object);

/* shrink_window_and_signal_linked_record.c */
void dispatch_window_fade_and_update_extents(struct AttachedMessageWindowBody *state, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* shrink_window_extent.c */
void fade_and_shrink_window_on_value_change(struct Func80035C80Object *object);

void update_blinking_cursor_with_dark_idle(WindowCursorBody *state, ObjectPosition *context, SpriteFrameState *output);

/* unlink_cursor_when_finished.c */
s32 unlink_cursor_when_finished(WindowRenderPrefix *render);

/* update_cursor_blink_colors.c */
void update_cursor_blink_colors(WindowCursorBody *state, ObjectPosition *position, SpriteFrameState *output);

/* update_cursor_callback.c */
void update_cursor_callback(WindowCursorBody *state, ObjectPosition *position, SpriteFrameState *sprite);

/* update_menu_choice_timed.c */
void update_menu_choice_timed(struct Object *object);

/* update_window_extents.c */
void update_window_extents(struct Func80037C7CState *state, s32 offset);

/* update_window_state.c */
void update_window_state(struct RuntimeObject *object, s32 handler_arg1, s32 handler_arg2, s32 state);

/* create_animated_menu_panel.c */
struct AnimatedMenuPanelNode *create_animated_menu_panel(s32 style_flags, s16 start_x, s16 start_y, s16 target_x, s16 target_y, s16 width, s32 flags, s32 content_id);

/* window_wait_then_play_sound.c */
void activate_delayed_window_resource(struct Func80035BE0State *state);

/* Data declarations. */
extern void *current_window_object;

typedef struct WindowParameterTarget {
    unsigned char pad00[8];
    u16 f08;
    u16 f0a;
    u16 f0c;
    s32 f10;
    s32 f14;
    s32 f18;
    unsigned char pad1c[4];
    u16 f20;
    u16 f22;
    u16 f24;
    u16 f26;
    s32 f28;
    s32 f2c;
    s32 f30;
    s32 f34;
    s32 f38;
    u16 f3c;
    u16 f3e;
    u16 f40;
    u16 f42;
    unsigned char pad44[0x1c];
    s32 f60;
} WindowParameterTarget;

#endif
