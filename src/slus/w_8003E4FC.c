#include "modules/control_cd.h"
#include "engine/scene/cd_state.h"
#include "engine/cd.h"
#include "slus.h"
#include "engine/cd_commands.h"

typedef struct EventSource_8003E4FC {
    s32 field0;
    void *field4;
} EventSource_8003E4FC;

/* Dispatch supported event codes and update the associated event state. */
s32 Control_CD(s32 event_code, void *event_data, void *payload)
{
    s32 result;

    switch (event_code & 0xFF) {
    case 0:
        return enqueue_cd_command_record(0, 0, 0);
    case CdlSetloc:
    case CdlReset:
        return enqueue_cd_command_record((u8)event_code, event_data, 0);
    case CD_QUEUE_CALLBACK:
        return enqueue_cd_command_record(CD_QUEUE_CALLBACK, event_data, payload);
    case CdlReadN:
    case 0xFE:
        cd_event_payload = ((EventSource_8003E4FC *)event_data)->field4;
        return enqueue_cd_command_record((u8)event_code, event_data, payload);
    case CdlPause:
    case 0xFC:
        return enqueue_cd_command_record((u8)event_code, 0, 0);
    case CdlSetfilter:
        cd_retry_counters_pending = 0;
        if (event_data == 0) {
            return enqueue_cd_command_record(CdlSetfilter, 0, payload);
        }
        enqueue_cd_command_record(CdlSetfilter, 0, payload);
        enqueue_cd_command_record(CdlSetloc, event_data, 0);
        result = enqueue_cd_command_record(CdlReadS, event_data, 0);
        cd_event_payload = event_data;
        return result;
    case CdlSetmode:
        return enqueue_cd_command_record(CdlSetmode, 0, payload);
    case CdlSeekL:
        enqueue_cd_command_record(CdlSetloc, event_data, 0);
        return enqueue_cd_command_record(CdlSeekL, event_data, 0);
    case CdlReadS:
        return enqueue_cd_command_record(CdlReadS, event_data, 0);
    case CdlNop:
    case CdlForward:
    case CdlStop:
    case CdlMute:
    case CdlDemute:
    case CdlGetparam:
    case CdlGetlocL:
    case CdlGetlocP:
    case 18:
    case CdlGetTN:
    case CdlSeekP:
        /* Known event codes that queue no command. */
        return 0;
    }
    return 0;
}
