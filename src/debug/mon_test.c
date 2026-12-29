#include "global.h"

#if DEBUG
#include "gflib.h"
#include "battle_main.h"
#include "berry_fix_program.h"
#include "data.h"
#include "debug.h"
#include "decompress.h"
#include "pokemon_icon.h"
#include "trainer_pokemon_sprites.h"
#include "field_specials.h"
#include "help_system.h"
#include "item.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "pokedex.h"
#include "pokedex_screen.h"
#include "pokemon_summary_screen.h"
#include "random.h"
#include "scanline_effect.h"
#include "script.h"
#include "task.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/pokedex.h"
#include "constants/songs.h"
#include "constants/species.h"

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
    PARAM_MAX_HP,
    PARAM_ATK,
    PARAM_DEF,
    PARAM_SPEED,
    PARAM_SPATK,
    PARAM_SPDEF,
    PARAM_MODERN_FATEFUL_ENCOUNTER,
    PARAM_MET_LOCATION,
    PARAM_MET_LEVEL,
    PARAM_MET_GAME,
    PARAM_POKEBALL,
};

#define ROW_STATS_1 0xFE
#define ROW_STATS_2 0xFD
#define ROW_END     0xFF

struct MonEditor
{
    struct Pokemon mon;
    u32 values[64];
    u32 oldValue;
    u8 page;
    u8 row;
    u8 digit;
    u8 text[0x101];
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

struct GraphicsTest
{
    u16 picId;
    u8 frontSprite;
    u8 backSprite;
    u8 iconSprite;
    bool8 editing;
    u8 paletteNum;
    u8 colorIndex;
    u8 blinkTimer;
    bool8 shiny;
    u8 channel;
    struct PlttData color;
    u16 savedPalette[16];
    u8 form;
    void *front;
    void *back;
    u8 background;
};

static EWRAM_DATA struct MonEditor *sEditor = NULL;
static EWRAM_DATA struct GraphicsTest *sGfx = NULL;

static void Task_InitEditor(u8 taskId);
static void Task_DrawPage(u8 taskId);
static void Task_SelectParam(u8 taskId);
static void Task_EditParam(u8 taskId);
static void Task_WaitForButton(u8 taskId);
static void RecreateMon(void);
static void UpdateExp(void);
static void UpdateStats(void);
static void ApplyParams(void);
static void DrawCursor(u8 direction);
static void DrawPage(void);
static void DrawEditPage(void);
static void ChangeValue(u8 direction);
static void FormatNumber(u8 *dest, u32 value, u8 digits, u8 color);
static void CopyText(u8 *dest, const u8 *src, u8 size);

static void Task_ExitEditor(u8 taskId);
static const struct SpriteTemplate sSliderTemplate;
static const struct SpriteSheet sSpriteSheets[];
static const struct SpritePalette sSpritePalettes[];
static const u16 sColorTestPal[];
static const u32 sColorTestGfx[];

static const struct BgTemplate sBgTemplate = { .charBaseIndex = 2, .mapBaseIndex = 15, .priority = 3 };
static const struct WindowTemplate sWindows[] =
{
    { 0, 0, 0, 30, 20, 15, 8 },
    DUMMY_WIN_TEMPLATE
};

static const u8 sText_Unused[] = _("よよくま あくむそ");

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
static const u8 sText_IsEgg[] = _("たまご");
static const struct ParamRange sRange_IsEgg = { 0, 1, 0, 0xFF };
static const u8 sText_Status[] = _("じょうたい");
static const struct ParamRange sRange_Status = { 0, 6, 0, 0xFF };
static const u8 sText_MaxHp[] = _("{COLOR WHITE}HP  ");
static const u8 sText_Atk[] = _("{COLOR WHITE}こうげき");
static const u8 sText_Def[] = _("{COLOR WHITE}ぼうぎょ");
static const u8 sText_Speed[] = _("{COLOR WHITE}すばやさ");
static const u8 sText_Spatk[] = _("{COLOR WHITE}とくこう");
static const u8 sText_Spdef[] = _("{COLOR WHITE}とくぼう");
static const u8 sText_ModernFatefulEncounter[] = _("イベントはいふ");
static const struct ParamRange sRange_ModernFatefulEncounter = { 0, 1, 0, 0xFF };
static const u8 sText_MetLocation[] = _("ほかくばしょ");
static const struct ParamRange sRange_MetLocation = { 0, 255, 0, 3 };
static const u8 sText_MetLevel[] = _("ほかくレベル");
static const struct ParamRange sRange_MetLevel = { 0, 100, 0, 3 };
static const u8 sText_MetGame[] = _("ほかくカセット");
static const struct ParamRange sRange_MetGame = { 0, 15, 0, 2 };
static const u8 sText_Pokeball[] = _("ほかくボール");
static const struct ParamRange sRange_Pokeball = { 0, 15, 0, 2 };
static const u8 sText_None[] = _("なし");
static const u8 sText_Male[] = _("♂");
static const u8 sText_Female[] = _("♀");
static const u8 sText_Dash[] = _("ー");
static const u8 sText_On[] = _("ON");
static const u8 sText_Off[] = _("OFF");

static const struct ParamInfo sParams[] =
{
    [PARAM_SPECIES]                      = { sText_Species, &sRange_Species },
    [PARAM_LEVEL]                        = { sText_Level, &sRange_Level },
    [PARAM_EXP]                          = { sText_Exp, &sRange_Exp },
    [PARAM_OT_ID]                        = { sText_OtId, &sRange_OtId },
    [PARAM_PERSONALITY]                  = { sText_Personality, &sRange_Personality },
    [PARAM_GENDER]                       = { sText_Gender, &sRange_Gender },
    [PARAM_NATURE]                       = { sText_Nature, &sRange_Nature },
    [PARAM_MOVE1]                        = { sText_Move1, &sRange_Move1 },
    [PARAM_MOVE2]                        = { sText_Move2, &sRange_Move2 },
    [PARAM_MOVE3]                        = { sText_Move3, &sRange_Move3 },
    [PARAM_MOVE4]                        = { sText_Move4, &sRange_Move4 },
    [PARAM_HELD_ITEM]                    = { sText_HeldItem, &sRange_HeldItem },
    [PARAM_ABILITY_NUM]                  = { sText_AbilityNum, &sRange_AbilityNum },
    [PARAM_HP_IV]                        = { sText_HpIv, &sRange_HpIv },
    [PARAM_HP_EV]                        = { sText_HpEv, &sRange_HpEv },
    [PARAM_ATK_IV]                       = { sText_AtkIv, &sRange_AtkIv },
    [PARAM_ATK_EV]                       = { sText_AtkEv, &sRange_AtkEv },
    [PARAM_DEF_IV]                       = { sText_DefIv, &sRange_DefIv },
    [PARAM_DEF_EV]                       = { sText_DefEv, &sRange_DefEv },
    [PARAM_SPEED_IV]                     = { sText_SpeedIv, &sRange_SpeedIv },
    [PARAM_SPEED_EV]                     = { sText_SpeedEv, &sRange_SpeedEv },
    [PARAM_SPATK_IV]                     = { sText_SpatkIv, &sRange_SpatkIv },
    [PARAM_SPATK_EV]                     = { sText_SpatkEv, &sRange_SpatkEv },
    [PARAM_SPDEF_IV]                     = { sText_SpdefIv, &sRange_SpdefIv },
    [PARAM_SPDEF_EV]                     = { sText_SpdefEv, &sRange_SpdefEv },
    [PARAM_COOL]                         = { sText_Cool, &sRange_Cool },
    [PARAM_BEAUTY]                       = { sText_Beauty, &sRange_Beauty },
    [PARAM_CUTE]                         = { sText_Cute, &sRange_Cute },
    [PARAM_SMART]                        = { sText_Smart, &sRange_Smart },
    [PARAM_TOUGH]                        = { sText_Tough, &sRange_Tough },
    [PARAM_SHEEN]                        = { sText_Sheen, &sRange_Sheen },
    [PARAM_FRIENDSHIP]                   = { sText_Friendship, &sRange_Friendship },
    [PARAM_POKERUS]                      = { sText_Pokerus, &sRange_Pokerus },
    [PARAM_IS_EGG]                       = { sText_IsEgg, &sRange_IsEgg },
    [PARAM_STATUS]                       = { sText_Status, &sRange_Status },
    [PARAM_MAX_HP]                       = { sText_MaxHp, &sRange_Species },
    [PARAM_ATK]                          = { sText_Atk, &sRange_Species },
    [PARAM_DEF]                          = { sText_Def, &sRange_Species },
    [PARAM_SPEED]                        = { sText_Speed, &sRange_Species },
    [PARAM_SPATK]                        = { sText_Spatk, &sRange_Species },
    [PARAM_SPDEF]                        = { sText_Spdef, &sRange_Species },
    [PARAM_MODERN_FATEFUL_ENCOUNTER]     = { sText_ModernFatefulEncounter, &sRange_ModernFatefulEncounter },
    [PARAM_MET_LOCATION]                 = { sText_MetLocation, &sRange_MetLocation },
    [PARAM_MET_LEVEL]                    = { sText_MetLevel, &sRange_MetLevel },
    [PARAM_MET_GAME]                     = { sText_MetGame, &sRange_MetGame },
    [PARAM_POKEBALL]                     = { sText_Pokeball, &sRange_Pokeball },
};

static const u8 sPage1[] = { PARAM_SPECIES, PARAM_LEVEL, PARAM_EXP, PARAM_OT_ID, PARAM_PERSONALITY, PARAM_GENDER, PARAM_NATURE, ROW_END };
static const u8 sPage2[] = { PARAM_STATUS, PARAM_FRIENDSHIP, PARAM_POKERUS, PARAM_IS_EGG, PARAM_MODERN_FATEFUL_ENCOUNTER, ROW_END };
static const u8 sPage3[] = { PARAM_MOVE1, PARAM_MOVE2, PARAM_MOVE3, PARAM_MOVE4, PARAM_HELD_ITEM, PARAM_ABILITY_NUM, ROW_END };
static const u8 sPage4[] = { PARAM_HP_IV, PARAM_HP_EV, PARAM_ATK_IV, PARAM_ATK_EV, PARAM_DEF_IV, PARAM_DEF_EV, ROW_STATS_1, ROW_END };
static const u8 sPage5[] = { PARAM_SPEED_IV, PARAM_SPEED_EV, PARAM_SPATK_IV, PARAM_SPATK_EV, PARAM_SPDEF_IV, PARAM_SPDEF_EV, ROW_STATS_2, ROW_END };
static const u8 sPage6[] = { PARAM_COOL, PARAM_BEAUTY, PARAM_CUTE, PARAM_SMART, PARAM_TOUGH, PARAM_SHEEN, ROW_END };
static const u8 sPage7[] = { PARAM_MET_LOCATION, PARAM_MET_LEVEL, PARAM_MET_GAME, PARAM_POKEBALL, ROW_END };

static const struct ParamPage sPages[] =
{
    { sPage1, 5 },
    { sPage2, 5 },
    { sPage3, 6 },
    { sPage4, 6 },
    { sPage5, 6 },
    { sPage6, 6 },
    { sPage7, 4 },
};

static const u8 sText_OK[] = _("ふつう");
static const u8 sText_Slp[] = _("ねむり");
static const u8 sText_Psn[] = _("どく");
static const u8 sText_Brn[] = _("やけど");
static const u8 sText_Frz[] = _("こおり");
static const u8 sText_Par[] = _("まひ");
static const u8 sText_Toxic[] = _("どくどく");

static const struct
{
    const u8 *name;
    u32 status;
} sStatuses[] =
{
    { sText_OK,    STATUS1_NONE },
    { sText_Slp,   STATUS1_SLEEP_TURN(1) },
    { sText_Psn,   STATUS1_POISON },
    { sText_Brn,   STATUS1_BURN },
    { sText_Frz,   STATUS1_FREEZE },
    { sText_Par,   STATUS1_PARALYSIS },
    { sText_Toxic, STATUS1_TOXIC_POISON },
};


static const u8 sText_AddedParty[] = _("ポケモンを てもちに くわえました");
static const u8 sText_AddedBox[] = _("ポケモンを ボックスに くわえました");

static void SpriteCB_Trainer(struct Sprite *sprite)
{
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
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
    DmaClear32(3, (void *)OAM, OAM_SIZE);
    DmaClear16(3, (void *)PLTT, PLTT_SIZE);
    ResetPaletteFade();
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    LoadSpriteSheet(&sSpriteSheets[0]);
    LoadSpritePalette(&sSpritePalettes[0]);
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, &sBgTemplate, 1);
    ChangeBgX(0, 0, 0);
    ChangeBgY(0, 0, 0);
    SetBgTilemapBuffer(0, AllocZeroed(0x800));
    InitWindows(sWindows);
    DeactivateAllTextPrinters();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    FillWindowPixelBuffer(0, 0);
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_FULL);
    ShowBg(0);
    Menu_LoadStdPalAt(0xF0);
    gHelpSystemEnabled = FALSE;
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

