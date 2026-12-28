# The small routines of the executable in files of their own subject

Some 177 routines of the executable stood in files that only collected them (`slus/code`, `slus/code2` and
`slus/code8`) or alone in a file. This table says to which file each one went, and on what ground.

The original division into files is not known here, and a matching image does not show it: the link puts every
routine at its known address. So each ground below is a reason, not a proof.

| Ground | Routines | Meaning |
| --- | --- | --- |
| agreed | 83 | two divisions, made apart from each other, put it with the same neighbours |
| order | 74 | its place in the program, the data it shares or its caller says so |
| subject | 12 | only what it does |
| position | 8 | only the place between its neighbours; weak |

## Limits

- One recipe holds for a whole file. 41 routines took over `-G0` from the file they joined; their code is the same with
  and without it, because they use no small data.
- Twelve routines keep their address as a name: they are empty (0x800542A4 returns 0), and no call or pointer to them was
  found in the executable or in the four overlay images. Computed addresses, packed data and unaligned pointers would
  not have been seen.
- `slus/code2` has no source any more. Its row stays in the ledger and in `config/slus_partitions.json`, which names
  the owner of each routine.
- In `config/frozen_raw.jsonl` the `canonical` lists of `w_8004FC98.c` and `w_80047AB0.c` are written by hand after
  reading the archived first texts, because the reader of those texts cannot settle them: the first has a preprocessor
  branch inside the body of its routine, the second stands in its text under an older name. Each of these two lists names
  exactly the one routine that the archived text defines.

## Routines

