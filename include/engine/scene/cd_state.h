#ifndef SLUS_CD_STATE_H
#define SLUS_CD_STATE_H
#include "common.h"

/* CdSync/CdControl may write eight bytes; location recovery saves word zero. */
/* UNION: query_validated_cd_sector_with_retry saves, clears and restores the first word of cd_command_result and reads
 * byte 0 of the same buffer as the position's minute; the queue handlers read byte 0 as the drive status. */
typedef union {
    u32 recovery_prefix;
    u8 bytes[8];
} SlusCdResult;

extern SlusCdResult cd_command_result;
extern u8 cd_verify_read_tail;
extern u16 cd_read_tail_failures;
extern u16 cd_stream_status_latch;
extern s32 cd_read_sync_result;
extern u32 cd_last_requested_location;
extern u32 *cd_read_tail_word_address;
extern u8 cd_command_read_index;
extern u8 cd_command_mode_byte;
/* cd_command_phase[0], of the first entry of the queue. */
enum CdCommandPhase {
    CD_PHASE_IDLE = 0xFF, /* Process the head entry, sending a drive command if needed. */
    CD_PHASE_SENT = 1     /* Check completion or skip a dropped entry. */
};
/* Byte 0 is the phase. Byte 1 is cd_command_mode_byte, which the queue sets by that name and hands to CdlSetmode by this one. */
extern u8 cd_command_phase[2];
#endif
