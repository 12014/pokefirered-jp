#include "global.h"

#if DEBUG
#include "gflib.h"
#include "berry_crush.h"
#include "battle_main.h"
#include "debug.h"
#include "data.h"
#include "constants/items.h"
#include "constants/species.h"
#include "event_data.h"
#include "help_system.h"
#include "item.h"
#include "list_menu.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokedex.h"
#include "pokemon_summary_screen.h"
#include "scanline_effect.h"
#include "script.h"
#include "strings.h"
#include "task.h"
#include "constants/battle.h"
#include "constants/songs.h"

extern const u8 gText_Toxic[];
extern const u8 gText_OK[];

enum
{
    PARAM_SPECIES,
    PARAM_LEVEL,
    PARAM_EXP,
    PARAM_OT_ID,
    PARAM_PERSONALITY,
    PARAM_GENDER,
    PARAM_NATURE,
    PARAM_MOVE1,
    PARAM_MOVE2,
    PARAM_MOVE3,
    PARAM_MOVE4,
    PARAM_HELD_ITEM,
    PARAM_ABILITY_NUM,
    PARAM_HP_IV,
    PARAM_HP_EV,
    PARAM_ATK_IV,
    PARAM_ATK_EV,
    PARAM_DEF_IV,
    PARAM_DEF_EV,
    PARAM_SPEED_IV,
    PARAM_SPEED_EV,
    PARAM_SPATK_IV,
    PARAM_SPATK_EV,
    PARAM_SPDEF_IV,
    PARAM_SPDEF_EV,
    PARAM_COOL,
    PARAM_BEAUTY,
    PARAM_CUTE,
    PARAM_SMART,
    PARAM_TOUGH,
    PARAM_SHEEN,
    PARAM_FRIENDSHIP,
    PARAM_POKERUS,
    PARAM_IS_EGG,
    PARAM_STATUS,
    PARAM_POKEBALL,
    PARAM_MAX_HP,
    PARAM_ATK,
    PARAM_DEF,
    PARAM_SPEED,
    PARAM_SPATK,
    PARAM_SPDEF,
};

#define ROW_STATS_1 0xFE
#define ROW_STATS_2 0xFD
#define ROW_END     0xFF

struct IwasawaDebugMenu
{
    u8 unused[3];
    u8 taskId;
    u8 windowIds[4];
    u8 unused8[5];
    u8 listTaskId;
    u16 scroll;
    u16 row;
    struct ListMenuTemplate list;
};

struct MonEditor
{
    struct Pokemon mon;
    struct Pokemon original;
    u32 values[64];
    u32 oldValue;
    u8 windowId;
    u8 page;
    u8 row;
    u8 digit;
    u8 partyIndex;
    u8 text[0x201];
    u16 bg0[0x800];
    u16 bg1[0x800];
};

struct ParamRange
{
    u32 min;
    u32 max;
    u8 unused;
    u8 digits;
};

struct ParamInfo
{
    const u8 *label;
    const struct ParamRange *range;
};

struct ParamPage
{
    const u8 *rows;
    u8 count;
};

static EWRAM_DATA struct IwasawaDebugMenu *sMenu = NULL;
static EWRAM_DATA struct MonEditor *sEditor = NULL;

static void SetItemColors(u8 windowId, u32 itemId, u8 y);
static void Task_HandleMenuInput(u8 taskId);
static void Task_ShowRankings(u8 taskId);
static void Task_OpenEditor(u8 taskId);
static void Task_InitEditor(u8 taskId);
static void Task_DrawPage(u8 taskId);
static void Task_SelectParam(u8 taskId);
static void Task_EditParam(u8 taskId);
static void Task_WaitForButton(u8 taskId);
static void RecreateMon(void);
static void UpdateExp(void);
static void UpdateStats(void);
static void ApplyParams(bool8 add);
static void DrawCursor(u8 direction);
static void DrawPage(void);
static void DrawEditPage(void);
static void ChangeValue(u8 direction);
static void FormatNumber(u8 *dest, u32 value, u8 digits, u8 color);
static void CopyText(u8 *dest, const u8 *src, u8 size);

static const struct WindowTemplate sWindows[] =
{
    { 0, 1, 1, 10, 14, 15, 1 },
    DUMMY_WIN_TEMPLATE
};

ALIGNED(4) static const u8 sText_Pokemon[] = _("ポケモン");
ALIGNED(4) static const u8 sText_Unavailable[] = _("みれません");
static const u8 sText_Rankings[] = _("きのみランク");
static const u8 sText_Editor[] = _("ポケParaC");

static const struct ListMenuItem sMenuItems[] =
{
    { sText_Pokemon,     LIST_HEADER },
    { sText_Editor,      (u32)Task_OpenEditor },
    { sText_Rankings,    (u32)Task_ShowRankings },
    { sText_Unavailable, LIST_HEADER },
};

static const struct ListMenuTemplate sListTemplate =
{
    .items = sMenuItems,
    .itemPrintFunc = SetItemColors,
    .totalItems = ARRAY_COUNT(sMenuItems),
    .maxShowed = 6,
    .header_X = 2,
    .item_X = 8,
    .cursor_X = 1,
    .upText_Y = 2,
    .cursorPal = 1,
    .fillValue = 2,
    .cursorShadowPal = 3,
    .itemVerticalPadding = 1,
    .scrollMultiple = LIST_MULTIPLE_SCROLL_DPAD,
    .fontId = FONT_NORMAL,
};

