#ifndef DOSHIN_PC_PLATFORM_H
#define DOSHIN_PC_PLATFORM_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef VERSION_PAL
#define DOSHIN_HZ 50
#else
#define DOSHIN_HZ 60
#endif

struct PADStatus;
extern bool doshin_uncapped;
void doshin_debug_init(void);
void doshin_debug_shutdown(void);
void doshin_debug_frame(unsigned frame);
void doshin_count_update(void);
void doshin_read_pad(struct PADStatus* pads);
void doshin_script_pad(struct PADStatus* pads);
void doshin_capture(void);
int doshin_main(void);
void doshin_init_input(void);
bool doshin_reset_pressed(void);
void doshin_quit(void);

#ifdef __cplusplus
}
#endif

#endif