| Address | Routine | File under `src/engine/` | Ground | Reason |
| --- | --- | --- | --- | --- |
| 0x80038AB8 | interpret_script_opcodes | script/vm/script_interpreter.c | subject | the loop that runs the vm_op_ routines; update_message_window is its only caller |
| 0x8003C9F8 | main | scene/main.c | subject | the entry point: start-up, then the scene and frame loops |
| 0x8003D56C | initialize_memory_card_services | scene/initialize_hardware_and_game_state.c | order | its only caller is the next routine |
| 0x8003DB4C | zero_words | util/word_operations.c | order | zero_words and copy_words_forward stand together: clear and copy whole words |
| 0x8003DB6C | copy_words_forward | util/word_operations.c | order | zero_words and copy_words_forward stand together: clear and copy whole words |
| 0x8003DB94 | select_record_entry_and_value | graphics/select_sprite_entry.c | subject | selects a sprite source and resets the entry fields |
| 0x8003E12C | swap_int_values | util/word_operations.c | subject | exchanges two words |
| 0x8003E140 | set_byte_one | cd/cd_command_queue.c | agreed | callback of the CD queue: marks a read as done |
| 0x8003F5EC | wait_512_vertical_syncs | cd/cd_command_queue.c | agreed | both its callers are routines of the CD queue, the next routine is one of them |
| 0x8003F6D4 | pack_tagged_resource_descriptor | cd/start_cd_read.c | position | builds the CdReadCommand word that start_cd_read builds; directly behind bcd_to_int, no shared data |
| 0x8003F7E4 | clear_vram_row_upload_cache | graphics/upload_vram_row_and_cache.c | agreed | directly before upload_vram_row_and_cache, both use vram_row_upload_cache |
| 0x8003FFF0 | unlink_active_node | node/node_lists.c | order | comes in from its own file, partner of the routine beside it |
| 0x80040044 | push_node_onto_free_list | node/node_lists.c | agreed | between unlink_active_node and insert_active_node_after; free_node_list_head |
| 0x80040418 | flag_all_active_nodes | node/node_lists.c | order | directly before unflag_all_active_nodes, which clears the same two bits; active_node_list_head |
| 0x80040454 | unflag_all_active_nodes | node/node_lists.c | order | comes in from its own file, partner of the routine beside it |
| 0x80040A88 | set_scene_phase_callback | resource/load_scene_resource_and_clear_views.c | order | directly before the scene loader run 0x80040AA0-0x80040C08, all on runtime_dispatch_state |
| 0x80040B88 | scene_save_previous_mode_and_reset_callbacks | resource/load_scene_resource_and_clear_views.c | agreed | directly before load_scene_resource_and_clear_views, which it calls |
| 0x80040F00 | count_null_terminated_pointers | resource/run_dispatch_entry_callbacks.c | subject | nobody calls it; directly before run_dispatch_entry_callbacks |
| 0x800419EC | initialize_timed_motion_step | resource/advance_timed_entity_motion.c | agreed | directly behind apply_camera_shake, both use timed_entity_motion_state |
| 0x800422A8 | get_bounded_stride_index | scene/build_entity_slot_snapshot.c | order | its only caller in the main program is the next routine |
| 0x800424E0 | apply_actor_template_and_class | entity/apply_actor_template_and_direction.c | agreed | directly behind the routine it calls |
| 0x8004383C | lookup_level_experience_threshold | entity/lookup_level_experience_threshold.c | subject | what is left of the mixed file, one routine each |
| 0x80043FB8 | return_zero_variadic | util/trace_stub.c | subject | takes a format and returns 0, for the message window and the town; directly behind render_object_scene_frame, which does not call it |
| 0x80044234 | set_cd_cue_and_submit_sound_command | audio/sound_stream_load.c | order | one of the pair stands two before, the other directly behind the sound loader object 0x8004437C-0x8004450C. They reach the cue only through the accessors of the CD queue, whose object is proved up to 0x8003F624 only; both divisions put them into the queue |
| 0x800445E0 | read_stream_cue_start_offset | audio/sound_stream_load.c | order | one of the pair stands two before, the other directly behind the sound loader object 0x8004437C-0x8004450C. They reach the cue only through the accessors of the CD queue, whose object is proved up to 0x8003F624 only; both divisions put them into the queue |
| 0x80045310 | is_frame_packet_arena_overflowed | graphics/frame_packet_arena.c | subject | what is left of the mixed file, one routine each |
| 0x80046398 | draw_linked_lit_meshes | graphics/draw_lit_mesh.c | agreed | directly before draw_lit_mesh, which it calls |
| 0x80047714 | draw_linked_sprites_and_narrow_result | graphics/draw_linked_sprites.c | agreed | narrows the result of draw_linked_sprites |
| 0x800478B8 | advance_sprite_animation_and_textures | sprite/advance_actor_step_sequence.c | order | directly behind advance_actor_step_sequence, which it calls |
| 0x800479AC | clear_sprite_work_table | texture/sprite_resource_slots.c | agreed | sprite_resource_slots and sprite_resource_slot_buffers |
| 0x80047A44 | get_sprite_resource_slot_buffer | texture/sprite_resource_slots.c | agreed | sprite_resource_slots and sprite_resource_slot_buffers |
| 0x80047AA4 | get_image_palette_address | scene/upload_image_tiles.c | agreed | its only caller is the next routine |
| 0x80047B80 | find_free_sprite_resource_slot | texture/sprite_resource_slots.c | order | comes in from its own file, same slots |
| 0x80047BC0 | find_sprite_resource_slot_by_id | texture/sprite_resource_slots.c | order | comes in from its own file, same slots |
| 0x80047C60 | get_resource_block_index_from_address | texture/sprite_resource_slots.c | agreed | sprite_resource_slots and sprite_resource_slot_buffers |
| 0x8004827C | bind_sprite_resource_slot_record | texture/sprite_resource_slots.c | agreed | sprite_resource_slots and sprite_resource_slot_buffers |
| 0x80048374 | select_sprite_entry_with_flag | graphics/select_sprite_entry.c | agreed | sets one flag and calls select_sprite_entry |
| 0x80048568 | load_default_object_palette | scene/load_resource_and_mirror_palette.c | agreed | run directly behind the routine it calls |
| 0x80048590 | load_wand_palette | scene/load_resource_and_mirror_palette.c | agreed | run directly behind the routine it calls |
| 0x800485B8 | load_equipment_change_palette | scene/load_resource_and_mirror_palette.c | agreed | run directly behind the routine it calls |
| 0x80048D00 | load_dungeon_sprite_bundle | graphics/load_indexed_sprite_bundle.c | agreed | run directly behind the routine it calls |
| 0x80048D20 | load_town_sprite_bundle | graphics/load_indexed_sprite_bundle.c | agreed | run directly behind the routine it calls |
| 0x80048D40 | load_alternate_town_sprite_bundle | graphics/load_indexed_sprite_bundle.c | agreed | run directly behind the routine it calls |
| 0x80048DCC | read_display_spacing_word | graphics/display_spacing.c | agreed | run directly behind select_display_spacing_table_entry; neighbouring tables |
| 0x80048DE8 | read_display_spacing_byte | graphics/display_spacing.c | agreed | run directly behind select_display_spacing_table_entry; neighbouring tables |
| 0x80048F8C | count_nonzero_word_prefix | sprite/count_nonzero_word_prefix.c | agreed | directly before its caller |
| 0x80049250 | append_linked_chain | texture/build_reverse_indexed_chain.c | order | directly behind build_reverse_indexed_chain, which builds the lists it joins |
| 0x80049280 | is_lifted_familiar_index | item/resolve_familiar_slot_value.c | agreed | run directly before resolve_familiar_slot_value, which asks the same |
| 0x8004928C | is_lifted_familiar_item | item/resolve_familiar_slot_value.c | agreed | run directly before resolve_familiar_slot_value, which asks the same |
| 0x80049490 | get_item_name | item/get_item_name_text.c | agreed | directly behind get_item_name_text, which it calls |
| 0x800494FC | read_item_category_flag_ten | item/get_item_name_text.c | order | its only caller in the main program is get_item_name_text, three routines before it |
| 0x800498EC | lookup_patterned_display_icon | menu/display_icons.c | order | out of the mixed is_frame_packet_arena_overflowed.c; run 0x800498EC-0x80049984, icon tables 0x800712AC and 0x800712B0 |
| 0x80049918 | lookup_unpatterned_display_icon | menu/display_icons.c | order | out of the mixed is_frame_packet_arena_overflowed.c; run 0x800498EC-0x80049984, icon tables 0x800712AC and 0x800712B0 |
| 0x80049944 | get_low_flag_priority | menu/display_icons.c | agreed | run directly behind the two icon lookups |
| 0x80049984 | get_enabled_record_flag_priority | menu/display_icons.c | agreed | run directly behind the two icon lookups |
| 0x800499BC | invalidate_four_sprite_resource_slots | scene/load_and_open_monster_status_display.c | subject | clears display_resource_cache_keys of the monster status pictures; its place in the program says nothing |
| 0x800499DC | set_flag_and_return_success | graphics/begin_sprite_resource_load.c | order | in the whole game only begin_sprite_resource_load hands it to the CD queue |
| 0x80049DC8 | initialize_packet_pair_from_record | menu/init_paired_packet_records.c | agreed | calls init_paired_packet_records, two routines before it |
| 0x80049DE8 | advance_index_with_single_wrap | menu/advance_index_with_directional_clamp.c | agreed | directly before advance_index_with_directional_clamp |
| 0x80049E6C | get_menu_count_template | menu/reset_six_object_leaf_records_second.c | agreed | its only user in the main program. The table 0x800712B4 lies between the icon tables, so the original file may have been that of display_icons.c |
| 0x80049E88 | select_mapped_object_status_code | menu/display_icons.c | order | its tables 0x800712E4 and 0x800712F0 follow the icon tables 0x800712AC-0x800712B4 |
| 0x8004A4C4 | read_second_argument_scaled_byte | item/calc_item_value.c | agreed | around calc_item_value |
| 0x8004A618 | get_item_sell_money | item/calc_item_value.c | agreed | around calc_item_value |
| 0x8004A638 | get_item_buy_money | item/calc_item_value.c | agreed | around calc_item_value |
| 0x8004A8D8 | item_clear_recorded_category_pair | item/free_item_data_slot.c | agreed | GAME_STATE->item_data_keys, two and three behind free_item_data_slot |
| 0x8004A918 | clear_floor_resource_state_table | item/free_item_data_slot.c | agreed | GAME_STATE->item_data_keys, two and three behind free_item_data_slot |
| 0x8004AA34 | compare_int_values | util/sort_signed_words.c | order | the next routine hands it to the sort and is its only user |
| 0x8004AA44 | sort_signed_word_array | util/sort_signed_words.c | order | out of the mixed is_frame_packet_arena_overflowed.c, with its comparison |
| 0x8004AC18 | monster_get_species_name_text | item/select_item_data.c | order | directly before select_item_data; reads the species table as ItemRecord |
| 0x8004AE3C | count_pointer_list_entries | menu/category_sort.c | agreed | sort_entries_by_category calls it; two before the object 0x8004AE98-0x8004B08C |
| 0x8004B3DC | create_single_callback_payload | scene/create_node_with_record_pair.c | agreed | directly behind the routine it calls |
| 0x8004B4A8 | find_active_list_node | node/node_lists.c | subject | walks active_node_list_head; its place in the program (between menu helpers) says nothing |
| 0x8004B4DC | count_tagged_records | menu/count_tagged_records.c | agreed | called by read_terminal_tagged_entry_value of that file |
| 0x8004B634 | submit_global_cd_command_six | item/item_view_read.c | order | its variable 0x80080B48 stands beside 0x80080B50 of finish_cd_load_and_initialize_target; all its callers lie in the run 0x8004B634-0x8004B834 |
| 0x8004B7D0 | finish_cd_load_and_initialize_target | item/item_view_read.c | order | the one routine of cd/drain_cd_command_queue_second.c, a name that says nothing |
| 0x8004B834 | load_bin_nametwin | item/item_view_read.c | order | passes on to submit_global_cd_command_six; directly behind finish_cd_load_and_initialize_target |
| 0x8004B8BC | create_item_view_without_event | item/create_item_view_for_entry.c | agreed | directly behind the routine it calls |
| 0x8004CBFC | initialize_scaled_entry_cursor | graphics/advance_timed_tagged_stream.c | agreed | directly behind advance_timed_tagged_stream, same record |
| 0x8004D064 | advance_packed_record_by_type | graphics/apply_command_colors.c | subject | nobody calls it; steps over display commands and their colour slot |
| 0x8004D0C8 | bind_view_triplet_source | camera/copy_camera_position_from_object.c | agreed | installs copy_camera_position_from_object, the routine before it |
| 0x8004D110 | bind_global_triplet_source | camera/copy_camera_position_from_object.c | agreed | twin of bind_view_triplet_source, two routines behind it, same view slot |
| 0x8004D8F0 | glyph_id_to_rect | text/get_glyph_vram_rectangle.c | order | directly before get_glyph_vram_rectangle, which calls it |
| 0x8004D9E0 | set_descriptor_grid_byte_coordinates | text/initialize_styled_glyph_rectangle.c | agreed | directly behind initialize_styled_glyph_rectangle |
| 0x8004E264 | set_glyph_style_index | text/build_positioned_text_glyphs.c | order | run 0x8004E264-0x8004E298 with read_decimal_digit_value and build_positioned_text_glyphs, which calls both |
| 0x8004E280 | read_decimal_digit_value | text/build_positioned_text_glyphs.c | agreed | directly before its only caller |
| 0x8004E57C | format_reversed_decimal_space_padded | text/format_reversed_unsigned_decimal.c | agreed | directly behind the routine it calls |
| 0x8004E994 | noop_release_notification | text/text_display_lifetime.c | order | takes the glyph list that the next routine releases; run 0x8004E994-0x8004E9E4 |
| 0x8004E99C | flag_optional_object_for_removal | text/text_display_lifetime.c | agreed | run 0x8004E994-0x8004E9E4 between alloc_parsed_string and fill_string_tail_and_detect_zero |
| 0x8004E9C0 | flag_optional_object_for_removal_b | text/text_display_lifetime.c | agreed | run 0x8004E994-0x8004E9E4 between alloc_parsed_string and fill_string_tail_and_detect_zero |
| 0x8004E9E4 | noop_display_setup_hook | text/text_display_lifetime.c | agreed | run 0x8004E994-0x8004E9E4 between alloc_parsed_string and fill_string_tail_and_detect_zero |
| 0x8004F67C | noop_selection_menu_animation_idle | menu/actor_selection_menu.c | order | empty callback of two routines of this menu |
| 0x8004F85C | compare_selection_menu_entry_order | menu/actor_selection_menu.c | order | the next routine, reorder_selection_menu_entries, hands it to the sort |
| 0x8004F884 | reorder_selection_menu_entries | menu/actor_selection_menu.c | order | same menu, today under effect/ and runtime/ |
| 0x8004FC68 | initialize_menu_record_value | menu/actor_selection_menu.c | order | create_animated_selection_menu, three behind it, is its only caller |
| 0x8004FC98 | create_animated_selection_menu_entries | menu/actor_selection_menu.c | order | same menu, today under effect/ and runtime/ |
| 0x8004FF00 | read_selected_menu_entry_word | menu/actor_selection_menu.c | agreed | the selected actor of the same menu |
| 0x800502E0 | resolve_selected_menu_entry | menu/actor_selection_menu.c | agreed | the selected actor of the same menu |
| 0x80050494 | handle_selection_menu_object_input | menu/gauge_selection_menu.c | order | directly before its only caller decay_gauge_counters |
| 0x80050694 | invoke_leading_object_callback | menu/gauge_selection_menu.c | order | create_gauge_with_selection_menu is its only caller |
| 0x80050B7C | link_selection_menu_entries | menu/gauge_selection_menu.c | order | create_gauge_with_selection_menu is its only caller |
| 0x80050BA4 | create_gauge_with_selection_menu | menu/gauge_selection_menu.c | order | the caller of two of them, today in scene/entry_create_animated_selection_menu.c |
| 0x80050F74 | set_current_and_previous_menu_selection | menu/gauge_selection_menu.c | subject | the two selection fields of the gauge menu |
| 0x80050F84 | run_town_movie_callbacks | scene/run_town_callbacks.c | order | each runs one of the two callback lists and they stand together; run_deferred_callbacks, which they call, stands in the first part of the program (0x80033AA8-0x8003C920), so in another object |
| 0x80050FA8 | run_town_transition_callbacks | scene/run_town_callbacks.c | order | each runs one of the two callback lists and they stand together; run_deferred_callbacks, which they call, stands in the first part of the program (0x80033AA8-0x8003C920), so in another object |
| 0x80051500 | load_direct_resource_descriptor | graphics/load_variant_texture_set.c | order | directly behind load_variant_texture_set, and its descriptor 0x80080C1C directly behind the thirteen of that routine (0x80080BB4-0x80080C14) |
| 0x80051528 | mark_staged_motion_effect_complete | effect/update_staged_motion_effect.c | order | directly before update_staged_motion_effect, the callback it tests; the five do not stand together in the program, each stands with its own effect |
| 0x800517AC | mark_sine_motion_effect_complete | effect/update_sine_motion_effect.c | order | directly before update_sine_motion_effect, the callback it tests; the five do not stand together in the program, each stands with its own effect |
| 0x80051CA4 | mark_fade_in_out_effect_complete | effect/update_fade_in_out_effect.c | order | directly before update_fade_in_out_effect, the callback it tests; the five do not stand together in the program, each stands with its own effect |
| 0x80051F38 | mark_color_fade_effect_complete | effect/update_color_fade_effect.c | order | directly before update_color_fade_effect, the callback it tests; the five do not stand together in the program, each stands with its own effect |
| 0x800530A4 | mark_timed_animation_sequence_complete | effect/play_timed_animation_sequence.c | order | two before play_timed_animation_sequence, the callback it tests; the five do not stand together in the program, each stands with its own effect |
| 0x80053C3C | submit_cd_command_six_and_drain | resource/optional_map_resource.c | order | its only caller is the next routine; run 0x80053C3C-0x80053CD0 |
| 0x80053C6C | resource_load_current_optional_descriptor | resource/optional_map_resource.c | order | run 0x80053C3C-0x80053CD0 on map_runtime_state.next_descriptor |
| 0x80053CA4 | load_secondary_optional_resource_descriptor | resource/optional_map_resource.c | order | run 0x80053C3C-0x80053CD0 on map_runtime_state.next_descriptor |
| 0x80053CD0 | load_primary_optional_resource_descriptor | resource/optional_map_resource.c | order | twin of load_secondary_optional_resource_descriptor, out of the mixed is_frame_packet_arena_overflowed.c |
| 0x80053DA8 | SD_Call | audio/audio_command_queue.c | agreed | audio_command_queue: put in, take out, clear |
| 0x80053DCC | sound_set_cd_playback_volume_scale | audio/set_volume_scale_by_selector.c | agreed | g_volume_scale, run 0x80053DCC-0x80053E90 |
| 0x80053E14 | sound_set_voice_gain_scale | audio/set_volume_scale_by_selector.c | agreed | g_volume_scale, run 0x80053DCC-0x80053E90 |
| 0x800542A4 | func_800542A4 | audio/stop_audio_playback.c | agreed | directly behind stop_audio_playback |
| 0x800542AC | cancel_pending_sound_selection | audio/start_pending_selection.c | agreed | sound_playback_state.pending_selection |
| 0x80054AF0 | select_audio_mode_attenuation | audio/audio_dispatch_stream_request.c | agreed | directly before one of its two callers |
| 0x800555FC | func_800555FC | audio/decode_audio_selector.c | agreed | run directly behind decode_audio_selector |
| 0x80055604 | func_80055604 | audio/decode_audio_selector.c | agreed | run directly behind decode_audio_selector |
| 0x80055730 | stop_matching_effect_voices | audio/decode_audio_selector.c | order | decode_audio_selector calls it, four routines before it; its callee lies in another part of the program |
| 0x80055750 | clamp_sound_value_to_seven_bits | audio/start_scaled_effect_voices.c | order | out of the mixed is_frame_packet_arena_overflowed.c; two behind its caller start_scaled_effect_voices |
| 0x80055778 | enqueue_audio_command | audio/audio_command_queue.c | order | the same queue; pop_audio_queue.c gets the name of the queue |
| 0x800557BC | clear_audio_command_queue | audio/audio_command_queue.c | agreed | audio_command_queue: put in, take out, clear |
| 0x800557C8 | pop_audio_queue | audio/audio_command_queue.c | order | the same queue; pop_audio_queue.c gets the name of the queue |
| 0x80055990 | initialize_audio_ramp_defaults | audio/reset_audio_status.c | agreed | directly before one of its two callers |
| 0x80055CEC | func_80055CEC | audio/process_first_pending_sound_channel.c | position | empty, nobody calls it, between two files of the same subject |
| 0x80055E6C | func_80055E6C | audio/sequence/sequence_hooks.c | agreed | three empty hooks in one run, 0x80055E6C-0x80055E7C |
| 0x80055E74 | noop_voice_start_notification | audio/sequence/sequence_hooks.c | agreed | three empty hooks in one run, 0x80055E6C-0x80055E7C |
| 0x80055E7C | noop_channel_control_notification | audio/sequence/sequence_hooks.c | agreed | three empty hooks in one run, 0x80055E6C-0x80055E7C |
| 0x80056D3C | func_80056D3C | audio/sequence/sequence_hooks.c | position | empty, nobody calls it, between voice reset and voice envelope |
| 0x80057A48 | noop_midi_aftertouch | audio/sequence/audio_sequence_note_off.c | order | audio_dispatch_midi_event is its only caller. The handlers stand in the order of the MIDI status: note on, note off, key pressure, control, program, channel pressure, pitch bend; this one directly behind note off |
| 0x8005845C | set_audio_channel_program | audio/sequence/set_channel_control_and_notify.c | order | the program handler directly before channel pressure, out of the mixed is_frame_packet_arena_overflowed.c |
| 0x8005848C | noop_midi_channel_pressure | audio/sequence/set_channel_control_and_notify.c | order | audio_dispatch_midi_event is its only caller. The handlers stand in the order of the MIDI status: note on, note off, key pressure, control, program, channel pressure, pitch bend; this one directly before pitch bend |
| 0x800584E4 | tick_enabled_sequence_tracks | audio/sequence/sound_tick_guarded_periodic_update.c | order | the next routine calls it |
| 0x800587F8 | func_800587F8 | audio/sequence/audio_initialize_resident_sequence.c | agreed | empty, directly behind audio_initialize_resident_sequence |
| 0x800589B8 | read_sequence_byte | audio/sequence/read_sequence_data.c | order | reader of the run 0x800589B8-0x80058B2C, today a file of its own |
| 0x80058A04 | read_base_128_vlq | audio/sequence/read_sequence_data.c | order | reader of the run 0x800589B8-0x80058B2C, today a file of its own |
| 0x80058A7C | pack_big_endian_word | audio/sequence/read_sequence_data.c | order | the two packers stand together before the two readers that call them: run 0x80058A7C-0x80058B2C |
| 0x80058AA8 | pack_big_endian_halfword | audio/sequence/read_sequence_data.c | order | the two packers stand together before the two readers that call them: run 0x80058A7C-0x80058B2C |
| 0x80058ABC | read_big_endian_word | audio/sequence/read_sequence_data.c | order | reader of the run 0x800589B8-0x80058B2C, today a file of its own |
| 0x80058B2C | read_sequence_halfword | audio/sequence/read_sequence_data.c | order | reader of the run 0x800589B8-0x80058B2C, today a file of its own |
| 0x80058E50 | add_to_sequence_counter | audio/sequence/handle_sequence_meta_event.c | order | its only caller is two routines on |
| 0x80058E64 | noop_sequence_status_hook | audio/sequence/handle_sequence_meta_event.c | order | directly before handle_sequence_meta_event; dispatch_sequence_event calls both |
| 0x8005A37C | service_audio_timer_callback | audio/service_audio_timer.c | agreed | run directly behind service_audio_timer |
| 0x8005A39C | set_audio_timer_state | audio/service_audio_timer.c | agreed | run directly behind service_audio_timer |
| 0x8005A3A8 | run_enabled_sound_sequence_update | audio/service_audio_timer.c | order | same run; tests audio_timer_update_enabled, which service_audio_timer uses |
| 0x8005A3D4 | audio_disable_mono_mix | audio/set_cd_audio_mix_mode.c | agreed | audio_force_center_pan; set_cd_audio_mix_mode calls both |
| 0x8005A3E0 | audio_enable_mono_mix | audio/set_cd_audio_mix_mode.c | agreed | audio_force_center_pan; set_cd_audio_mix_mode calls both |
| 0x8005A420 | noop_audio_init_hook | audio/sequence/audio_reset_and_release_sequence_banks.c | order | directly before audio_reset_and_release_sequence_banks, in the driver part (0x80055E6C on); init_audio_subsystem, its caller, lies in the part above it |
| 0x8005A4B8 | shut_down_spu_audio | audio/stop_audio_playback.c | agreed | stop_audio_playback is its only caller |
| 0x8005ACD0 | set_sound_flag_update_suppression | audio/drain_ready_sound_voice_flags.c | agreed | audio_voice_drain_suppressed |
| 0x8005B300 | flush_pending_sound_voice_flags | audio/drain_ready_sound_voice_flags.c | agreed | calls drain_ready_sound_voice_flags |
| 0x8005B320 | enable_spu_reverb | audio/spu/reverb.c | agreed | run 0x8005B320-0x8005B3D8, all of it reverb |
| 0x8005B348 | audio_disable_reverb | audio/spu/reverb.c | agreed | run 0x8005B320-0x8005B3D8, all of it reverb |
| 0x8005B378 | set_audio_bank | audio/spu/reverb.c | order | sets the reverb mode, stands in that run |
| 0x8005B3D8 | set_reverb_depth | audio/spu/reverb.c | agreed | run 0x8005B320-0x8005B3D8, all of it reverb |
| 0x8005C808 | read_sequence_tempo_step | audio/sequence/sequence_tempo.c | agreed | run 0x8005C808-0x8005C818 |
| 0x8005C818 | audio_set_all_track_tempo_steps | audio/sequence/sequence_tempo.c | agreed | run 0x8005C808-0x8005C818 |
| 0x8005C858 | read_audio_channel_control | audio/sequence/audio_apply_channel_control.c | order | first of that run, out of the mixed is_frame_packet_arena_overflowed.c |
| 0x8005C88C | set_audio_channel_volume_control | audio/sequence/audio_apply_channel_control.c | agreed | run 0x8005C858-0x8005C94C on audio_channel_controls |
| 0x8005C8B8 | audio_get_channel_pan | audio/sequence/audio_apply_channel_control.c | agreed | run 0x8005C858-0x8005C94C on audio_channel_controls |
| 0x8005C8EC | set_audio_channel_pan_control | audio/sequence/audio_apply_channel_control.c | agreed | run 0x8005C858-0x8005C94C on audio_channel_controls |
| 0x8005C918 | audio_get_channel_pitch_bend | audio/sequence/audio_apply_channel_control.c | agreed | run 0x8005C858-0x8005C94C on audio_channel_controls |
| 0x8005C94C | audio_set_channel_pitch_bend_value | audio/sequence/audio_apply_channel_control.c | agreed | run 0x8005C858-0x8005C94C on audio_channel_controls |
| 0x8005C980 | func_8005C980 | audio/driver_entry_points.c | position | empty, nobody calls it; before the five thin entries in one unbroken run |
| 0x8005C988 | func_8005C988 | audio/driver_entry_points.c | position | empty, nobody calls it; before the five thin entries in one unbroken run |
| 0x8005C990 | func_8005C990 | audio/driver_entry_points.c | position | empty, nobody calls it; before the five thin entries in one unbroken run |
| 0x8005C998 | func_8005C998 | audio/driver_entry_points.c | position | empty, nobody calls it; before the five thin entries in one unbroken run |
| 0x8005C9A0 | func_8005C9A0 | audio/driver_entry_points.c | position | empty, nobody calls it; before the five thin entries in one unbroken run |
| 0x8005C9A8 | set_spu_master_volume_pair | audio/driver_entry_points.c | order | run 0x8005C980-0x8005CA4C, the last game code before the library: five thin entries of the driver |
| 0x8005C9D4 | reset_and_release_audio_sequence_banks | audio/driver_entry_points.c | order | run 0x8005C980-0x8005CA4C, the last game code before the library: five thin entries of the driver |
| 0x8005C9F4 | submit_audio_driver_byte_command | audio/driver_entry_points.c | order | run 0x8005C980-0x8005CA4C, the last game code before the library: five thin entries of the driver |
| 0x8005CA1C | submit_audio_driver_scaled_pair | audio/driver_entry_points.c | order | run 0x8005C980-0x8005CA4C, the last game code before the library: five thin entries of the driver |
| 0x8005CA4C | dispatch_audio_driver_halfword_flags | audio/driver_entry_points.c | order | run 0x8005C980-0x8005CA4C, the last game code before the library: five thin entries of the driver |