static const u8 sText_Species[] = _("しゅるい");
static const struct ParamRange sRange_Species = { 1, 386, 0, 3 };
static const u8 sText_Level[] = _("レベル");
static const struct ParamRange sRange_Level = { 1, 100, 0, 3 };
static const u8 sText_Exp[] = _("けいけんち");
static const struct ParamRange sRange_Exp = { 1, 2000000, 0, 7 };
static const u8 sText_OtId[] = _("ID");
static const struct ParamRange sRange_OtId = { 0, 0xFFFFFFFF, 0, 10 };
static const u8 sText_Personality[] = _("こたい らんすう");
static const struct ParamRange sRange_Personality = { 0, 0xFFFFFFFF, 0, 10 };
static const u8 sText_Gender[] = _("せいべつ");
static const struct ParamRange sRange_Gender = { 0, 2, 0, 0xFF };
static const u8 sText_Nature[] = _("せいかく");
static const struct ParamRange sRange_Nature = { 0, 24, 0, 0xFF };
static const u8 sText_Move1[] = _("わざ1");
static const struct ParamRange sRange_Move1 = { 0, 354, 0, 3 };
static const u8 sText_Move2[] = _("わざ2");
static const struct ParamRange sRange_Move2 = { 0, 354, 0, 3 };
static const u8 sText_Move3[] = _("わざ3");
static const struct ParamRange sRange_Move3 = { 0, 354, 0, 3 };
static const u8 sText_Move4[] = _("わざ4");
static const struct ParamRange sRange_Move4 = { 0, 354, 0, 3 };
static const u8 sText_HeldItem[] = _("そうびどうぐ");
static const struct ParamRange sRange_HeldItem = { 0, 255, 0, 3 };
static const u8 sText_AbilityNum[] = _("とくせい");
static const struct ParamRange sRange_AbilityNum = { 0, 1, 0, 0xFF };
static const u8 sText_HpIv[] = _("HPrnd");
static const struct ParamRange sRange_HpIv = { 0, 31, 0, 2 };
static const u8 sText_HpEv[] = _("HPexp");
static const struct ParamRange sRange_HpEv = { 0, 255, 0, 3 };
static const u8 sText_AtkIv[] = _("こうげきrnd");
static const struct ParamRange sRange_AtkIv = { 0, 31, 0, 2 };
static const u8 sText_AtkEv[] = _("こうげきexp");
static const struct ParamRange sRange_AtkEv = { 0, 255, 0, 3 };
static const u8 sText_DefIv[] = _("ぼうぎょrnd");
static const struct ParamRange sRange_DefIv = { 0, 31, 0, 2 };
static const u8 sText_DefEv[] = _("ぼうぎょexp");
static const struct ParamRange sRange_DefEv = { 0, 255, 0, 3 };
static const u8 sText_SpeedIv[] = _("すばやさrnd");
static const struct ParamRange sRange_SpeedIv = { 0, 31, 0, 2 };
static const u8 sText_SpeedEv[] = _("すばやさexp");
static const struct ParamRange sRange_SpeedEv = { 0, 255, 0, 3 };
static const u8 sText_SpatkIv[] = _("とくこうrnd");
static const struct ParamRange sRange_SpatkIv = { 0, 31, 0, 2 };
static const u8 sText_SpatkEv[] = _("とくこうexp");
static const struct ParamRange sRange_SpatkEv = { 0, 255, 0, 3 };
static const u8 sText_SpdefIv[] = _("とくぼうrnd");
static const struct ParamRange sRange_SpdefIv = { 0, 31, 0, 2 };
static const u8 sText_SpdefEv[] = _("とくぼうexp");
static const struct ParamRange sRange_SpdefEv = { 0, 255, 0, 3 };
static const u8 sText_Cool[] = _("かっこよさ");
static const struct ParamRange sRange_Cool = { 0, 255, 0, 3 };
static const u8 sText_Beauty[] = _("うつくしさ");
static const struct ParamRange sRange_Beauty = { 0, 255, 0, 3 };
static const u8 sText_Cute[] = _("かわいさ");
static const struct ParamRange sRange_Cute = { 0, 255, 0, 3 };
static const u8 sText_Smart[] = _("かしこさ");
static const struct ParamRange sRange_Smart = { 0, 255, 0, 3 };
static const u8 sText_Tough[] = _("たくましさ");
static const struct ParamRange sRange_Tough = { 0, 255, 0, 3 };
static const u8 sText_Sheen[] = _("けづやのよさ");
static const struct ParamRange sRange_Sheen = { 0, 255, 0, 3 };
static const u8 sText_Friendship[] = _("なつきど");
static const struct ParamRange sRange_Friendship = { 0, 255, 0, 3 };
static const u8 sText_Pokerus[] = _("ポケルス");
static const struct ParamRange sRange_Pokerus = { 0, 255, 0, 3 };
static const struct ParamRange sRange_IsEgg = { 0, 1, 0, 0xFF };
static const u8 sText_Status[] = _("じょうたい");
static const struct ParamRange sRange_Status = { 0, 6, 0, 0xFF };
static const struct ParamRange sRange_Pokeball = { 1, 12, 0, 0xFF };

static const u8 sText_MaxHp[] = _("{COLOR BLUE}HP  ");
static const u8 sText_Atk[] = _("{COLOR BLUE}こうげき");
static const u8 sText_Def[] = _("{COLOR BLUE}ぼうぎょ");
static const u8 sText_Speed[] = _("{COLOR BLUE}すばやさ");
static const u8 sText_Spatk[] = _("{COLOR BLUE}とくこう");
static const u8 sText_Spdef[] = _("{COLOR BLUE}とくぼう");
static const u8 sText_On[] = _("ON");
static const u8 sText_Off[] = _("OFF");

static const struct ParamInfo sParams[] =
{
    [PARAM_SPECIES]      = { sText_Species,       &sRange_Species },
    [PARAM_LEVEL]        = { sText_Level,         &sRange_Level },
    [PARAM_EXP]          = { sText_Exp,           &sRange_Exp },
    [PARAM_OT_ID]        = { sText_OtId,          &sRange_OtId },
    [PARAM_PERSONALITY]  = { sText_Personality,   &sRange_Personality },
    [PARAM_GENDER]       = { sText_Gender,        &sRange_Gender },
    [PARAM_NATURE]       = { sText_Nature,        &sRange_Nature },
    [PARAM_MOVE1]        = { sText_Move1,         &sRange_Move1 },
    [PARAM_MOVE2]        = { sText_Move2,         &sRange_Move2 },
    [PARAM_MOVE3]        = { sText_Move3,         &sRange_Move3 },
    [PARAM_MOVE4]        = { sText_Move4,         &sRange_Move4 },
    [PARAM_HELD_ITEM]    = { sText_HeldItem,      &sRange_HeldItem },
    [PARAM_ABILITY_NUM]  = { sText_AbilityNum,    &sRange_AbilityNum },
    [PARAM_HP_IV]        = { sText_HpIv,          &sRange_HpIv },
    [PARAM_HP_EV]        = { sText_HpEv,          &sRange_HpEv },
    [PARAM_ATK_IV]       = { sText_AtkIv,         &sRange_AtkIv },
    [PARAM_ATK_EV]       = { sText_AtkEv,         &sRange_AtkEv },
    [PARAM_DEF_IV]       = { sText_DefIv,         &sRange_DefIv },
    [PARAM_DEF_EV]       = { sText_DefEv,         &sRange_DefEv },
    [PARAM_SPEED_IV]     = { sText_SpeedIv,       &sRange_SpeedIv },
    [PARAM_SPEED_EV]     = { sText_SpeedEv,       &sRange_SpeedEv },
    [PARAM_SPATK_IV]     = { sText_SpatkIv,       &sRange_SpatkIv },
    [PARAM_SPATK_EV]     = { sText_SpatkEv,       &sRange_SpatkEv },
    [PARAM_SPDEF_IV]     = { sText_SpdefIv,       &sRange_SpdefIv },
    [PARAM_SPDEF_EV]     = { sText_SpdefEv,       &sRange_SpdefEv },
    [PARAM_COOL]         = { sText_Cool,          &sRange_Cool },
    [PARAM_BEAUTY]       = { sText_Beauty,        &sRange_Beauty },
    [PARAM_CUTE]         = { sText_Cute,          &sRange_Cute },
    [PARAM_SMART]        = { sText_Smart,         &sRange_Smart },
    [PARAM_TOUGH]        = { sText_Tough,         &sRange_Tough },
    [PARAM_SHEEN]        = { sText_Sheen,         &sRange_Sheen },
    [PARAM_FRIENDSHIP]   = { sText_Friendship,    &sRange_Friendship },
    [PARAM_POKERUS]      = { sText_Pokerus,       &sRange_Pokerus },
    [PARAM_IS_EGG]       = { gText_EggNickname,   &sRange_IsEgg },
    [PARAM_STATUS]       = { sText_Status,        &sRange_Status },
    [PARAM_POKEBALL]     = { gText_PokeBalls,     &sRange_Pokeball },
};

