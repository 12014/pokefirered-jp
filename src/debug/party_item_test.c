#include "global.h"

#if DEBUG
#include "gflib.h"
#include "data.h"
#include "debug.h"
#include "event_object_lock.h"
#include "help_system.h"
#include "item.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "random.h"
#include "script.h"
#include "strings.h"
#include "task.h"
#include "constants/items.h"
#include "constants/songs.h"

#define NUM_COLUMNS 3

struct DebugPartyMon
{
    s16 species;
    s8 level;
    bool8 changed;
};

static EWRAM_DATA struct DebugPartyMon sParty[PARTY_SIZE] = {};

static void Task_HandlePartyInput(u8 taskId);
static void ExitPartyEditor(u8 taskId);
static void DrawParty(u8 taskId);
static void ChangeMon(u8 taskId, s8 delta);
static void PrintSpecies(u8 slot, u8 windowId);
static void PrintGender(u8 slot, u8 windowId);
static void PrintLevel(u8 slot, u8 windowId);
static void MovePartyCursor(u8 windowId, u8 oldPos, u8 newPos);
static void ChangeSpecies(u8 slot, s8 delta);
static void ChangeGender(u8 slot);
static void ChangeLevel(u8 slot, s8 delta);

static const struct WindowTemplate sPartyWindow = { 0, 1, 1, 12, 12, 15, 8 };
static const u8 sCursorX[] = { 0, 48, 64 };

#define tWindowId data[0]
#define tCursor   data[1]

void Task_DebugEditParty(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    gHelpSystemEnabled = FALSE;
    tCursor = 0;
    tWindowId = AddWindow(&sPartyWindow);
    SetStdWindowBorderStyle(tWindowId, FALSE);
    DrawParty(taskId);
    MovePartyCursor(tWindowId, 0, 0);
    gTasks[taskId].func = Task_HandlePartyInput;
}

static void Task_HandlePartyInput(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    if (JOY_NEW(DPAD_UP))
    {
        if (tCursor >= NUM_COLUMNS)
        {
            PlaySE(SE_SELECT);
            MovePartyCursor(tWindowId, tCursor, tCursor - NUM_COLUMNS);
            tCursor -= NUM_COLUMNS;
        }
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        if (tCursor < (PARTY_SIZE - 1) * NUM_COLUMNS)
        {
            PlaySE(SE_SELECT);
            MovePartyCursor(tWindowId, tCursor, tCursor + NUM_COLUMNS);
            tCursor += NUM_COLUMNS;
        }
    }
    else if (JOY_NEW(DPAD_LEFT))
    {
        if ((s16)(tCursor % NUM_COLUMNS) != 0)
        {
            PlaySE(SE_SELECT);
            MovePartyCursor(tWindowId, tCursor, tCursor - 1);
            tCursor--;
        }
    }
    else if (JOY_NEW(DPAD_RIGHT))
    {
        if ((s16)(tCursor % NUM_COLUMNS) != NUM_COLUMNS - 1)
        {
            PlaySE(SE_SELECT);
            MovePartyCursor(tWindowId, tCursor, tCursor + 1);
            tCursor++;
        }
    }
    else if (JOY_NEW(L_BUTTON))
        ChangeMon(taskId, -10);
    else if (JOY_NEW(R_BUTTON))
        ChangeMon(taskId, 10);
    else if (JOY_NEW(A_BUTTON))
        ChangeMon(taskId, 1);
    else if (JOY_NEW(B_BUTTON))
        ChangeMon(taskId, -1);
    else if (JOY_NEW(START_BUTTON))
    {
        PlaySE(SE_SELECT);
        ExitPartyEditor(taskId);
    }
}