static void CB2_Exit(void)
{
    FreeAllWindowBuffers();
    Free(GetBgTilemapBuffer(0));
    UnlockPlayerFieldControls();
    SetMainCallback2(CB2_ReturnToFieldFromDiploma);
    gHelpSystemEnabled = TRUE;
}

static void VBlankCB_Editor(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void Print(const u8 *str, u8 x, u8 y)
{
    u8 colors[3];

    colors[0] = 1;
    colors[1] = 2;
    colors[2] = 3;
    AddTextPrinterParameterized3(0, FONT_NORMAL_COPY_1, x * 8, y * 8, colors, 0, str);
}

static void Fill(u8 left, u8 top, u8 right, u8 bottom)
{
    FillWindowPixelRect(0, 1, left * 8, top * 8, (right - left) * 8, (bottom - top) * 8);
}

static void PrintNumber(u16 value, u8 x, u8 y)
{
    u8 str[4];
    u8 i, digit;
    bool8 started;

    for (i = 0; i < 3; i++)
        str[i] = CHAR_SPACE;
    str[3] = EOS;
    started = FALSE;
    digit = value / 100;
    if (digit)
    {
        str[0] = digit + CHAR_0;
        started = TRUE;
    }
    digit = value % 100 / 10;
    if (digit || started)
        str[1] = digit + CHAR_0;
    str[2] = value % 100 % 10 + CHAR_0;
    Print(str, x, y);
}

static void PrintSpeciesName(u16 species, u8 x, u8 y)
{
    u8 str[6];
    u8 i;

    for (i = 0; i < 5; i++)
        str[i] = CHAR_SPACE;
    str[5] = EOS;
    for (i = 0; gSpeciesNames[species][i] != EOS && i < 5; i++)
        str[i] = gSpeciesNames[species][i];
    Print(str, x, y);
}

static u16 CycleSpecies(u8 direction, u16 value)
{
    switch (direction)
    {
    default:
    case 0:
        if (value > 1)
            value--;
        else
            value = 411;
        break;
    case 1:
        if (value < 411)
            value++;
        else
            value = 1;
        break;
    }
    return value;
}

static u16 CycleTrainer(u8 direction, u16 value)
{
    switch (direction)
    {
    default:
    case 0:
        if (value > 0)
            value--;
        else
            value = 147;
        break;
    case 1:
        if (value < 147)
            value++;
        else
            value = 0;
        break;
    }
    return value;
}

static void UNUSED CB2_BerryFixPreview(void)
{
    switch (gMain.state)
    {
    case 0:
        SetVBlankCallback(NULL);
        DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);
        DmaClear32(3, (void *)OAM, OAM_SIZE);
        DmaClear16(3, (void *)PLTT, PLTT_SIZE);
        ResetPaletteFade();
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        gMain.state++;
        break;
    case 1:
        BerryFix_SetScene(0);
        gMain.state++;
        break;
    case 2:
        if (JOY_NEW(A_BUTTON))
        {
            BerryFix_SetScene(1);
            gMain.state++;
        }
        break;
    case 3:
        if (JOY_NEW(A_BUTTON))
        {
            BerryFix_SetScene(2);
            gMain.state++;
        }
        break;
    case 4:
        if (JOY_NEW(A_BUTTON))
        {
            BerryFix_SetScene(3);
            gMain.state++;
        }
        break;
    case 5:
        if (JOY_NEW(A_BUTTON))
            SetMainCallback2(CB2_ReturnToFieldFromDiploma);
        break;
    }
}

