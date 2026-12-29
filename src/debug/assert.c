#include "global.h"

#if DEBUG
#include "debug.h"
#include "main.h"

#ifndef NDEBUG
void AGBPutc(char c);
void AGBPrint(const char *text);
void AGBPrintFlush(void);
#else
#define AGBPutc(c)
#define AGBPrint(text)
#define AGBPrintFlush()
#endif

static void VBlankCB_Assert(void)
{
    AGBPrintFlush();
}

void Debug_Assert(const char *file, u32 line, const char *expression)
{
    u32 divisor;
    u32 digit;
    bool32 started;
    u32 i;

    REG_WAITCNT = WAITCNT_PREFETCH_ENABLE | WAITCNT_WS0_N_8 | WAITCNT_SRAM_8;
    SetVBlankCallback(VBlankCB_Assert);
    AGBPrintInit();
    AGBPrint("!!!Assert!!! ");
    AGBPrint(file);
    AGBPutc('(');
    divisor = 10000;
    started = FALSE;
    do
    {
        digit = line / divisor;
        if (digit != 0)
            started = TRUE;
        if (started)
            AGBPutc('0' + digit);
        line -= divisor * digit;
        divisor /= 10;
    } while (divisor != 0);
    AGBPrint("):");
    AGBPrint(expression);
    AGBPrint("\r\n");
    for (i = 0; i < 10; i++)
        VBlankIntrWait();
    AGB_ASSERT_EX(0, "assert.c", 87);
}
#endif