static void ExitPartyEditor(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    struct Pokemon temp;
    u8 i, j;

    for (i = 0; i < PARTY_SIZE - 1; i++)
    {
        for (j = i + 1; j < PARTY_SIZE; j++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) == SPECIES_NONE)
            {
                memcpy(&temp, &gPlayerParty[i], sizeof(temp));
                memcpy(&gPlayerParty[i], &gPlayerParty[j], sizeof(temp));
                memcpy(&gPlayerParty[j], &temp, sizeof(temp));
            }
        }
    }
    CalculatePlayerPartyCount();
    if (gPlayerPartyCount == 0)
    {
        CreateMon(&gPlayerParty[0], SPECIES_BULBASAUR, 10, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
        gPlayerPartyCount = 1;
    }
    gHelpSystemEnabled = TRUE;
    ClearStdWindowAndFrameToTransparent(tWindowId, TRUE);
    RemoveWindow(tWindowId);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

static void DrawParty(u8 taskId)
{
    s16 *data = gTasks[taskId].data;
    u8 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        sParty[i].species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        if (sParty[i].species != SPECIES_NONE)
        {
            sParty[i].level = GetMonData(&gPlayerParty[i], MON_DATA_LEVEL);
            PrintSpecies(i, tWindowId);
            PrintGender(i, tWindowId);
            PrintLevel(i, tWindowId);
        }
        else
        {
            sParty[i].level = 1;
        }
        sParty[i].changed = FALSE;
    }
    CopyWindowToVram(tWindowId, COPYWIN_FULL);
}

static void ChangeMon(u8 taskId, s8 delta)
{
    s16 *data = gTasks[taskId].data;
    u8 slot = tCursor / NUM_COLUMNS;

    PlaySE(SE_SELECT);
    switch ((s16)(tCursor % NUM_COLUMNS))
    {
    case 0:
        ChangeSpecies(slot, delta);
        break;
    case 1:
        ChangeGender(slot);
        break;
    default:
        ChangeLevel(slot, delta);
        break;
    }
    PrintSpecies(slot, tWindowId);
    PrintGender(slot, tWindowId);
    PrintLevel(slot, tWindowId);
    CopyWindowToVram(tWindowId, COPYWIN_GFX);
}

static void PrintSpecies(u8 slot, u8 windowId)
{
    FillWindowPixelRect(windowId, PIXEL_FILL(1), 8, slot * 16, 40, 16);
    AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gSpeciesNames[sParty[slot].species], 8, slot * 16, TEXT_SKIP_DRAW, NULL);
}

static void PrintGender(u8 slot, u8 windowId)
{
    u8 unknownGender[] = _("？");

    FillWindowPixelRect(windowId, PIXEL_FILL(1), 56, slot * 16, 8, 16);
    switch (GetMonGender(&gPlayerParty[slot]))
    {
    case MON_MALE:
        AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gText_MaleSymbol, 56, slot * 16, TEXT_SKIP_DRAW, NULL);
        break;
    case MON_FEMALE:
        AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gText_FemaleSymbol, 56, slot * 16, TEXT_SKIP_DRAW, NULL);
        break;
    default:
        AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, unknownGender, 56, slot * 16, TEXT_SKIP_DRAW, NULL);
        break;
    }
}

static void PrintLevel(u8 slot, u8 windowId)
{
    FillWindowPixelRect(windowId, PIXEL_FILL(1), 72, slot * 16, 24, 16);
    ConvertIntToDecimalStringN(gStringVar1, sParty[slot].level, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gStringVar1, 72, slot * 16, TEXT_SKIP_DRAW, NULL);
}

static void MovePartyCursor(u8 windowId, u8 oldPos, u8 newPos)
{
    u8 width = GetMenuCursorDimensionByFont(FONT_NORMAL_COPY_1, 0);
    u8 height = GetMenuCursorDimensionByFont(FONT_NORMAL_COPY_1, 1);

    FillWindowPixelRect(windowId, PIXEL_FILL(1), sCursorX[(u8)(oldPos % NUM_COLUMNS)], (u8)(oldPos / NUM_COLUMNS) * 16, width, height);
    AddTextPrinterParameterized(windowId, FONT_NORMAL_COPY_1, gText_SelectorArrow2, sCursorX[(u8)(newPos % NUM_COLUMNS)],
                                (u8)(newPos / NUM_COLUMNS) * 16, TEXT_SPEED_INSTANT, NULL);
}