static void InitParams(void)
{
    u16 i;

    for (i = 0; i < ARRAY_COUNT(sEditor->values); i++)
        sEditor->values[i] = 0;
    sEditor->values[PARAM_SPECIES] = NATIONAL_DEX_TREECKO;
    sEditor->values[PARAM_OT_ID] = T1_READ_32(gSaveBlock2Ptr->playerTrainerId);
    sEditor->values[PARAM_PERSONALITY] = (Random() << 16) | Random();
    sEditor->values[PARAM_LEVEL] = 1;
    sEditor->values[PARAM_EXP] = 1;
    sEditor->values[PARAM_MET_LOCATION] = 88;
    sEditor->values[PARAM_MET_LEVEL] = 2;
    sEditor->values[PARAM_MET_GAME] = gGameVersion;
    sEditor->values[PARAM_POKEBALL] = ITEM_MASTER_BALL;
    RecreateMon();
}

static u8 SaveMon(struct Pokemon *mon)
{
    u8 i;

    DexScreen_GetSetPokedexFlag(sEditor->values[PARAM_SPECIES], FLAG_SET_SEEN, FALSE);
    DexScreen_GetSetPokedexFlag(sEditor->values[PARAM_SPECIES], FLAG_SET_CAUGHT, FALSE);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES, NULL) == SPECIES_NONE)
        {
            memcpy(&gPlayerParty[i], mon, sizeof(struct Pokemon));
            gPlayerPartyCount = i + 1;
            return 0;
        }
    }
    SendMonToPC(&sEditor->mon);
    ShouldShowBoxWasFullMessage();
    return 1;
}