static const u8 sPage1[] = { PARAM_SPECIES, PARAM_LEVEL, PARAM_EXP, PARAM_OT_ID, PARAM_PERSONALITY, PARAM_GENDER, PARAM_NATURE, ROW_END };
static const u8 sPage2[] = { PARAM_STATUS, PARAM_FRIENDSHIP, PARAM_POKERUS, PARAM_IS_EGG, PARAM_POKEBALL, ROW_END };
static const u8 sPage3[] = { PARAM_MOVE1, PARAM_MOVE2, PARAM_MOVE3, PARAM_MOVE4, PARAM_HELD_ITEM, PARAM_ABILITY_NUM, ROW_END };
static const u8 sPage4[] = { PARAM_HP_IV, PARAM_HP_EV, PARAM_ATK_IV, PARAM_ATK_EV, PARAM_DEF_IV, PARAM_DEF_EV, ROW_STATS_1, ROW_END };
static const u8 sPage5[] = { PARAM_SPEED_IV, PARAM_SPEED_EV, PARAM_SPATK_IV, PARAM_SPATK_EV, PARAM_SPDEF_IV, PARAM_SPDEF_EV, ROW_STATS_2, ROW_END };
static const u8 sPage6[] = { PARAM_COOL, PARAM_BEAUTY, PARAM_CUTE, PARAM_SMART, PARAM_TOUGH, PARAM_SHEEN, ROW_END };

static const struct ParamPage sPages[] =
{
    { sPage1, 5 },
    { sPage2, 5 },
    { sPage3, 6 },
    { sPage4, 6 },
    { sPage5, 6 },
    { sPage6, 6 },
};

static const struct
{
    const u8 *name;
    u32 status;
} sStatuses[] =
{
    { gText_OK,    STATUS1_NONE },
    { gText_Slp,   STATUS1_SLEEP_TURN(1) },
    { gText_Psn,   STATUS1_POISON },
    { gText_Brn,   STATUS1_BURN },
    { gText_Frz,   STATUS1_FREEZE },
    { gText_Par,   STATUS1_PARALYSIS },
    { gText_Toxic, STATUS1_TOXIC_POISON },
};

static const u8 sText_AddedParty[] = _("ポケモンを てもちに\nくわえました");
static const u8 sText_AddedBox[] = _("ポケモンを ボックスに\nくわえました");
static const u8 sText_Changed[] = _("ポケモンの パラメータを\nかきかえました");

ALIGNED(4) static const u8 sColors[] = { 1, 2, 3 };
static const struct BgTemplate sBgs[] =
{
    { .bg = 0, .charBaseIndex = 2, .mapBaseIndex = 30 },
    { .bg = 1, .mapBaseIndex = 29, .priority = 1 },
};
static const struct WindowTemplate sEditorWindow = { 1, 1, 3, 28, 16, 15, 1 };

static void SetItemColors(u8 windowId, u32 itemId, u8 y)
{
    if (itemId == LIST_HEADER)
        ListMenuOverrideSetColors(9, 2, 8);
    else
        ListMenuOverrideSetColors(1, 2, 3);
}

static bool32 Unused_ReturnFalse(void)
{
    return FALSE;
}

void DebugMenu_Iwasawa(void)
{
    u8 i = 0;

    LoadStdWindowFrameGfx();
    sMenu = AllocZeroed(sizeof(*sMenu));
    for (; i < ARRAY_COUNT(sMenu->windowIds); i++)
        sMenu->windowIds[i] |= WINDOW_NONE;
    sMenu->list = sListTemplate;
    gSpecialVar_0x8004 = 0;
    gSpecialVar_0x8005 = 0;
    gSpecialVar_0x8006 = 0;
    sMenu->taskId = CreateTask(Task_HandleMenuInput, 0xFF);
    sMenu->windowIds[0] = AddWindow(&sWindows[0]);
    sMenu->list.windowId = sMenu->windowIds[0];
    sMenu->row = 1;
    SetStdWindowBorderStyle(sMenu->windowIds[0], FALSE);
    sMenu->listTaskId = ListMenuInit(&sMenu->list, sMenu->scroll, sMenu->row);
    PutWindowTilemap(sMenu->windowIds[0]);
    CopyWindowToVram(sMenu->windowIds[0], COPYWIN_FULL);
}

static void CloseMenu(u8 taskId)
{
    u8 i = 0;

    DestroyListMenuTask(sMenu->listTaskId, &sMenu->scroll, &sMenu->row);
    for (; i < ARRAY_COUNT(sMenu->windowIds); i++)
    {
        if (sMenu->windowIds[i] != WINDOW_NONE)
        {
            ClearStdWindowAndFrameToTransparent(sMenu->windowIds[i], TRUE);
            ClearWindowTilemap(sMenu->windowIds[i]);
            RemoveWindow(sMenu->windowIds[i]);
        }
    }

    Free(sMenu);
    sMenu = NULL;
    DestroyTask(taskId);
    if (!gTasks[taskId].data[15])
        UnlockPlayerFieldControls();
}

static void Task_HandleMenuInput(u8 taskId)
{
    TaskFunc action = (TaskFunc)ListMenu_ProcessInput(sMenu->listTaskId);

    if (JOY_NEW(A_BUTTON))
    {
        if (action != NULL)
            action(taskId);
    }
    else if (JOY_NEW(B_BUTTON))
    {
        CloseMenu(taskId);
    }
}

static void CB2_Editor(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void CB2_WaitFade(void)
{
    if (!gPaletteFade.active)
        SetMainCallback2(CB2_Editor);
    else
    {
        AnimateSprites();
        BuildOamBuffer();
        UpdatePaletteFade();
    }
}

static void VBlankCB_Editor(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void Task_ShowRankings(u8 taskId)
{
    CloseMenu(taskId);
    ShowBerryCrushRankings();
}

static void Task_ExitEditor(u8 taskId)
{
    UnsetBgTilemapBuffer(1);
    UnsetBgTilemapBuffer(0);
    ClearTopBarWindow();
    DestroyTopBarWindow();
    FreeAllWindowBuffers();
    if (sEditor != NULL)
    {
        Free(sEditor);
        sEditor = NULL;
    }
    DestroyTask(taskId);
    UnlockPlayerFieldControls();
    SetMainCallback2(CB2_ReturnToFieldFromDiploma);
    HelpSystem_Enable();
}

static void InitEditorGfx(void)
{
    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG3CNT, 0);
    SetGpuReg(REG_OFFSET_BG2CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG3HOFS, 0);
    SetGpuReg(REG_OFFSET_BG3VOFS, 0);
    SetGpuReg(REG_OFFSET_BG2HOFS, 0);
    SetGpuReg(REG_OFFSET_BG2VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    DeactivateAllTextPrinters();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgs, ARRAY_COUNT(sBgs));
    SetBgTilemapBuffer(0, sEditor->bg0);
    SetBgTilemapBuffer(1, sEditor->bg1);
    FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 32, 32);
    FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 32, 32);
    InitStandardTextBoxWindows();
    InitTextBoxGfxAndPrinters();
    sEditor->windowId = AddWindow(&sEditorWindow);
    PutWindowTilemap(sEditor->windowId);
    FillWindowPixelBuffer(sEditor->windowId, 0);
    CopyWindowToVram(sEditor->windowId, COPYWIN_FULL);
}