static void ChangeSpecies(u8 slot, s8 delta)
{
    sParty[slot].species += delta;
    if (sParty[slot].species > NUM_SPECIES - 2)
        sParty[slot].species -= NUM_SPECIES - 1;
    if (sParty[slot].species < 0)
        sParty[slot].species += NUM_SPECIES - 1;
    CreateMon(&gPlayerParty[slot], sParty[slot].species, sParty[slot].level, USE_RANDOM_IVS, FALSE, 0, OT_ID_PLAYER_ID, 0);
    sParty[slot].changed = TRUE;
}

static u8 ToggleGender(u8 slot)
{
    u16 species = GetMonData(&gPlayerParty[slot], MON_DATA_SPECIES);
    u8 gender = GetMonGender(&gPlayerParty[slot]);
    u8 newGender = gSpeciesInfo[species].genderRatio;
    u32 personality;

    if (newGender == MON_MALE || newGender == MON_FEMALE || newGender == MON_GENDERLESS)
        return GetMonGender(&gPlayerParty[slot]);
    switch (gender)
    {
    case MON_MALE:
        newGender = MON_FEMALE;
        break;
    case MON_FEMALE:
        newGender = MON_MALE;
        break;
    default:
        return MON_MALE;
    }

    do
    {
        personality = Random();
        personality |= Random() << 16;
    } while (GetGenderFromSpeciesAndPersonality(species, personality) != newGender);

    GetMonData(&gPlayerParty[slot], MON_DATA_IVS);
    CreateMon(&gPlayerParty[slot], sParty[slot].species, sParty[slot].level, USE_RANDOM_IVS, TRUE, personality, OT_ID_PLAYER_ID, 0);
    return newGender;
}

static void ChangeGender(u8 slot)
{
    if (sParty[slot].species != SPECIES_NONE)
        ToggleGender(slot);
}

static void ChangeLevel(u8 slot, s8 delta)
{
    if (sParty[slot].species != SPECIES_NONE)
    {
        sParty[slot].level += delta;
        if (sParty[slot].level > MAX_LEVEL)
            sParty[slot].level = 1;
        if (sParty[slot].level < 1)
            sParty[slot].level = MAX_LEVEL;
        SetMonData(&gPlayerParty[slot], MON_DATA_EXP, &gExperienceTables[gSpeciesInfo[sParty[slot].species].growthRate][sParty[slot].level]);
        CalculateMonStats(&gPlayerParty[slot]);
    }
}

#undef tWindowId
#undef tCursor

static void Task_ShowItemPrompt(u8 taskId);
static void Task_ChooseItem(u8 taskId);
static void Task_ChooseQuantity(u8 taskId);
static void Task_ExitItemTest(u8 taskId);

static const u8 sText_WhichItem[] = _("どの どうぐを えらびますか？");
static const u8 sText_HowMany[] = _("いくつですか？");
static const struct WindowTemplate sItemWindow = { 0, 1, 15, 28, 4, 15, 8 };

#define tWindowId data[0]
#define tItemId   data[1]
#define tQuantity data[2]

void DebugMenu_GiveItem(void)
{
    u8 taskId = CreateTask(Task_ShowItemPrompt, 0);

    gTasks[taskId].tItemId = ITEM_MASTER_BALL;
    gTasks[taskId].tQuantity = 1;
    gTasks[taskId].tWindowId = AddWindow(&sItemWindow);
    SetStdWindowBorderStyle(gTasks[taskId].tWindowId, FALSE);
}