void CB2_DebugCreateMon(void)
{
    u8 help[] = _("ポケモンさくせい  LR：きりかえ START：くわえる");

    InitEditorGfx();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Editor);
    SetMainCallback2(CB2_WaitFade);
    Fill(0, 0, 29, 3);
    Print(help, 1, 1);
    sEditor = Alloc(sizeof(*sEditor));
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON);
    CreateTask(Task_InitEditor, 0);
    InitParams();
    sEditor->page = 0;
    sEditor->row = 0;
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
    else if (JOY_NEW(START_BUTTON))
    {
        u8 result;

        PlaySE(SE_SELECT);
        ApplyParams();
        result = SaveMon(&sEditor->mon);
        Fill(3, 8, 26, 11);
        if (result)
            Print(sText_AddedBox, 4, 9);
        else
            Print(sText_AddedParty, 4, 9);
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

static void Task_ExitEditor(u8 taskId)
{
    Free(sEditor);
    DestroyTask(taskId);
    SetMainCallback2(CB2_Exit);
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
            CopyText(dest + 10, sText_Female, 2);
            break;
        case 1:
            CopyText(dest + 10, sText_None, 2);
            break;
        case 2:
            CopyText(dest + 10, sText_Male, 2);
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
            CopyText(dest + 14 + width, sText_None, 9);
        break;
    case PARAM_ABILITY_NUM:
        CopyText(dest + 10, gAbilityNames[GetAbilityBySpecies(NationalPokedexNumToSpecies(sEditor->values[PARAM_SPECIES]), sEditor->values[param])], 8);
        break;
    case PARAM_STATUS:
        CopyText(dest + 10, sStatuses[sEditor->values[param]].name, 4);
        break;
    case PARAM_MET_LOCATION:
    case PARAM_MET_LEVEL:
    case PARAM_MET_GAME:
    case PARAM_POKEBALL:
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
    case PARAM_MODERN_FATEFUL_ENCOUNTER:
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

static void ApplyParams(void)
{
    u8 egg[] = _("たまご");
    u8 name[] = _("デバッグポケ1");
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
    SetMonData(&sEditor->mon, MON_DATA_MODERN_FATEFUL_ENCOUNTER, &sEditor->values[PARAM_MODERN_FATEFUL_ENCOUNTER]);
    SetMonData(&sEditor->mon, MON_DATA_MET_LOCATION, &sEditor->values[PARAM_MET_LOCATION]);
    SetMonData(&sEditor->mon, MON_DATA_MET_LEVEL, &sEditor->values[PARAM_MET_LEVEL]);
    SetMonData(&sEditor->mon, MON_DATA_MET_GAME, &sEditor->values[PARAM_MET_GAME]);
    SetMonData(&sEditor->mon, MON_DATA_POKEBALL, &sEditor->values[PARAM_POKEBALL]);
    SetMonData(&sEditor->mon, MON_DATA_STATUS, &sStatuses[sEditor->values[PARAM_STATUS]].status);
    SetMonData(&sEditor->mon, MON_DATA_IS_EGG, &sEditor->values[PARAM_IS_EGG]);
    if (sEditor->values[PARAM_IS_EGG])
        SetMonData(&sEditor->mon, MON_DATA_NICKNAME, egg);
    SetMonData(&sEditor->mon, MON_DATA_OT_NAME, name);
    CalculateMonStats(&sEditor->mon);
}

static void DrawCursor(u8 direction)
{
    u8 cursor[] = _("▶");
    u8 blank[] = _(" ");

    switch (direction)
    {
    case 0:
        Print(cursor, 1, 5 + sEditor->row * 2);
        break;
    case 1:
        if (sEditor->row < sPages[sEditor->page].count - 1)
        {
            Print(blank, 1, 5 + sEditor->row * 2);
            sEditor->row++;
            Print(cursor, 1, 5 + sEditor->row * 2);
        }
        break;
    case 2:
        if (sEditor->row > 0)
        {
            Print(blank, 1, 5 + sEditor->row * 2);
            sEditor->row--;
            Print(cursor, 1, 5 + sEditor->row * 2);
        }
        break;
    }
}

static void DrawPage(void)
{
    u16 i;

    Fill(0, 4, 29, 19);
    for (i = 0; sPages[sEditor->page].rows[i] != ROW_END; i++)
    {
        sEditor->text[0] = EXT_CTRL_CODE_BEGIN;
        sEditor->text[1] = EXT_CTRL_CODE_COLOR;
        sEditor->text[2] = TEXT_COLOR_WHITE;
        FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_WHITE);
        Print(sEditor->text, 2, 5 + i * 2);
    }
}

static void DrawEditPage(void)
{
    u16 i;

    Fill(2, 5, 28, 18);
    for (i = 0; sPages[sEditor->page].rows[i] != ROW_END; i++)
    {
        sEditor->text[0] = EXT_CTRL_CODE_BEGIN;
        sEditor->text[1] = EXT_CTRL_CODE_COLOR;
        if (i == sEditor->row)
        {
            sEditor->text[2] = TEXT_COLOR_RED;
            FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_RED);
        }
        else
        {
            sEditor->text[2] = TEXT_COLOR_WHITE;
            FormatRow(&sEditor->text[3], sPages[sEditor->page].rows[i], TEXT_COLOR_WHITE);
        }
        Print(sEditor->text, 2, 5 + i * 2);
    }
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
    if (color == TEXT_COLOR_RED)
    {
        if (place != sEditor->digit)
            *dest = color;
        else
            *dest = TEXT_COLOR_LIGHT_GREEN;
    }
    else
    {
        *dest = TEXT_COLOR_WHITE;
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

static void PrintHex(u16 value, u8 x, u8 y, u8 digits)
{
    u8 str[5];
    u8 i;

    for (i = 0; i < 4; i++)
        str[i] = CHAR_SPACE;
    str[4] = EOS;
    switch (digits)
    {
    default:
    case 4:
        str[0] = value >> 12;
    case 3:
        str[1] = (value & 0xF00) >> 8;
    case 2:
        str[2] = (value & 0xF0) >> 4;
    case 1:
        str[3] = value & 0xF;
    }
    for (i = 0; i < 4; i++)
    {
        if (str[i] < 10)
            str[i] += CHAR_0;
        else
            str[i] += CHAR_A - 10;
    }
    Print(&str[(u8)(4 - digits)], x, y);
}

static void SetBackgroundColor(u8 mask)
{
    u16 color = RGB_WHITE;

    if (mask & 1)
        color &= ~RGB_RED;
    if (mask & 2)
        color &= ~RGB_GREEN;
    if (mask & 4)
        color &= ~RGB_BLUE;
    LoadPalette(&color, 0xF1, PLTT_SIZEOF(1));
    LoadPalette(&color, 0, PLTT_SIZEOF(1));
}

static const u16 sBrightness[] =
{
     0,  2,  4,  6,  8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30,
    31, 30, 28, 26, 24, 22, 20, 18, 16, 14, 12, 10,  8,  6,  4,  2
};
static const u8 sText_Left[] = _("{COLOR RED}L{ESCAPE}い");
static const u8 sText_Right[] = _("{COLOR RED}{ESCAPE}うR");
static const u8 sText_DevelopmentNumber[] = _("かいはつナンバー");
static const u8 sText_GraphicNumber[] = _("グラフィックナンバー");
static const u8 sText_EditColor[] = _("{COLOR RED}A：カラーせってい");
static const u8 sText_ConfirmCancel[] = _("{COLOR RED}A：けってい B：キャンセル");
static const u8 sText_Colon[] = _("：");

static void Task_MonGfx_Init(u8 taskId);
static void Task_MonGfx_Show(u8 taskId);
static void Task_MonGfx_ReadColor(u8 taskId);
static void Task_MonGfx_Input(u8 taskId);
static void Task_MonGfx_Exit(u8 taskId);
static void Task_MonGfx_Refresh(u8 taskId);
static void Task_MonGfx_EditColor(u8 taskId);
static void Task_MonGfx_SetColor(u8 taskId);

void CB2_DebugMonGraphics(void)
{
    u16 white;
    u8 spriteId;

    InitEditorGfx();
    gReservedSpritePaletteCount = 8;
    DmaCopy16Defvars(3, sColorTestGfx, BG_SCREEN_ADDR(28), 0x800);
    LoadPalette(sColorTestPal, BG_PLTT_ID(4), 3 * PLTT_SIZE_4BPP);
    white = RGB_WHITE;
    LoadPalette(&white, 0, PLTT_SIZEOF(1));
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0x3F);
    SetGpuReg(REG_OFFSET_WINOUT, 0x1F);
    SetGpuReg(REG_OFFSET_BLDCNT, 0xF1);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 7);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Editor);
    SetMainCallback2(CB2_WaitFade);
    LoadMonIconPalettes();
    SetGpuReg(REG_OFFSET_BG1CNT, 0x1E0A);
    SetGpuReg(REG_OFFSET_DISPCNT, 0x3340);
    CreateTask(Task_MonGfx_Init, 0);
    sGfx = AllocZeroed(sizeof(*sGfx));
    sGfx->picId = SPECIES_BULBASAUR;
    sGfx->frontSprite = 0;
    sGfx->backSprite = 0;
    sGfx->editing = FALSE;
    sGfx->colorIndex = 0;
    sGfx->channel = 0;
    sGfx->blinkTimer = 0;
    sGfx->shiny = FALSE;