static void LoadMonParams(void)
{
    u16 i;

    sEditor->partyIndex = gSpecialVar_0x8004;
    memcpy(&sEditor->original, &gPlayerParty[sEditor->partyIndex], sizeof(struct Pokemon));
    memcpy(&sEditor->mon, &gPlayerParty[sEditor->partyIndex], sizeof(struct Pokemon));
    for (i = 0; i < ARRAY_COUNT(sEditor->values); i++)
        sEditor->values[i] = 0;
    sEditor->values[PARAM_SPECIES] = SpeciesToNationalPokedexNum(GetMonData(&sEditor->original, MON_DATA_SPECIES));
    sEditor->values[PARAM_OT_ID] = GetMonData(&sEditor->original, MON_DATA_OT_ID);
    sEditor->values[PARAM_PERSONALITY] = GetMonData(&sEditor->original, MON_DATA_PERSONALITY);
    sEditor->values[PARAM_LEVEL] = GetMonData(&sEditor->original, MON_DATA_LEVEL);
    sEditor->values[PARAM_EXP] = GetMonData(&sEditor->original, MON_DATA_EXP);
    sEditor->values[PARAM_GENDER] = (u8)(GetMonGender(&sEditor->original) + 2);
    sEditor->values[PARAM_NATURE] = GetNature(&sEditor->mon);
    for (i = 0; i < ARRAY_COUNT(sStatuses); i++)
    {
        sEditor->values[PARAM_STATUS] = GetMonData(&sEditor->original, MON_DATA_STATUS);
        if (sEditor->values[PARAM_STATUS] & sStatuses[i].status)
        {
            sEditor->values[PARAM_STATUS] = i;
            break;
        }
    }
    sEditor->values[PARAM_FRIENDSHIP] = GetMonData(&sEditor->original, MON_DATA_FRIENDSHIP);
    sEditor->values[PARAM_POKERUS] = GetMonData(&sEditor->original, MON_DATA_POKERUS);
    sEditor->values[PARAM_IS_EGG] = GetMonData(&sEditor->original, MON_DATA_IS_EGG);
    sEditor->values[PARAM_POKEBALL] = GetMonData(&sEditor->original, MON_DATA_POKEBALL);
    sEditor->values[PARAM_MOVE1] = GetMonData(&sEditor->original, MON_DATA_MOVE1);
    sEditor->values[PARAM_MOVE2] = GetMonData(&sEditor->original, MON_DATA_MOVE2);
    sEditor->values[PARAM_MOVE3] = GetMonData(&sEditor->original, MON_DATA_MOVE3);
    sEditor->values[PARAM_MOVE4] = GetMonData(&sEditor->original, MON_DATA_MOVE4);
    sEditor->values[PARAM_HELD_ITEM] = GetMonData(&sEditor->original, MON_DATA_HELD_ITEM);
    sEditor->values[PARAM_ABILITY_NUM] = GetMonData(&sEditor->original, MON_DATA_ABILITY_NUM);
    sEditor->values[PARAM_HP_IV] = GetMonData(&sEditor->original, MON_DATA_HP_IV);
    sEditor->values[PARAM_ATK_IV] = GetMonData(&sEditor->original, MON_DATA_ATK_IV);
    sEditor->values[PARAM_DEF_IV] = GetMonData(&sEditor->original, MON_DATA_DEF_IV);
    sEditor->values[PARAM_HP_EV] = GetMonData(&sEditor->original, MON_DATA_HP_EV);
    sEditor->values[PARAM_ATK_EV] = GetMonData(&sEditor->original, MON_DATA_ATK_EV);
    sEditor->values[PARAM_DEF_EV] = GetMonData(&sEditor->original, MON_DATA_DEF_EV);
    sEditor->values[PARAM_MAX_HP] = GetMonData(&sEditor->original, MON_DATA_MAX_HP);
    sEditor->values[PARAM_ATK] = GetMonData(&sEditor->original, MON_DATA_ATK);
    sEditor->values[PARAM_DEF] = GetMonData(&sEditor->original, MON_DATA_DEF);
    sEditor->values[PARAM_SPEED_IV] = GetMonData(&sEditor->original, MON_DATA_SPEED_IV);
    sEditor->values[PARAM_SPATK_IV] = GetMonData(&sEditor->original, MON_DATA_SPATK_IV);
    sEditor->values[PARAM_SPDEF_IV] = GetMonData(&sEditor->original, MON_DATA_SPDEF_IV);
    sEditor->values[PARAM_SPEED_EV] = GetMonData(&sEditor->original, MON_DATA_SPEED_EV);
    sEditor->values[PARAM_SPATK_EV] = GetMonData(&sEditor->original, MON_DATA_SPATK_EV);
    sEditor->values[PARAM_SPDEF_EV] = GetMonData(&sEditor->original, MON_DATA_SPDEF_EV);
    sEditor->values[PARAM_SPEED] = GetMonData(&sEditor->original, MON_DATA_SPEED);
    sEditor->values[PARAM_SPATK] = GetMonData(&sEditor->original, MON_DATA_SPATK);
    sEditor->values[PARAM_SPDEF] = GetMonData(&sEditor->original, MON_DATA_SPDEF);
    sEditor->values[PARAM_COOL] = GetMonData(&sEditor->original, MON_DATA_COOL);
    sEditor->values[PARAM_BEAUTY] = GetMonData(&sEditor->original, MON_DATA_BEAUTY);
    sEditor->values[PARAM_CUTE] = GetMonData(&sEditor->original, MON_DATA_CUTE);
    sEditor->values[PARAM_SMART] = GetMonData(&sEditor->original, MON_DATA_SMART);
    sEditor->values[PARAM_TOUGH] = GetMonData(&sEditor->original, MON_DATA_TOUGH);
    sEditor->values[PARAM_SHEEN] = GetMonData(&sEditor->original, MON_DATA_SHEEN);
}

enum
{
    ADDED_TO_PARTY,
    SENT_TO_BOX,
    REPLACED_MON
};

static u8 SaveMon(struct Pokemon *mon, bool8 add)
{
    u8 i;

    GetSetPokedexFlag(SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)), FLAG_SET_SEEN);
    GetSetPokedexFlag(SpeciesToNationalPokedexNum(GetMonData(mon, MON_DATA_SPECIES)), FLAG_SET_CAUGHT);
    if (add)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) == SPECIES_NONE)
            {
                memcpy(&gPlayerParty[i], mon, sizeof(struct Pokemon));
                gPlayerPartyCount = i + 1;
                return ADDED_TO_PARTY;
            }
        }
        SendMonToPC(&sEditor->mon);
        return SENT_TO_BOX;
    }
    else
    {
        memcpy(&gPlayerParty[sEditor->partyIndex], mon, sizeof(struct Pokemon));
        return REPLACED_MON;
    }
}