static void PrintItemAndQuantity(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    FillWindowPixelRect(tWindowId, PIXEL_FILL(1), 0, 16, 208, 16);
    ConvertIntToDecimalStringN(gStringVar1, tItemId, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, gStringVar1, 32, 16, TEXT_SKIP_DRAW, NULL);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, ItemId_GetName(tItemId), 64, 16, TEXT_SKIP_DRAW, NULL);
    ConvertIntToDecimalStringN(gStringVar1, tQuantity, STR_CONV_MODE_RIGHT_ALIGN, 3);
    AddTextPrinterParameterized(tWindowId, FONT_NORMAL_COPY_1, gStringVar1, 144, 16, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(tWindowId, COPYWIN_FULL);
}

static void Task_ShowItemPrompt(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    SetStdWindowBorderStyle(task->tWindowId, TRUE);
    AddTextPrinterParameterized(task->tWindowId, FONT_NORMAL_COPY_1, sText_WhichItem, 0, 0, TEXT_SKIP_DRAW, NULL);
    PrintItemAndQuantity(taskId);
    task->func = Task_ChooseItem;
}

static bool8 AdjustItemValue(s16 *value, s16 max)
{
    if (JOY_REPT(DPAD_UP))
    {
        if (++*value > max)
            *value -= max;
        return TRUE;
    }
    else if (JOY_REPT(DPAD_DOWN))
    {
        if (--*value <= 0)
            *value += max;
        return TRUE;
    }
    else if (JOY_REPT(DPAD_LEFT))
    {
        *value -= 10;
        if (*value <= 0)
            *value = max;
        return TRUE;
    }
    else if (JOY_REPT(DPAD_RIGHT))
    {
        *value += 10;
        if (*value > max)
            *value = 1;
        return TRUE;
    }
    return FALSE;
}

static void Task_ChooseItem(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (JOY_NEW(A_BUTTON))
    {
        FillWindowPixelRect(task->tWindowId, PIXEL_FILL(1), 0, 0, 208, 16);
        AddTextPrinterParameterized(task->tWindowId, FONT_NORMAL_COPY_1, sText_HowMany, 0, 0, TEXT_SPEED_INSTANT, NULL);
        task->func = Task_ChooseQuantity;
    }
    else if (JOY_NEW(B_BUTTON))
        task->func = Task_ExitItemTest;
    else if (AdjustItemValue(&task->tItemId, ITEMS_COUNT - 1) == TRUE)
        PrintItemAndQuantity(taskId);
}

static void Task_ChooseQuantity(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    if (JOY_NEW(A_BUTTON))
    {
        if (AddBagItem(task->tItemId, task->tQuantity) == TRUE)
            PlaySE(SE_SELECT);
        task->func = Task_ShowItemPrompt;
    }
    else if (JOY_NEW(B_BUTTON))
        task->func = Task_ShowItemPrompt;
    else if (AdjustItemValue(&task->tQuantity, 99) == TRUE)
        PrintItemAndQuantity(taskId);
}

static void Task_ExitItemTest(u8 taskId)
{
    ClearDialogWindowAndFrame(gTasks[taskId].tWindowId, TRUE);
    RemoveWindow(gTasks[taskId].tWindowId);
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}

void Task_DebugFillBag(u8 taskId)
{
    u16 i = 0;
    bool8 full[NUM_BAG_POCKETS] = {FALSE};

    ClearBag();
    full[POCKET_KEY_ITEMS - 1] = TRUE;
    AddBagItem(ITEM_TM_CASE, 999);
    AddBagItem(ITEM_BERRY_POUCH, 999);
    for (; i < ITEMS_COUNT; i++)
    {
        if (ItemId_GetId(i) != ITEM_NONE)
        {
            if (full[GetPocketByItemId(i) - 1] != TRUE && !AddBagItem(i, 999))
                full[GetPocketByItemId(i) - 1] = TRUE;
            if (full[POCKET_ITEMS - 1] == TRUE
             && full[POCKET_KEY_ITEMS - 1] == TRUE
             && full[POCKET_POKE_BALLS - 1] == TRUE
             && full[POCKET_TM_CASE - 1] == TRUE
             && full[POCKET_BERRY_POUCH - 1] == TRUE)
                break;
        }
    }
    ClearPlayerHeldMovementAndUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    DestroyTask(taskId);
}
#endif