#if defined(FIRERED)
    sGfx->form = 1;
#else
    sGfx->form = 2;
#endif
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 0;
    StartSpriteAnim(&gSprites[spriteId], 0);
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 1;
    StartSpriteAnim(&gSprites[spriteId], 1);
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 2;
    StartSpriteAnim(&gSprites[spriteId], 2);
}

static void Task_MonGfx_Init(u8 taskId)
{
    u8 tiles[] = { 0, 16, 32, 32, 32, 33, 32, 32, 32, 33, 32, 32, 32, 33, 32, 32, 32, 33 };
    u8 i;

    Fill(10, 0, 15, 7);
    Fill(0, 0, 9, 9);
    Fill(0, 10, 9, 19);
    Fill(16, 0, 29, 7);
    Print(sText_Left, 17, 1);
    Print(sText_Right, 27, 1);
    Print(sText_DevelopmentNumber, 17, 5);
    Fill(10, 8, 29, 12);
    for (i = 0; i < 15; i++)
        ((u16 *)BG_SCREEN_ADDR(31))[9 * 32 + 11 + i] = 0x6311 + i;
    for (i = 0; i < 15; i++)
        ((u16 *)BG_SCREEN_ADDR(30))[9 * 32 + 11 + i] = 0x4301 + i;
    Print(sText_EditColor, 20, 10);
    Fill(10, 13, 29, 19);
    tiles[0] = 35;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[14 * 32 + 11 + i] = 0x5300 + tiles[i];
    tiles[0] = 36;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[15 * 32 + 11 + i] = 0x5300 + tiles[i];
    tiles[0] = 37;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[16 * 32 + 11 + i] = 0x5300 + tiles[i];
    Print(sText_ConfirmCancel, 15, 17);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
    gTasks[taskId].func = Task_MonGfx_Show;
}

static void Task_MonGfx_Show(u8 taskId)
{
    sGfx->frontSprite = CreateMonPicSprite_HandleDeoxys(sGfx->picId, 0, 0x8000, TRUE, 40, 40, 1, 0xFFFF);
    sGfx->front = (void *)gSprites[sGfx->frontSprite].template->images->data;
    sGfx->backSprite = CreateMonPicSprite_HandleDeoxys(sGfx->picId, 0, 0x8000, FALSE, 40, 120, 1, 0xFFFF);
    sGfx->back = (void *)gSprites[sGfx->backSprite].template->images->data;
    sGfx->iconSprite = CreateMonIcon(sGfx->picId, SpriteCB_MonIcon, 104, 44, 0, 0, TRUE);
    ((u16 *)BG_SCREEN_ADDR(31))[1 * 32 + 12] = 0xF3FC;
    ((u16 *)BG_SCREEN_ADDR(31))[1 * 32 + 13] = 0xF3FD;
    ((u16 *)BG_SCREEN_ADDR(31))[2 * 32 + 12] = 0xF3FE;
    ((u16 *)BG_SCREEN_ADDR(31))[2 * 32 + 13] = 0xF3FF;
    PrintSpeciesName(sGfx->picId, 17, 3);
    PrintNumber(sGfx->picId, 26, 5);
    sGfx->paletteNum = gSprites[sGfx->frontSprite].oam.paletteNum;
    if (sGfx->shiny)
        LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 0), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
    else
        LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 9), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferUnfaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferFaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
    gTasks[taskId].func = Task_MonGfx_ReadColor;
    StopCryAndClearCrySongs();
    PlayCry_Normal(sGfx->picId, 0);
}

static void Task_MonGfx_ReadColor(u8 taskId)
{
    u16 color;

    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(4)], sGfx->savedPalette, PLTT_SIZE_4BPP);
    color = gPlttBufferUnfaded[sGfx->colorIndex + BG_PLTT_ID(4) + 1];
    sGfx->color.r = color & 31;
    sGfx->color.g = (color & RGB_GREEN) >> 5;
    sGfx->color.b = (color & RGB_BLUE) >> 10;
    sGfx->color.unused_15 = 0;
    PrintHex(sGfx->colorIndex + 1, 11, 10, 2);
    Print(sText_Colon, 13, 10);
    PrintHex(color, 14, 10, 4);
    gTasks[taskId].func = Task_MonGfx_Input;
}

