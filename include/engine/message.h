#ifndef ENGINE_MESSAGE_H
#define ENGINE_MESSAGE_H
/* Prototypes of the functions defined in src/engine/message/. */

#include "common.h"
#include "engine/object/runtime_linked_node.h"
#include "sdk/libgpu_types.h"
#include "engine/script/vm.h"
#include "engine/message/controller.h"

s32 is_message_skip_inactive(MessageWindow *window);

/* update_single_column_choice_wait.c */
void update_single_column_choice_wait(MessageWindow *window);

/* advance_message_on_flag.c */
void update_message_flag_wait(MessageWindow *window);

/* update_timed_choice_wait.c */
void update_timed_choice_wait(MessageWindow *window);

/* update_two_column_choice_wait.c */
void update_two_column_choice_wait(MessageWindow *window);

/* resume_message_after_stream_start.c */
void resume_message_after_stream_start(MessageWindow *window);

/* choose_message_wait_handler.c */
void choose_message_wait_handler(MessageWindow *window);

/* decrement_countdown_and_switch.c */
void decrement_countdown_and_switch(MessageWindow *window);

/* decrement_countdown_and_switch_b.c */
void decrement_countdown_and_switch_b(MessageWindow *window);

/* end_status_effect_message.c */
struct ActorRecord;
void end_actor_status_effect(struct ActorRecord *actor, s16 status_id);

/* accept_message_motion_request.c */
s32 accept_message_motion_request(s32 motion_param, s32 target_x, s32 target_y, s32 packed_index);

/* fade_or_stop_cd_by_message_mode.c */
s32 fade_or_stop_cd_by_message_mode(s32 mode);

/* start_message_countdown_when_stream_idle.c */
void start_message_countdown_when_stream_idle(MessageWindow *window);

/* start_message_countdown.c */
void start_message_countdown(MessageWindow *window);

/* init_message_window.c */
void init_message_window(ScriptController *controller, u8 mode);

/* mes_skip_disable_set.c */
void mes_skip_disable_set(s8 skip_disabled);

/* ms_mot_accpt_ow.c */
void *ms_mot_accpt_ow(u8 object_index);

/* fade_cd_and_resume_message.c */
void fade_cd_and_resume_message(MessageWindow *window);

/* process_message_control_bytes.c */
void process_message_control_bytes(MessageWindow *window);

/* render_message_glyphs.c */
void draw_message_glyphs(MessageWindow *window);

/* poll_message_service.c */
void poll_message_service(MessageWindow *window);

/* run_message_table_handler.c */
void run_message_table_handler(MessageWindow *window);

/* run_script_callback_and_resume_message.c */
void run_script_callback_and_resume_message(MessageWindow *window);

/* scroll_message_rows.c */
void scroll_message_rows(MessageWindow *window);

/* select_message_wait_handler.c */
MessageWindowHandler select_message_wait_handler(MessageWindow *window);

/* sync_and_run_message_window.c */
void sync_and_run_message_window(MessageWindow *window);

/* sync_message_window_state.c */
void sync_message_window_state(MessageWindowLinks *links);

/* update_message_window.c */
void update_message_window(MessageWindow *window);

/* set_message_row_count_and_height.c */
void set_message_row_count_and_height(ScriptController *controller, u8 unused_scale);

/* wait_message_countdown.c */
void wait_message_countdown(MessageWindow *window);

/* wait_message_entry_ready.c */
void wait_message_entry_ready(MessageWindow *window);

/* wait_message_motion_accept.c */
void wait_message_motion_accept(MessageWindow *window);

/* wait_message_resident_bit.c */
void wait_message_resident_bit(MessageWindow *window);

/* wait_message_voice_start.c */
void wait_message_voice_start(MessageWindow *window);

/* fade_message_stream_once_started.c */
void fade_message_stream_once_started(MessageWindow *window);

/* Data declarations. */
extern MessageWindow *current_message_window_state;

void read_message_camera_target_and_cue_param(MessageWindow *window);

#endif
