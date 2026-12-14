#include <dolphin/gx.h>
#include <aurora/aurora.h>

#ifdef __cplusplus
extern "C" {
#endif
bool doshin_capture_efb(void);
void doshin_copy_card_icon(void* data);
void GXPeekARGB(u16 x, u16 y, u32* color);
#ifdef __cplusplus
}
#endif