static void Task_MonGfx_Input(u8 taskId)
{
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_WaitFade);
        gTasks[taskId].func = Task_MonGfx_Exit;
    }
    else if (JOY_REPT(R_BUTTON))
    {
        sGfx->picId = CycleSpecies(0, sGfx->picId);
        gTasks[taskId].func = Task_MonGfx_Refresh;
    }
    else if (JOY_REPT(L_BUTTON))
    {
        sGfx->picId = CycleSpecies(1, sGfx->picId);
        gTasks[taskId].func = Task_MonGfx_Refresh;
    }
    else if (JOY_NEW(A_BUTTON))
    {
        sGfx->editing = TRUE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(65, 103));
        gTasks[taskId].func = Task_MonGfx_EditColor;
    }
    else if (JOY_REPT(DPAD_RIGHT) && sGfx->colorIndex < 14)
    {
        *(vu16 *)(PLTT + 0x102 + sGfx->colorIndex * 2) = 0;
        sGfx->colorIndex++;
        gTasks[taskId].func = Task_MonGfx_ReadColor;
    }
    else if (JOY_REPT(DPAD_LEFT) && sGfx->colorIndex > 0)
    {
        *(vu16 *)(PLTT + 0x102 + sGfx->colorIndex * 2) = 0;
        sGfx->colorIndex--;
        gTasks[taskId].func = Task_MonGfx_ReadColor;
    }
    else if (JOY_NEW(START_BUTTON))
    {
        sGfx->shiny ^= 1;
        if (sGfx->shiny)
            LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 0), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
        else
            LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 9), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferUnfaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferFaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
        gTasks[taskId].func = Task_MonGfx_ReadColor;
    }
    else if (JOY_NEW(SELECT_BUTTON))
    {
        StopCryAndClearCrySongs();
        PlayCry_Normal(sGfx->picId, 0);
        SetBackgroundColor(sGfx->background);
        sGfx->background++;
    }
    else
    {
        if (JOY_NEW(DPAD_UP) && sGfx->picId == SPECIES_DEOXYS)
        {
            u8 *buffer;
            register const u8 *icon asm("r3");

            if (sGfx->form)
                sGfx->form--;
            else
                sGfx->form = 2;
            buffer = Alloc(0x2000);
            DecompressPicFromTable_DontHandleDeoxys(&gMonFrontPicTable[sGfx->picId], buffer, sGfx->picId);
            CpuCopy32(buffer + sGfx->form * 0x800, sGfx->front, 0x800);
            DecompressPicFromTable_DontHandleDeoxys(&gMonBackPicTable[sGfx->picId], buffer, sGfx->picId);
            CpuCopy32(buffer + sGfx->form * 0x800, sGfx->back, 0x800);
            StartSpriteAnim(&gSprites[sGfx->frontSprite], 0);
            StartSpriteAnim(&gSprites[sGfx->backSprite], 0);
            Free(buffer);
            icon = GetMonIconPtr(sGfx->picId, 0, 0);
            gSprites[sGfx->iconSprite].images = (const struct SpriteFrameImage *)(icon + sGfx->form * 0x400);
            asm("" : : "r"(icon));
        }
        if (JOY_NEW(DPAD_DOWN) && sGfx->picId == SPECIES_DEOXYS)
        {
            u8 *buffer;
            register const u8 *icon asm("r3");

            if (sGfx->form != 2)
                sGfx->form++;
            else
                sGfx->form = 0;
            buffer = Alloc(0x2000);
            DecompressPicFromTable_DontHandleDeoxys(&gMonFrontPicTable[sGfx->picId], buffer, sGfx->picId);
            CpuCopy32(buffer + sGfx->form * 0x800, sGfx->front, 0x800);
            DecompressPicFromTable_DontHandleDeoxys(&gMonBackPicTable[sGfx->picId], buffer, sGfx->picId);
            CpuCopy32(buffer + sGfx->form * 0x800, sGfx->back, 0x800);
            StartSpriteAnim(&gSprites[sGfx->frontSprite], 0);
            StartSpriteAnim(&gSprites[sGfx->backSprite], 0);
            Free(buffer);
            icon = GetMonIconPtr(sGfx->picId, 0, 0);
            gSprites[sGfx->iconSprite].images = (const struct SpriteFrameImage *)(icon + sGfx->form * 0x400);
            asm("" : : "r"(icon));
        }
        sGfx->blinkTimer += 4;
        sGfx->blinkTimer &= 31;
        *(vu16 *)(PLTT + 0x142 + sGfx->colorIndex * 2) = sBrightness[sGfx->blinkTimer];
    }
}

static void Task_MonGfx_Exit(u8 taskId)
{
    Free(sGfx);
    DestroyTask(taskId);
    SetMainCallback2(CB2_Exit);
}

static void Task_MonGfx_Refresh(u8 taskId)
{
    FreeAndDestroyMonPicSprite(sGfx->frontSprite);
    FreeAndDestroyMonPicSprite(sGfx->backSprite);
    DestroyMonIcon(&gSprites[sGfx->iconSprite]);
    gTasks[taskId].func = Task_MonGfx_Show;
}

static void Task_MonGfx_EditColor(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        sGfx->editing = FALSE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
        gTasks[taskId].func = Task_MonGfx_ReadColor;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        sGfx->editing = FALSE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
        CpuCopy16(sGfx->savedPalette, &gPlttBufferUnfaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferFaded[BG_PLTT_ID(4)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferFaded[OBJ_PLTT_ID(sGfx->paletteNum)], PLTT_SIZE_4BPP);
        gTasks[taskId].func = Task_MonGfx_ReadColor;
    }
    else if (JOY_REPT(DPAD_DOWN) && sGfx->channel < 2)
    {
        sGfx->channel++;
    }
    else if (JOY_REPT(DPAD_UP) && sGfx->channel > 0)
    {
        sGfx->channel--;
    }
    else if (JOY_REPT(DPAD_RIGHT))
    {
        switch (sGfx->channel)
        {
        case 0:
            if (sGfx->color.r < 31)
                sGfx->color.r++;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        case 1:
            if (sGfx->color.g < 31)
                sGfx->color.g++;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        case 2:
            if (sGfx->color.b < 31)
                sGfx->color.b++;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        }
    }
    else if (JOY_REPT(DPAD_LEFT))
    {
        switch (sGfx->channel)
        {
        case 0:
            if (sGfx->color.r > 0)
                sGfx->color.r--;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        case 1:
            if (sGfx->color.g > 0)
                sGfx->color.g--;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        case 2:
            if (sGfx->color.b > 0)
                sGfx->color.b--;
            gTasks[taskId].func = Task_MonGfx_SetColor;
            break;
        }
    }
}