static void Task_OpenEditor(u8 taskId)
{
    u8 help[] = _("{L_BUTTON}{R_BUTTON}：きりかえ {START_BUTTON}：かきかえ {SELECT_BUTTON}：くわえる");

    gTasks[taskId].data[15] = TRUE;
    CloseMenu(taskId);
    gSpecialVar_0x8004 = 0;
    sEditor = AllocZeroed(sizeof(*sEditor));
    if (sEditor != NULL)
    {
        HelpSystem_Disable();
        InitEditorGfx();
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        EnableInterrupts(INTR_FLAG_VBLANK);
        SetVBlankCallback(VBlankCB_Editor);
        CreateTopBarWindowLoadPalette(0, 30, 0, 15, 0x3C3);
        TopBarWindowPrintString(help, 48, TRUE);
        CopyBgTilemapBufferToVram(0);
        CopyBgTilemapBufferToVram(1);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
        ShowBg(0);
        ShowBg(1);
        SetMainCallback2(CB2_WaitFade);
        CreateTask(Task_InitEditor, 0);
        LoadMonParams();
        sEditor->page = 0;
        sEditor->row = 0;
    }
}

static void Task_InitEditor(u8 taskId)
{
    gTasks[taskId].func = Task_DrawPage;
}

static void Task_DrawPage(u8 taskId)
{
    DrawPage();
    DrawCursor(0);
    gTasks[taskId].func = Task_SelectParam;
}

#define CURRENT_PARAM (sPages[sEditor->page].rows[sEditor->row])

static void Task_SelectParam(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        sEditor->oldValue = sEditor->values[CURRENT_PARAM];
        sEditor->digit = 0;
        DrawEditPage();
        gTasks[taskId].func = Task_EditParam;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_WaitFade);
        gTasks[taskId].func = Task_ExitEditor;
    }
    else if (JOY_NEW(SELECT_BUTTON))
    {
        u8 result;

        PlaySE(SE_SELECT);
        ApplyParams(TRUE);
        result = SaveMon(&sEditor->mon, TRUE);
        DrawDialogueFrame(0, FALSE);
        if (result != ADDED_TO_PARTY)
            AddTextPrinterParameterized2(0, FONT_NORMAL, sText_AddedBox, 0, NULL, 2, 1, 3);
        else
            AddTextPrinterParameterized2(0, FONT_NORMAL, sText_AddedParty, 0, NULL, 2, 1, 3);
        CopyWindowToVram(0, COPYWIN_FULL);
        gTasks[taskId].func = Task_WaitForButton;
    }
    else if (JOY_NEW(START_BUTTON))
    {
        PlaySE(SE_SELECT);
        ApplyParams(FALSE);
        SaveMon(&sEditor->mon, FALSE);
        DrawDialogueFrame(0, FALSE);
        AddTextPrinterParameterized2(0, FONT_NORMAL, sText_Changed, 0, NULL, 2, 1, 3);
        CopyWindowToVram(0, COPYWIN_FULL);
        gTasks[taskId].func = Task_WaitForButton;
    }
    else if (JOY_NEW(DPAD_UP))
    {
        DrawCursor(2);
    }
    else if (JOY_NEW(DPAD_DOWN))
    {
        DrawCursor(1);
    }
    else if (JOY_NEW(L_BUTTON) && sEditor->page > 0)
    {
        sEditor->page--;
        sEditor->row = 0;
        gTasks[taskId].func = Task_DrawPage;
    }
    else if (JOY_NEW(R_BUTTON) && sEditor->page < ARRAY_COUNT(sPages) - 1)
    {
        sEditor->page++;
        sEditor->row = 0;
        gTasks[taskId].func = Task_DrawPage;
    }
}

static void Task_EditParam(u8 taskId)
{
    u8 param = CURRENT_PARAM;

    if (JOY_NEW(A_BUTTON))
    {
        gTasks[taskId].func = Task_DrawPage;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        sEditor->values[param] = sEditor->oldValue;
        gTasks[taskId].func = Task_DrawPage;
    }
    else if (JOY_REPT(DPAD_UP))
    {
        ChangeValue(1);
        DrawEditPage();
    }
    else if (JOY_REPT(DPAD_DOWN))
    {
        ChangeValue(2);
        DrawEditPage();
    }
    else if (sParams[param].range->digits != 0xFF)
    {
        if (JOY_NEW(DPAD_LEFT) && sEditor->digit < sParams[param].range->digits - 1)
        {
            sEditor->digit++;
            DrawEditPage();
        }
        else if (JOY_NEW(DPAD_RIGHT) && sEditor->digit > 0)
        {
            sEditor->digit--;
            DrawEditPage();
        }
    }
}

static void Task_WaitForButton(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
        gTasks[taskId].func = Task_DrawPage;
}

