#include "global.h"

#if DEBUG
#include "gflib.h"
#include "coins.h"
#include "debug.h"
#include "digit_obj_util.h"
#include "overworld.h"
#include "pokemon_jump.h"
#include "pokemon_special_anim.h"
#include "slot_machine.h"
#include "task.h"
#include "union_room_chat.h"
#include "constants/items.h"
#include "constants/moves.h"

static void CB2_DigitObjTest(void);
static void Task_DigitObjTest(u8 taskId);

#define TAG_DIGITS      10000
#define TAG_DIGITS_TALL 10001

static const struct CompressedSpriteSheet sDigits = {gMinigameDigits_Gfx, 0, TAG_DIGITS};
static const struct CompressedSpriteSheet sDigitsTall = {gMinigameDigitsTall_Gfx, 0, TAG_DIGITS_TALL};
static const struct SpritePalette sDigitsPalette = {gMinigameDigits_Pal, 1564};
static const struct DigitObjUtilTemplate sDigitTemplates[] =
{
    { STR_CONV_MODE_LEFT_ALIGN, ST_OAM_SQUARE, ST_OAM_SIZE_0, 0, 5, 8, 20, 20, {.compressed = &sDigits}, &sDigitsPalette },
    { STR_CONV_MODE_RIGHT_ALIGN, ST_OAM_V_RECTANGLE, ST_OAM_SIZE_0, 0, 5, 8, 80, 100, {.compressed = &sDigitsTall}, &sDigitsPalette },
    { STR_CONV_MODE_LEADING_ZEROS, ST_OAM_SQUARE, ST_OAM_SIZE_0, 0, 5, 8, 140, 40, {.compressed = &sDigits}, &sDigitsPalette },
};

void Debug_ApplyGameBoyTint(void)
{
    TintPalette_GrayScale2(gPlttBufferFaded, PLTT_BUFFER_SIZE);
}

static void UNUSED Task_DebugInvertedTint(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (data[0])
    {
    case 0:
        if (++data[2] & 1)
        {
            data[1]++;
            CopyPaletteInvertedTint(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_BUFFER_SIZE, data[1]);
            if (data[1] == 16)
                data[0]++;
        }
        break;
    case 1:
        if (JOY_NEW(L_BUTTON))
            data[0]++;
        break;
    case 2:
        if (++data[2] & 1)
        {
            data[1]--;
            CopyPaletteInvertedTint(gPlttBufferUnfaded, gPlttBufferFaded, PLTT_BUFFER_SIZE, data[1]);
            if (data[1] == 0)
                data[0]++;
        }
        break;
    case 3:
        if (JOY_NEW(L_BUTTON))
            data[0] = 0;
        if (JOY_NEW(R_BUTTON))
            DestroyTask(taskId);
        break;
    }
}

void Debug_TestLevelUp(void)
{
    Debug_SetItemAnimCloseness(0);
    StartUseItemAnim_Normal(0, ITEM_RARE_CANDY, CB2_ReturnToField);
}

void Debug_TestHealHP(void)
{
    Debug_SetItemAnimCloseness(3);
    StartUseItemAnim_Normal(0, ITEM_POTION, CB2_ReturnToField);
}

void Debug_TestForgetMove(void)
{
    StartUseItemAnim_ForgetMoveAndLearnTMorHM(0, ITEM_TM01, MOVE_CROSS_CHOP, CB2_ReturnToField);
}

void Debug_TestChat(void)
{
    EnterUnionRoomChat();
}

void Debug_TestSlotMachine(void)
{
    SetCoins(1000);
    PlaySlotMachine(5, CB2_ReturnToField);
}

void Debug_TestDigitObj(void)
{
    SetMainCallback2(CB2_DigitObjTest);
}

static void CB2_DigitObjTest(void)
{
    switch (gMain.state)
    {
    case 0:
        BlendPalettes(PALETTES_ALL, 16, RGB_WHITE);
        ResetTasks();
        ResetSpriteData();
        FreeAllSpritePalettes();
        CreateTask(Task_DigitObjTest, 0);
        gMain.state++;
        break;
    case 1:
        RunTasks();
        AnimateSprites();
        BuildOamBuffer();
        UpdatePaletteFade();
        if (!FuncIsActiveTask(Task_DigitObjTest))
        {
            BeginNormalPaletteFade(PALETTES_ALL, -1, 0, 16, RGB_BLACK);
            gMain.state++;
        }
        break;
    case 2:
        UpdatePaletteFade();
        if (!gPaletteFade.active)
            SetMainCallback2(CB2_ReturnToField);
        break;
    }
}

#define tState    data[0]
#define tNumber   data[1]
#define tCount    data[2]
#define tPrevNum  data[3]
#define tHidden   data[5]

static void Task_DigitObjTest(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    switch (tState)
    {
    case 0:
        if (!DigitObjUtil_Init(ARRAY_COUNT(sDigitTemplates)))
            DestroyTask(taskId);
        else
            tState++;
        break;
    case 1:
        if (JOY_NEW(A_BUTTON) && tCount < (s32)ARRAY_COUNT(sDigitTemplates))
        {
            if (!DigitObjUtil_CreatePrinter(tCount, tNumber, &sDigitTemplates[tCount]))
                DestroyTask(taskId);
            tCount++;
            tHidden = FALSE;
        }
        if (JOY_NEW(SELECT_BUTTON))
        {
            tHidden ^= 1;
            DigitObjUtil_HideOrShow(tCount - 1, tHidden);
        }
        if (JOY_NEW(B_BUTTON))
        {
            if (tCount > 0)
            {
                tCount--;
                DigitObjUtil_DeletePrinter(tCount);
                tHidden = FALSE;
                if (tCount == 0)
                {
                    DigitObjUtil_Free();
                    tState = 0;
                }
            }
            else
            {
                tState++;
            }
        }
        else
        {
            tPrevNum = tNumber;
            if (JOY_HELD(DPAD_UP))
                tNumber++;
            if (JOY_HELD(DPAD_DOWN))
                tNumber--;
            if (tPrevNum != tNumber)
                DigitObjUtil_PrintNumOn(tCount - 1, tNumber);
        }
        break;
    case 2:
        DigitObjUtil_Free();
        DestroyTask(taskId);
        break;
    }
}

#undef tState
#undef tNumber
#undef tCount
#undef tPrevNum
#undef tHidden

void Debug_ResetJumpRecords(void)
{
    ResetPokemonJumpRecords();
}
#endif