static void Task_MonGfx_SetColor(u8 taskId)
{
    u32 offset;
    int slot;
    u16 color = sGfx->color.r + (sGfx->color.g << 5) + (sGfx->color.b << 10);

    gPlttBufferUnfaded[sGfx->colorIndex + BG_PLTT_ID(4) + 1] = color;
    gPlttBufferFaded[sGfx->colorIndex + BG_PLTT_ID(4) + 1] = color;
    slot = PLTT_ID(sGfx->paletteNum);
    offset = sGfx->colorIndex + OBJ_PLTT_OFFSET + 1;
    gPlttBufferUnfaded[slot + offset] = color;
    slot = PLTT_ID(sGfx->paletteNum);
    offset = sGfx->colorIndex + OBJ_PLTT_OFFSET + 1;
    gPlttBufferFaded[slot + offset] = color;
    PrintHex(color, 14, 10, 4);
    gTasks[taskId].func = Task_MonGfx_EditColor;
}

static void SpriteCB_Slider(struct Sprite *sprite)
{
    u8 value;

    if (sGfx->editing)
    {
        switch (sprite->data[0])
        {
        default:
        case 0:
            value = sGfx->color.r;
            break;
        case 1:
            value = sGfx->color.g;
            break;
        case 2:
            value = sGfx->color.b;
            break;
        }
        sprite->x2 = value * 4;
        sprite->y2 = sprite->data[0] * 8;
        sprite->data[1]++;
        if (sprite->data[0] != sGfx->channel || (sprite->data[1] & 8))
            goto show;
    }
    sprite->invisible = TRUE;
    return;

show:
    sprite->invisible = FALSE;
}

static void Task_TrainerGfx_Init(u8 taskId);
static void Task_TrainerGfx_Show(u8 taskId);
static void Task_TrainerGfx_ReadColor(u8 taskId);
static void Task_TrainerGfx_Input(u8 taskId);
static void Task_TrainerGfx_Exit(u8 taskId);
static void Task_TrainerGfx_Refresh(u8 taskId);
static void Task_TrainerGfx_EditColor(u8 taskId);
static void Task_TrainerGfx_SetColor(u8 taskId);

void CB2_DebugTrainerGraphics(void)
{
    u8 spriteId;

    InitEditorGfx();
    DmaCopy16Defvars(3, sColorTestGfx, BG_SCREEN_ADDR(28), 0x800);
    LoadPalette(sColorTestPal, BG_PLTT_ID(8), 3 * PLTT_SIZE_4BPP);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0x3F);
    SetGpuReg(REG_OFFSET_WINOUT, 0x1F);
    SetGpuReg(REG_OFFSET_BLDCNT, 0xF1);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 7);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetVBlankCallback(VBlankCB_Editor);
    SetMainCallback2(CB2_WaitFade);
    SetGpuReg(REG_OFFSET_BG1CNT, 0x1E0A);
    SetGpuReg(REG_OFFSET_DISPCNT, 0x3340);
    CreateTask(Task_TrainerGfx_Init, 0);
    sGfx = AllocZeroed(sizeof(*sGfx));
    sGfx->picId = 0;
    sGfx->frontSprite = 0;
    sGfx->backSprite = 0;
    sGfx->editing = FALSE;
    sGfx->colorIndex = 0;
    sGfx->channel = 0;
    sGfx->blinkTimer = 0;
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 0;
    StartSpriteAnim(&gSprites[spriteId], 0);
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 1;
    StartSpriteAnim(&gSprites[spriteId], 1);
    spriteId = CreateSprite(&sSliderTemplate, 108, 116, 0);
    gSprites[spriteId].data[0] = 2;
    StartSpriteAnim(&gSprites[spriteId], 2);
}

static void Task_TrainerGfx_Init(u8 taskId)
{
    u8 tiles[] = { 0, 16, 32, 32, 32, 33, 32, 32, 32, 33, 32, 32, 32, 33, 32, 32, 32, 33 };
    u8 i;

    Fill(9, 0, 14, 7);
    Fill(0, 0, 9, 9);
    Fill(0, 10, 9, 19);
    Fill(14, 0, 29, 7);
    Print(sText_Left, 15, 1);
    Print(sText_Right, 25, 1);
    Print(sText_DevelopmentNumber, 15, 5);
    Fill(10, 8, 29, 12);
    for (i = 0; i < 15; i++)
        ((u16 *)BG_SCREEN_ADDR(31))[9 * 32 + 11 + i] = 0xa311 + i;
    for (i = 0; i < 15; i++)
        ((u16 *)BG_SCREEN_ADDR(30))[9 * 32 + 11 + i] = 0x8301 + i;
    Print(sText_EditColor, 20, 10);
    Fill(10, 13, 29, 19);
    tiles[0] = 35;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[14 * 32 + 11 + i] = 0x9300 + tiles[i];
    tiles[0] = 36;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[15 * 32 + 11 + i] = 0x9300 + tiles[i];
    tiles[0] = 37;
    for (i = 0; i < ARRAY_COUNT(tiles); i++)
        ((u16 *)BG_SCREEN_ADDR(30))[16 * 32 + 11 + i] = 0x9300 + tiles[i];
    Print(sText_ConfirmCancel, 15, 17);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
    gTasks[taskId].func = Task_TrainerGfx_Show;
}

static void Task_TrainerGfx_Show(u8 taskId)
{
    sGfx->frontSprite = CreateTrainerPicSprite(sGfx->picId, TRUE, 40, 40, 1, 0xFFFF);
    gSprites[sGfx->frontSprite].callback = SpriteCB_Trainer;
    gSprites[sGfx->frontSprite].oam.priority = 0;
    PrintNumber(sGfx->picId, 26, 5);
    sGfx->paletteNum = gSprites[sGfx->frontSprite].oam.paletteNum;
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferUnfaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
    CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferFaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
    gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    sGfx->shiny = FALSE;
}

static void Task_TrainerGfx_ReadColor(u8 taskId)
{
    u16 color;

    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(8)], sGfx->savedPalette, PLTT_SIZE_4BPP);
    color = gPlttBufferUnfaded[sGfx->colorIndex + BG_PLTT_ID(8) + 1];
    sGfx->color.r = color & 31;
    sGfx->color.g = (color & RGB_GREEN) >> 5;
    sGfx->color.b = (color & RGB_BLUE) >> 10;
    sGfx->color.unused_15 = 0;
    PrintHex(sGfx->colorIndex + 1, 11, 10, 2);
    Print(sText_Colon, 13, 10);
    PrintHex(color, 14, 10, 4);
    gTasks[taskId].func = Task_TrainerGfx_Input;
}