static u8 FormatRow(u8 *dest, u8 param, u8 color)
{
    u16 i;
    u8 width;
    u8 digits;

    if (param == ROW_STATS_1)
    {
        CopyText(dest, sText_MaxHp, 7);
        FormatNumber(dest + 7, sEditor->values[PARAM_MAX_HP], 3, 1);
        dest[19] = CHAR_SPACE;
        dest[20] = CHAR_SPACE;
        CopyText(dest + 21, sText_Atk, 7);
        FormatNumber(dest + 28, sEditor->values[PARAM_ATK], 3, 1);
        dest[40] = CHAR_SPACE;
        dest[41] = CHAR_SPACE;
        CopyText(dest + 42, sText_Def, 9);
        FormatNumber(dest + 49, sEditor->values[PARAM_DEF], 3, 1);
        return 0;
    }
    if (param == ROW_STATS_2)
    {
        CopyText(dest, sText_Speed, 7);
        FormatNumber(dest + 7, sEditor->values[PARAM_SPEED], 3, 1);
        dest[19] = CHAR_SPACE;
        dest[20] = CHAR_SPACE;
        CopyText(dest + 21, sText_Spatk, 7);
        FormatNumber(dest + 28, sEditor->values[PARAM_SPATK], 3, 1);
        dest[40] = CHAR_SPACE;
        dest[41] = CHAR_SPACE;
        CopyText(dest + 42, sText_Spdef, 9);
        FormatNumber(dest + 49, sEditor->values[PARAM_SPDEF], 3, 1);
        return 0;
    }

    for (i = 0; i < 10; i++)
        dest[i] = CHAR_SPACE;
    CopyText(dest, sParams[param].label, 9);
    for (i = 10; i < 256; i++)
        dest[i] = EOS;
    digits = sParams[param].range->digits;
    width = digits * 4;
    switch (param)
    {
    default:
        dest[0] = EOS;
        break;
    case PARAM_SPECIES:
        FormatNumber(dest + 10, sEditor->values[param], digits, color);
        dest[10 + width] = CHAR_SPACE;
        dest[11 + width] = EXT_CTRL_CODE_BEGIN;
        dest[12 + width] = EXT_CTRL_CODE_COLOR;
        dest[13 + width] = color;
        CopyText(dest + 14 + width, gSpeciesNames[NationalPokedexNumToSpecies(sEditor->values[param])], 5);
        break;
    case PARAM_GENDER:
        switch (sEditor->values[param])
        {
        case 0:
            CopyText(dest + 10, gText_FemaleSymbol, 2);
            break;
        case 1:
            CopyText(dest + 10, gText_PokeSum_Item_None, 2);
            break;
        case 2:
            CopyText(dest + 10, gText_MaleSymbol, 2);
            break;
        }
        break;
    case PARAM_MOVE1:
    case PARAM_MOVE2:
    case PARAM_MOVE3:
    case PARAM_MOVE4:
        FormatNumber(dest + 10, sEditor->values[param], digits, color);
        dest[10 + width] = CHAR_SPACE;
        dest[11 + width] = EXT_CTRL_CODE_BEGIN;
        dest[12 + width] = EXT_CTRL_CODE_COLOR;
        dest[13 + width] = color;
        CopyText(dest + 14 + width, gMoveNames[sEditor->values[param]], 10);
        break;
    case PARAM_HELD_ITEM:
        FormatNumber(dest + 10, sEditor->values[param], digits, color);
        dest[10 + width] = CHAR_SPACE;
        dest[11 + width] = EXT_CTRL_CODE_BEGIN;
        dest[12 + width] = EXT_CTRL_CODE_COLOR;
        dest[13 + width] = color;
        if (sEditor->values[param] != ITEM_NONE)
            CopyText(dest + 14 + width, ItemId_GetName(sEditor->values[param]), 9);
        else
            CopyText(dest + 14 + width, gText_PokeSum_Item_None, 9);
        break;
    case PARAM_ABILITY_NUM:
        CopyText(dest + 10, gAbilityNames[GetAbilityBySpecies(NationalPokedexNumToSpecies(sEditor->values[PARAM_SPECIES]), sEditor->values[param])], 8);
        break;
    case PARAM_STATUS:
        CopyText(dest + 10, sStatuses[sEditor->values[param]].name, 4);
        break;
    case PARAM_POKEBALL:
        CopyText(dest + 10, ItemId_GetName(sEditor->values[param]), 9);
        break;
    case PARAM_LEVEL:
    case PARAM_EXP:
    case PARAM_OT_ID:
    case PARAM_PERSONALITY:
    case PARAM_HP_IV:
    case PARAM_HP_EV:
    case PARAM_ATK_IV:
    case PARAM_ATK_EV:
    case PARAM_DEF_IV:
    case PARAM_DEF_EV:
    case PARAM_SPEED_IV:
    case PARAM_SPEED_EV:
    case PARAM_SPATK_IV:
    case PARAM_SPATK_EV:
    case PARAM_SPDEF_IV:
    case PARAM_SPDEF_EV:
    case PARAM_COOL:
    case PARAM_BEAUTY:
    case PARAM_CUTE:
    case PARAM_SMART:
    case PARAM_TOUGH:
    case PARAM_SHEEN:
    case PARAM_FRIENDSHIP:
    case PARAM_POKERUS:
        FormatNumber(dest + 10, sEditor->values[param], digits, color);
        break;
    case PARAM_IS_EGG:
        if (sEditor->values[param])
            CopyText(dest + 10, sText_On, 4);
        else
            CopyText(dest + 10, sText_Off, 4);
        break;
    case PARAM_NATURE:
        CopyText(dest + 10, gNatureNamePointers[sEditor->values[param]], 5);
        break;
    }
    return 0;
}

static u32 GetParam(u8 param)
{
    return sEditor->values[param];
}

static void SetParam(u32 value, u8 param)
{
    switch (param)
    {
    default:
        sEditor->values[param] = value;
        break;
    case PARAM_SPECIES:
    case PARAM_OT_ID:
    case PARAM_PERSONALITY:
        sEditor->values[param] = value;
        RecreateMon();
        break;
    case PARAM_LEVEL:
        sEditor->values[param] = value;
        sEditor->values[PARAM_EXP] = gExperienceTables[gSpeciesInfo[NationalPokedexNumToSpecies(sEditor->values[PARAM_SPECIES])].growthRate][value];
        RecreateMon();
        break;
    case PARAM_EXP:
        sEditor->values[param] = value;
        UpdateExp();
        break;
    case PARAM_HP_IV:
    case PARAM_HP_EV:
    case PARAM_ATK_IV:
    case PARAM_ATK_EV:
    case PARAM_DEF_IV:
    case PARAM_DEF_EV:
    case PARAM_SPEED_IV:
    case PARAM_SPEED_EV:
    case PARAM_SPATK_IV:
    case PARAM_SPATK_EV:
    case PARAM_SPDEF_IV:
    case PARAM_SPDEF_EV:
        sEditor->values[param] = value;
        UpdateStats();
        break;
    }
}

static void RecreateMon(void)
{
    u32 ivs = (sEditor->values[PARAM_HP_IV] & 31)
            | (sEditor->values[PARAM_ATK_IV] & 31) << 5
            | (sEditor->values[PARAM_DEF_IV] & 31) << 10
            | (sEditor->values[PARAM_SPEED_IV] & 31) << 15
            | (sEditor->values[PARAM_SPATK_IV] & 31) << 20
            | (sEditor->values[PARAM_SPDEF_IV] & 31) << 25;

    CreateMon(&sEditor->mon, NationalPokedexNumToSpecies(sEditor->values[PARAM_SPECIES]),
              sEditor->values[PARAM_LEVEL], ivs, TRUE, sEditor->values[PARAM_PERSONALITY],
              OT_ID_PRESET, sEditor->values[PARAM_OT_ID]);
    sEditor->values[PARAM_GENDER] = (u8)(GetMonGender(&sEditor->mon) + 2);
    sEditor->values[PARAM_NATURE] = GetNature(&sEditor->mon);
    sEditor->values[PARAM_MOVE1] = GetMonData(&sEditor->mon, MON_DATA_MOVE1);
    sEditor->values[PARAM_MOVE2] = GetMonData(&sEditor->mon, MON_DATA_MOVE2);
    sEditor->values[PARAM_MOVE3] = GetMonData(&sEditor->mon, MON_DATA_MOVE3);
    sEditor->values[PARAM_MOVE4] = GetMonData(&sEditor->mon, MON_DATA_MOVE4);
    sEditor->values[PARAM_EXP] = GetMonData(&sEditor->mon, MON_DATA_EXP);
    sEditor->values[PARAM_MAX_HP] = GetMonData(&sEditor->mon, MON_DATA_MAX_HP);
    sEditor->values[PARAM_ATK] = GetMonData(&sEditor->mon, MON_DATA_ATK);
    sEditor->values[PARAM_DEF] = GetMonData(&sEditor->mon, MON_DATA_DEF);
    sEditor->values[PARAM_SPEED] = GetMonData(&sEditor->mon, MON_DATA_SPEED);
    sEditor->values[PARAM_SPATK] = GetMonData(&sEditor->mon, MON_DATA_SPATK);
    sEditor->values[PARAM_SPDEF] = GetMonData(&sEditor->mon, MON_DATA_SPDEF);
}

