#include "common.h"
#include "engine/audio/sequence.h"
#include "slus/data.h"
#include "slus/audio_sequence_state_data.h"




extern s32 audio_sequence_format[4];

/* Advances active entities' tick accumulators and processes actions when their delays expire. */
s32 audio_tick_sequence_tracks(void)
{
    unsigned int entity_index;
    SequenceTrack *entity;
    s32 tick_total;
    s32 delay_ticks;
    s32 step_or_count;

    entity_index = 0;
    if (audio_sequence_track_count[0] == 0) {
        return 0;
    }
    do {
        entity = &audio_sequence_tracks[entity_index];
        if (entity->track_finished == 0) {
            step_or_count = (u16)entity->tick_step;
            tick_total = entity->unk_3C;
            tick_total = tick_total + step_or_count;
            entity->unk_3C = tick_total;
            if ((unsigned int)tick_total >= 0x100) {
                delay_ticks = entity->unk_10;
                entity->unk_3C = tick_total & 0xFF;
                if (delay_ticks == 0) {
                    do {
                        if (audio_sequence_format[0] != 2) {
                            dispatch_sequence_event(entity);
                            if (entity->track_finished != 0) {
                                break;
                            }
                            entity->unk_10 = read_base_128_vlq(entity);
                        } else if ((audio_read_compact_sequence_event(entity) & 0xFF) == 0) {
                            if (entity->track_finished != 0) {
                                break;
                            }
                            entity->unk_10 = read_base_128_vlq(entity);
                        } else if (entity->track_finished != 0) {
                            break;
                        }
                        if (entity->unk_10 != 0 && audio_sequence_timing_word[0] != 0) {
                            scale_value_with_remainder(entity);
                        }
                    } while (entity->unk_10 == 0);
                    if (entity->unk_10 != 0) {
                        entity->unk_10 -= 1;
                    }
                } else {
                    entity->unk_10 = delay_ticks - 1;
                }
            }
        }
        step_or_count = audio_sequence_track_count[0];
        entity_index++;
    } while (entity_index < (unsigned int)step_or_count);
    return 0;
}
