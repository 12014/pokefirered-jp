#include "global.h"

#if DEBUG
static u16 sDebugValues[8];

void Debug_SetValue(u16 value, u16 index)
{
    sDebugValues[index] = value;
}

u16 Debug_GetValue(u16 index)
{
    return sDebugValues[index];
}
#endif