static void UpdateExp(void)
{
    u32 move = 0;

    SetMonData(&sEditor->mon, MON_DATA_EXP, &sEditor->values[PARAM_EXP]);
    SetMonData(&sEditor->mon, MON_DATA_MOVE1, &move);
    SetMonData(&sEditor->mon, MON_DATA_MOVE2, &move);
    SetMonData(&sEditor->mon, MON_DATA_MOVE3, &move);
    SetMonData(&sEditor->mon, MON_DATA_MOVE4, &move);
    CalculateMonStats(&sEditor->mon);
    GiveMonInitialMoveset(&sEditor->mon);
    sEditor->values[PARAM_LEVEL] = GetMonData(&sEditor->mon, MON_DATA_LEVEL);
    sEditor->values[PARAM_MOVE1] = GetMonData(&sEditor->mon, MON_DATA_MOVE1);
    sEditor->values[PARAM_MOVE2] = GetMonData(&sEditor->mon, MON_DATA_MOVE2);
    sEditor->values[PARAM_MOVE3] = GetMonData(&sEditor->mon, MON_DATA_MOVE3);
    sEditor->values[PARAM_MOVE4] = GetMonData(&sEditor->mon, MON_DATA_MOVE4);
    sEditor->values[PARAM_MAX_HP] = GetMonData(&sEditor->mon, MON_DATA_MAX_HP);
    sEditor->values[PARAM_ATK] = GetMonData(&sEditor->mon, MON_DATA_ATK);
    sEditor->values[PARAM_DEF] = GetMonData(&sEditor->mon, MON_DATA_DEF);
    sEditor->values[PARAM_SPEED] = GetMonData(&sEditor->mon, MON_DATA_SPEED);
    sEditor->values[PARAM_SPATK] = GetMonData(&sEditor->mon, MON_DATA_SPATK);
    sEditor->values[PARAM_SPDEF] = GetMonData(&sEditor->mon, MON_DATA_SPDEF);
}