static void Task_TrainerGfx_Input(u8 taskId)
{
    if (JOY_NEW(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_WaitFade);
        gTasks[taskId].func = Task_TrainerGfx_Exit;
    }
    else if (JOY_REPT(R_BUTTON))
    {
        sGfx->picId = CycleTrainer(0, sGfx->picId);
        gTasks[taskId].func = Task_TrainerGfx_Refresh;
    }
    else if (JOY_REPT(L_BUTTON))
    {
        sGfx->picId = CycleTrainer(1, sGfx->picId);
        gTasks[taskId].func = Task_TrainerGfx_Refresh;
    }
    else if (JOY_NEW(A_BUTTON))
    {
        sGfx->editing = TRUE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(65, 103));
        gTasks[taskId].func = Task_TrainerGfx_EditColor;
    }
    else if (JOY_REPT(DPAD_RIGHT) && sGfx->colorIndex < 14)
    {
        *(vu16 *)(PLTT + 0x102 + sGfx->colorIndex * 2) = 0;
        sGfx->colorIndex++;
        gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    }
    else if (JOY_REPT(DPAD_LEFT) && sGfx->colorIndex > 0)
    {
        *(vu16 *)(PLTT + 0x102 + sGfx->colorIndex * 2) = 0;
        sGfx->colorIndex--;
        gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    }
    else if (JOY_NEW(START_BUTTON))
    {
        sGfx->shiny ^= 1;
        if (sGfx->shiny)
            LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 0), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
        else
            LoadCompressedPalette(GetMonSpritePalFromSpeciesAndPersonality(sGfx->picId, 0, 9), OBJ_PLTT_ID(sGfx->paletteNum), PLTT_SIZE_4BPP);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferUnfaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
        CpuCopy16(&gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], &gPlttBufferFaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
        gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    }
    else if (JOY_NEW(SELECT_BUTTON))
    {
        SetBackgroundColor(sGfx->background);
        sGfx->background++;
    }
    else
    {
        sGfx->blinkTimer += 4;
        sGfx->blinkTimer &= 31;
        *(vu16 *)(PLTT + 0x142 + sGfx->colorIndex * 2) = sBrightness[sGfx->blinkTimer];
    }
}

static void Task_TrainerGfx_Exit(u8 taskId)
{
    Free(sGfx);
    DestroyTask(taskId);
    SetMainCallback2(CB2_Exit);
}

static void Task_TrainerGfx_Refresh(u8 taskId)
{
    FreeAndDestroyTrainerPicSprite(sGfx->frontSprite);
    gTasks[taskId].func = Task_TrainerGfx_Show;
}

static void Task_TrainerGfx_EditColor(u8 taskId)
{
    if (JOY_NEW(A_BUTTON))
    {
        sGfx->editing = FALSE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
        gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        sGfx->editing = FALSE;
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(81, 239));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(105, 159));
        CpuCopy16(sGfx->savedPalette, &gPlttBufferUnfaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferFaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferUnfaded[OBJ_PLTT_ID(sGfx->paletteNum)], PLTT_SIZE_4BPP);
        CpuCopy16(sGfx->savedPalette, &gPlttBufferFaded[OBJ_PLTT_ID(sGfx->paletteNum)], PLTT_SIZE_4BPP);
        gTasks[taskId].func = Task_TrainerGfx_ReadColor;
    }
    else if (JOY_REPT(DPAD_DOWN) && sGfx->channel < 2)
    {
        sGfx->channel++;
    }
    else if (JOY_REPT(DPAD_UP) && sGfx->channel > 0)
    {
        sGfx->channel--;
    }
    else if (JOY_REPT(DPAD_RIGHT))
    {
        switch (sGfx->channel)
        {
        case 0:
            if (sGfx->color.r < 31)
                sGfx->color.r++;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        case 1:
            if (sGfx->color.g < 31)
                sGfx->color.g++;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        case 2:
            if (sGfx->color.b < 31)
                sGfx->color.b++;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        }
    }
    else if (JOY_REPT(DPAD_LEFT))
    {
        switch (sGfx->channel)
        {
        case 0:
            if (sGfx->color.r > 0)
                sGfx->color.r--;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        case 1:
            if (sGfx->color.g > 0)
                sGfx->color.g--;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        case 2:
            if (sGfx->color.b > 0)
                sGfx->color.b--;
            gTasks[taskId].func = Task_TrainerGfx_SetColor;
            break;
        }
    }
}

static void Task_TrainerGfx_SetColor(u8 taskId)
{
    u32 offset;
    int slot;
    u16 color = sGfx->color.r + (sGfx->color.g << 5) + (sGfx->color.b << 10);

    gPlttBufferUnfaded[sGfx->colorIndex + BG_PLTT_ID(8) + 1] = color;
    gPlttBufferFaded[sGfx->colorIndex + BG_PLTT_ID(8) + 1] = color;
    slot = PLTT_ID(sGfx->paletteNum);
    offset = sGfx->colorIndex + OBJ_PLTT_OFFSET + 1;
    gPlttBufferUnfaded[slot + offset] = color;
    slot = PLTT_ID(sGfx->paletteNum);
    offset = sGfx->colorIndex + OBJ_PLTT_OFFSET + 1;
    gPlttBufferFaded[slot + offset] = color;
    PrintHex(color, 14, 10, 4);
    gTasks[taskId].func = Task_TrainerGfx_EditColor;
}

static const struct SpriteSheet sSpriteSheets[] =
{
    { sColorTestGfx, 0x800, 0x1000 },
    { 0 }
};

static const struct SpritePalette sSpritePalettes[] =
{
    { sColorTestPal, 0x1000 },
    { 0 }
};

static const struct OamData sSliderOam = { .y = DISPLAY_HEIGHT };
static const union AnimCmd sSliderRed[] = { ANIMCMD_FRAME(38, 30), ANIMCMD_END };
static const union AnimCmd sSliderGreen[] = { ANIMCMD_FRAME(39, 30), ANIMCMD_END };
static const union AnimCmd sSliderBlue[] = { ANIMCMD_FRAME(40, 30), ANIMCMD_END };
static const union AnimCmd *const sSliderAnims[] = { sSliderRed, sSliderGreen, sSliderBlue };
static const struct SpriteTemplate sSliderTemplate =
{
    .tileTag = 0x1000,
    .paletteTag = 0x1000,
    .oam = &sSliderOam,
    .anims = sSliderAnims,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Slider
};

static const u16 sColorTestPal[] = INCBIN_U16("graphics/debug/color_test.gbapal");
static const u32 sColorTestGfx[] = INCBIN_U32("graphics/debug/color_test.4bpp");

#endif