static void UpdateStats(void)
{
    SetMonData(&sEditor->mon, MON_DATA_HP_IV, &sEditor->values[PARAM_HP_IV]);
    SetMonData(&sEditor->mon, MON_DATA_HP_EV, &sEditor->values[PARAM_HP_EV]);
    SetMonData(&sEditor->mon, MON_DATA_ATK_IV, &sEditor->values[PARAM_ATK_IV]);
    SetMonData(&sEditor->mon, MON_DATA_ATK_EV, &sEditor->values[PARAM_ATK_EV]);
    SetMonData(&sEditor->mon, MON_DATA_DEF_IV, &sEditor->values[PARAM_DEF_IV]);
    SetMonData(&sEditor->mon, MON_DATA_DEF_EV, &sEditor->values[PARAM_DEF_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPEED_IV, &sEditor->values[PARAM_SPEED_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPEED_EV, &sEditor->values[PARAM_SPEED_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPATK_IV, &sEditor->values[PARAM_SPATK_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPATK_EV, &sEditor->values[PARAM_SPATK_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPDEF_IV, &sEditor->values[PARAM_SPDEF_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPDEF_EV, &sEditor->values[PARAM_SPDEF_EV]);
    CalculateMonStats(&sEditor->mon);
    sEditor->values[PARAM_MAX_HP] = GetMonData(&sEditor->mon, MON_DATA_MAX_HP);
    sEditor->values[PARAM_ATK] = GetMonData(&sEditor->mon, MON_DATA_ATK);
    sEditor->values[PARAM_DEF] = GetMonData(&sEditor->mon, MON_DATA_DEF);
    sEditor->values[PARAM_SPEED] = GetMonData(&sEditor->mon, MON_DATA_SPEED);
    sEditor->values[PARAM_SPATK] = GetMonData(&sEditor->mon, MON_DATA_SPATK);
    sEditor->values[PARAM_SPDEF] = GetMonData(&sEditor->mon, MON_DATA_SPDEF);
}

static void ApplyParams(bool8 add)
{
    u8 name[] = _("デバッグ2ポケ");
    u32 ivs = (sEditor->values[PARAM_HP_IV] & 31)
            | (sEditor->values[PARAM_ATK_IV] & 31) << 5
            | (sEditor->values[PARAM_DEF_IV] & 31) << 10
            | (sEditor->values[PARAM_SPEED_IV] & 31) << 15
            | (sEditor->values[PARAM_SPATK_IV] & 31) << 20
            | (sEditor->values[PARAM_SPDEF_IV] & 31) << 25;

    CreateMon(&sEditor->mon, NationalPokedexNumToSpecies(sEditor->values[PARAM_SPECIES]),
              sEditor->values[PARAM_LEVEL], ivs, TRUE, sEditor->values[PARAM_PERSONALITY],
              OT_ID_PRESET, sEditor->values[PARAM_OT_ID]);
    if (sEditor->values[PARAM_MOVE1])
        SetMonMoveSlot(&sEditor->mon, sEditor->values[PARAM_MOVE1], 0);
    if (sEditor->values[PARAM_MOVE2])
        SetMonMoveSlot(&sEditor->mon, sEditor->values[PARAM_MOVE2], 1);
    if (sEditor->values[PARAM_MOVE3])
        SetMonMoveSlot(&sEditor->mon, sEditor->values[PARAM_MOVE3], 2);
    if (sEditor->values[PARAM_MOVE4])
        SetMonMoveSlot(&sEditor->mon, sEditor->values[PARAM_MOVE4], 3);
    SetMonData(&sEditor->mon, MON_DATA_EXP, &sEditor->values[PARAM_EXP]);
    SetMonData(&sEditor->mon, MON_DATA_HP_IV, &sEditor->values[PARAM_HP_IV]);
    SetMonData(&sEditor->mon, MON_DATA_HP_EV, &sEditor->values[PARAM_HP_EV]);
    SetMonData(&sEditor->mon, MON_DATA_ATK_IV, &sEditor->values[PARAM_ATK_IV]);
    SetMonData(&sEditor->mon, MON_DATA_ATK_EV, &sEditor->values[PARAM_ATK_EV]);
    SetMonData(&sEditor->mon, MON_DATA_DEF_IV, &sEditor->values[PARAM_DEF_IV]);
    SetMonData(&sEditor->mon, MON_DATA_DEF_EV, &sEditor->values[PARAM_DEF_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPEED_IV, &sEditor->values[PARAM_SPEED_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPEED_EV, &sEditor->values[PARAM_SPEED_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPATK_IV, &sEditor->values[PARAM_SPATK_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPATK_EV, &sEditor->values[PARAM_SPATK_EV]);
    SetMonData(&sEditor->mon, MON_DATA_SPDEF_IV, &sEditor->values[PARAM_SPDEF_IV]);
    SetMonData(&sEditor->mon, MON_DATA_SPDEF_EV, &sEditor->values[PARAM_SPDEF_EV]);
    SetMonData(&sEditor->mon, MON_DATA_COOL, &sEditor->values[PARAM_COOL]);
    SetMonData(&sEditor->mon, MON_DATA_BEAUTY, &sEditor->values[PARAM_BEAUTY]);
    SetMonData(&sEditor->mon, MON_DATA_CUTE, &sEditor->values[PARAM_CUTE]);
    SetMonData(&sEditor->mon, MON_DATA_SMART, &sEditor->values[PARAM_SMART]);
    SetMonData(&sEditor->mon, MON_DATA_TOUGH, &sEditor->values[PARAM_TOUGH]);
    SetMonData(&sEditor->mon, MON_DATA_SHEEN, &sEditor->values[PARAM_SHEEN]);
    SetMonData(&sEditor->mon, MON_DATA_FRIENDSHIP, &sEditor->values[PARAM_FRIENDSHIP]);
    SetMonData(&sEditor->mon, MON_DATA_POKERUS, &sEditor->values[PARAM_POKERUS]);
    SetMonData(&sEditor->mon, MON_DATA_HELD_ITEM, &sEditor->values[PARAM_HELD_ITEM]);
    SetMonData(&sEditor->mon, MON_DATA_ABILITY_NUM, &sEditor->values[PARAM_ABILITY_NUM]);
    SetMonData(&sEditor->mon, MON_DATA_STATUS, &sStatuses[sEditor->values[PARAM_STATUS]].status);
    SetMonData(&sEditor->mon, MON_DATA_IS_EGG, &sEditor->values[PARAM_IS_EGG]);
    if (sEditor->values[PARAM_IS_EGG])
        SetMonData(&sEditor->mon, MON_DATA_NICKNAME, gText_EggNickname);
    SetMonData(&sEditor->mon, MON_DATA_POKEBALL, &sEditor->values[PARAM_POKEBALL]);
    SetMonData(&sEditor->mon, MON_DATA_OT_NAME, name);
    if (add)
    {
        u16 location = 0xFF;
        SetMonData(&sEditor->mon, MON_DATA_MET_LOCATION, &location);
    }
    CalculateMonStats(&sEditor->mon);
}

static void DrawCursor(u8 direction)
{
    u8 cursor[] = _("▶");
    u8 blank[] = _(" ");

    switch (direction)
    {
    case 0:
        AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 8, (sEditor->row * 2 + 1) * 8, sColors, 0, cursor);
        break;
    case 1:
        if (sEditor->row < sPages[sEditor->page].count - 1)
        {
            AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 8, (sEditor->row * 2 + 1) * 8, sColors, 0, blank);
            sEditor->row++;
            AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 8, (sEditor->row * 2 + 1) * 8, sColors, 0, cursor);
        }
        break;
    case 2:
        if (sEditor->row > 0)
        {
            AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 8, (sEditor->row * 2 + 1) * 8, sColors, 0, blank);
            sEditor->row--;
            AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 8, (sEditor->row * 2 + 1) * 8, sColors, 0, cursor);
        }
        break;
    }
}

static void DrawPage(void)
{
    u16 i;

    ClearDialogWindowAndFrame(0, TRUE);
    FillWindowPixelBuffer(sEditor->windowId, PIXEL_FILL(1));
    for (i = 0; sPages[sEditor->page].rows[i] != ROW_END; i++)
    {
        sEditor->text[0] = EXT_CTRL_CODE_BEGIN;
        sEditor->text[1] = EXT_CTRL_CODE_COLOR;
        sEditor->text[2] = TEXT_COLOR_BLUE;
        FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_BLUE);
        AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 16, (i * 2 + 1) * 8, sColors, 0, sEditor->text);
    }
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(1);
}

static void DrawEditPage(void)
{
    u16 i;

    FillWindowPixelBuffer(sEditor->windowId, PIXEL_FILL(1));
    for (i = 0; sPages[sEditor->page].rows[i] != ROW_END; i++)
    {
        sEditor->text[0] = EXT_CTRL_CODE_BEGIN;
        sEditor->text[1] = EXT_CTRL_CODE_COLOR;
        if (i == sEditor->row)
        {
            sEditor->text[2] = TEXT_COLOR_DARK_GRAY;
            FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_DARK_GRAY);
        }
        else
        {
            sEditor->text[2] = TEXT_COLOR_BLUE;
            FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_BLUE);
        }
        AddTextPrinterParameterized3(sEditor->windowId, FONT_SMALL, 16, (i * 2 + 1) * 8, sColors, 0, sEditor->text);
    }
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(1);
}

static const u32 sPowersOfTen[] = { 1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000 };

static void ChangeValue(u8 direction)
{
    u32 value = GetParam(CURRENT_PARAM);
    const struct ParamRange *range = sParams[CURRENT_PARAM].range;
    u32 min = range->min;
    u32 max = range->max;
    u32 step = sPowersOfTen[sEditor->digit];

    if (range->unused == 0)
    {
        switch (direction)
        {
        case 1:
            if (value < max - step)
                value += step;
            else if (value < max)
                value = max;
            else
                value = min;
            break;
        case 2:
            if (value > min + step)
                value -= step;
            else if (value > min)
                value = min;
            else
                value = max;
            break;
        }
    }
    SetParam(value, CURRENT_PARAM);
}

static void FormatDigit(u8 *dest, u8 digit, u8 color, u8 place)
{
    *dest++ = EXT_CTRL_CODE_BEGIN;
    *dest++ = EXT_CTRL_CODE_COLOR;
    if (color == TEXT_COLOR_DARK_GRAY)
    {
        if (place == sEditor->digit)
            *dest = TEXT_COLOR_RED;
        else
            *dest = TEXT_COLOR_GREEN;
    }
    else
    {
        *dest = TEXT_COLOR_BLUE;
    }
    dest[1] = CHAR_0 + digit;
}

static void FormatNumber(u8 *dest, u32 value, u8 digits, u8 color)
{
    u8 pos = 0;

    switch (digits)
    {
    default:
    case 10:
        FormatDigit(dest + pos, value / 1000000000, color, 9);
        value %= 1000000000;
        pos += 4;
        // fall through
    case 9:
        FormatDigit(dest + pos, value / 100000000, color, 8);
        value %= 100000000;
        pos += 4;
        // fall through
    case 8:
        FormatDigit(dest + pos, value / 10000000, color, 7);
        value %= 10000000;
        pos += 4;
        // fall through
    case 7:
        FormatDigit(dest + pos, value / 1000000, color, 6);
        value %= 1000000;
        pos += 4;
        // fall through
    case 6:
        FormatDigit(dest + pos, value / 100000, color, 5);
        value %= 100000;
        pos += 4;
        // fall through
    case 5:
        FormatDigit(dest + pos, value / 10000, color, 4);
        value %= 10000;
        pos += 4;
        // fall through
    case 4:
        FormatDigit(dest + pos, value / 1000, color, 3);
        value %= 1000;
        pos += 4;
        // fall through
    case 3:
        FormatDigit(dest + pos, value / 100, color, 2);
        value %= 100;
        pos += 4;
        // fall through
    case 2:
        FormatDigit(dest + pos, value / 10, color, 1);
        value %= 10;
        pos += 4;
        // fall through
    case 1:
        FormatDigit(dest + pos, value, color, 0);
        break;
    }
}

static void CopyText(u8 *dest, const u8 *src, u8 size)
{
    u8 i;

    for (i = 0; src[i] != EOS && i < size; i++)
        dest[i] = src[i];
}
#endif
