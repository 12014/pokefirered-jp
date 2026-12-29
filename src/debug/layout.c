#include "global.h"

#if DEBUG
#include "gflib.h"
#include "battle_anim.h"
#include "characters.h"
#include "debug.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "task.h"

enum
{
    WIN_SETTINGS,
    WIN_TEXT,
    WIN_KEYBOARD,
};

enum
{
    PAGE_HIRAGANA,
    PAGE_KATAKANA,
    PAGE_ALPHABET,
    PAGE_EXTRA,
};

struct DebugLayout
{
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u16 originX;
    u16 originY;
    u16 letterSpacing;
    u16 lineSpacing;
    u16 fontId;
    u16 state;
    u16 selection;
    u16 previewWindowId;
    u8 page;
    s8 keyX;
    s8 keyY;
    s8 caretX;
    s8 caretY;
    u8 keyboardState;
    u16 deleteTimer;
    u16 keyboardWidth;
    u16 textPos;
    u16 firstRow;
    struct Sprite *cursor;
    struct Sprite *caret;
    u16 tilemaps[4][0x400];
    u8 text[0x201];
    u8 buffer[0x100];
};

struct LayoutSetting
{
    u16 left;
    u16 right;
    u16 up;
    u16 down;
    u32 offset;
    u16 min;
    u16 max;
    u16 wrap;
};

struct LayoutKeyboard
{
    u8 width;
    u8 height;
    const u8 *const *rows;
};

static void CB2_RunDebugLayout(void);
static void VBlankCB_DebugLayout(void);
static void Task_DebugLayout(u8 taskId);
static u8 HandleSettingsInput(struct DebugLayout *layout);
static void PrintSettings(struct DebugLayout *layout);
static u8 *PrintSettingValue(u8 *str, u16 value, s16 selection, s16 index);
static void DrawPreview(struct DebugLayout *layout);
static void InitKeyboard(struct DebugLayout *layout);
static bool8 OpenKeyboard(struct DebugLayout *layout);
static bool8 CloseKeyboard(struct DebugLayout *layout);
static bool8 UpdateKeyboard(struct DebugLayout *layout);
static void AdvanceCaret(struct DebugLayout *layout, u8 count, u16 length);
static void RetreatCaret(struct DebugLayout *layout, u8 count);
static u8 HandleKeyboardInput(struct DebugLayout *layout);
static void UpdateCaret(struct DebugLayout *layout);
static void DeleteCharacter(struct DebugLayout *layout);
static bool8 InsertCharacter(struct DebugLayout *layout);
static void ChangePreviousCharacter(struct DebugLayout *layout);
static u8 GetAlternateChar(u8 ch);
static void MoveKeyboardCursor(struct DebugLayout *layout, u8 direction, u16 step);
static void PrintEditedText(struct DebugLayout *layout);
static void PrintKeyboard(struct DebugLayout *layout);
static const u8 *GetSelectedKey(struct DebugLayout *layout, u8 *size);
static void LoadKeyboardSprites(void);
static void CreateKeyboardSprites(struct DebugLayout *layout);
static void DestroyKeyboardSprites(struct DebugLayout *layout);
static void SpriteCB_Caret(struct Sprite *sprite);
static void SpriteCB_Cursor(struct Sprite *sprite);

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .priority = 0, .baseTile = 1 },
    { .bg = 1, .charBaseIndex = 1, .mapBaseIndex = 30, .priority = 1, .baseTile = 1 },
    { .bg = 2, .charBaseIndex = 2, .mapBaseIndex = 29, .priority = 2, .baseTile = 0 },
    { .bg = 3, .charBaseIndex = 3, .mapBaseIndex = 28, .priority = 3, .baseTile = 128 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_SETTINGS] = { 0, 0,  0, 30,  6, 0,   0 },
    [WIN_TEXT]     = { 2, 0,  0, 32, 14, 1,   1 },
    [WIN_KEYBOARD] = { 2, 1, 15, 28,  5, 0, 449 },
    DUMMY_WIN_TEMPLATE
};

static const u16 sSettingsPal[] = INCBIN_U16("graphics/debug/layout/settings.gbapal");
static const u16 sPreviewPal[] = INCBIN_U16("graphics/debug/layout/preview.gbapal");
static const u16 sBackgroundPal[] = INCBIN_U16("graphics/debug/layout/background.gbapal");
static const u32 sBackgroundGfx[] = INCBIN_U32("graphics/debug/layout/background.4bpp.lz");
static const u8 sText_Default[] = _("ここは ラダトームの おしろです");

static const struct LayoutSetting sSettings[] =
{
    { 10,  1, 9, 4, offsetof(struct DebugLayout, x),              0, 31, FALSE },
    {  0,  2, 9, 5, offsetof(struct DebugLayout, y),              0, 19, FALSE },
    {  1,  3, 9, 6, offsetof(struct DebugLayout, width),          1, 30, FALSE },
    {  2, 10, 9, 7, offsetof(struct DebugLayout, height),         1, 20, FALSE },
    { 10,  5, 0, 8, offsetof(struct DebugLayout, originX),        0,  8, FALSE },
    {  4,  6, 1, 8, offsetof(struct DebugLayout, originY),        0,  8, FALSE },
    {  5,  7, 2, 8, offsetof(struct DebugLayout, letterSpacing),  0, 16, FALSE },
    {  6, 10, 3, 8, offsetof(struct DebugLayout, lineSpacing),    0, 16, FALSE },
    { 10, 10, 4, 9, offsetof(struct DebugLayout, fontId),         0,  3, TRUE },
    { 10, 10, 8, 0, 0xFFFF,                                       0,  0, FALSE },
};

static const u8 sText_WindowX[] = _("ウインドウ X：");
static const u8 sText_WindowY[] = _(" Y：");
static const u8 sText_Width[] = _(" W：");
static const u8 sText_Height[] = _(" H：");
static const u8 sText_OriginX[] = _("ORG X：");
static const u8 sText_OriginY[] = _(" Y：");
static const u8 sText_LetterSpacing[] = _(" スペース X：");
static const u8 sText_LineSpacing[] = _(" Y：");
static const u8 sText_FontType[] = _("フォントタイプ：");
static const u8 sText_Poke8x12[] = _("POKE8x12");
static const u8 sText_Poke8x16[] = _("POKE8x16");
static const u8 sText_Poke9x12[] = _("POKE9x12");
static const u8 sText_PokeMsg[] = _("POKE MSG");
static const u8 sText_PokeSys[] = _("POKE SYS");
static const u8 sText_Poke10x12Fix[] = _("POKE10x12FIX");

static const u8 *const sFontNames[] =
{
    sText_Poke8x12,
    sText_Poke8x16,
    sText_Poke9x12,
    sText_PokeMsg,
    sText_PokeSys,
    sText_Poke10x12Fix,
};

static const u8 sAlternateChars[] =
{
    [CHAR_HIRAGANA_A]              = CHAR_HIRAGANA_SMALL_A,
    [CHAR_HIRAGANA_I]              = CHAR_HIRAGANA_SMALL_I,
    [CHAR_HIRAGANA_U]              = CHAR_HIRAGANA_SMALL_U,
    [CHAR_HIRAGANA_E]              = CHAR_HIRAGANA_SMALL_E,
    [CHAR_HIRAGANA_O]              = CHAR_HIRAGANA_SMALL_O,
    [CHAR_HIRAGANA_KA]             = CHAR_HIRAGANA_GA,
    [CHAR_HIRAGANA_KI]             = CHAR_HIRAGANA_GI,
    [CHAR_HIRAGANA_KU]             = CHAR_HIRAGANA_GU,
    [CHAR_HIRAGANA_KE]             = CHAR_HIRAGANA_GE,
    [CHAR_HIRAGANA_KO]             = CHAR_HIRAGANA_GO,
    [CHAR_HIRAGANA_SA]             = CHAR_HIRAGANA_ZA,
    [CHAR_HIRAGANA_SHI]            = CHAR_HIRAGANA_JI,
    [CHAR_HIRAGANA_SU]             = CHAR_HIRAGANA_ZU,
    [CHAR_HIRAGANA_SE]             = CHAR_HIRAGANA_ZE,
    [CHAR_HIRAGANA_SO]             = CHAR_HIRAGANA_ZO,
    [CHAR_HIRAGANA_TA]             = CHAR_HIRAGANA_DA,
    [CHAR_HIRAGANA_CHI]            = CHAR_HIRAGANA_DI,
    [CHAR_HIRAGANA_TSU]            = CHAR_HIRAGANA_DU,
    [CHAR_HIRAGANA_TE]             = CHAR_HIRAGANA_DE,
    [CHAR_HIRAGANA_TO]             = CHAR_HIRAGANA_DO,
    [CHAR_HIRAGANA_NA]             = CHAR_HIRAGANA_NA,
    [CHAR_HIRAGANA_NI]             = CHAR_HIRAGANA_NI,
    [CHAR_HIRAGANA_NU]             = CHAR_HIRAGANA_NU,
    [CHAR_HIRAGANA_NE]             = CHAR_HIRAGANA_NE,
    [CHAR_HIRAGANA_NO]             = CHAR_HIRAGANA_NO,
    [CHAR_HIRAGANA_HA]             = CHAR_HIRAGANA_BA,
    [CHAR_HIRAGANA_HI]             = CHAR_HIRAGANA_BI,
    [CHAR_HIRAGANA_FU]             = CHAR_HIRAGANA_BU,
    [CHAR_HIRAGANA_HE]             = CHAR_HIRAGANA_BE,
    [CHAR_HIRAGANA_HO]             = CHAR_HIRAGANA_BO,
    [CHAR_HIRAGANA_MA]             = CHAR_HIRAGANA_MA,
    [CHAR_HIRAGANA_MI]             = CHAR_HIRAGANA_MI,
    [CHAR_HIRAGANA_MU]             = CHAR_HIRAGANA_MU,
    [CHAR_HIRAGANA_ME]             = CHAR_HIRAGANA_ME,
    [CHAR_HIRAGANA_MO]             = CHAR_HIRAGANA_MO,
    [CHAR_HIRAGANA_YA]             = CHAR_HIRAGANA_SMALL_YA,
    [CHAR_HIRAGANA_YU]             = CHAR_HIRAGANA_SMALL_YU,
    [CHAR_HIRAGANA_YO]             = CHAR_HIRAGANA_SMALL_YO,
    [CHAR_HIRAGANA_RA]             = CHAR_HIRAGANA_RA,
    [CHAR_HIRAGANA_RI]             = CHAR_HIRAGANA_RI,
    [CHAR_HIRAGANA_RU]             = CHAR_HIRAGANA_RU,
    [CHAR_HIRAGANA_RE]             = CHAR_HIRAGANA_RE,
    [CHAR_HIRAGANA_RO]             = CHAR_HIRAGANA_RO,
    [CHAR_HIRAGANA_WA]             = CHAR_HIRAGANA_WA,
    [CHAR_HIRAGANA_WO]             = CHAR_HIRAGANA_WO,
    [CHAR_HIRAGANA_N]              = CHAR_HIRAGANA_N,
    [CHAR_HIRAGANA_SMALL_A]        = CHAR_HIRAGANA_A,
    [CHAR_HIRAGANA_SMALL_I]        = CHAR_HIRAGANA_I,
    [CHAR_HIRAGANA_SMALL_U]        = CHAR_HIRAGANA_U,
    [CHAR_HIRAGANA_SMALL_E]        = CHAR_HIRAGANA_E,
    [CHAR_HIRAGANA_SMALL_O]        = CHAR_HIRAGANA_O,
    [CHAR_HIRAGANA_SMALL_YA]       = CHAR_HIRAGANA_YA,
    [CHAR_HIRAGANA_SMALL_YU]       = CHAR_HIRAGANA_YU,
    [CHAR_HIRAGANA_SMALL_YO]       = CHAR_HIRAGANA_YO,
    [CHAR_HIRAGANA_GA]             = CHAR_HIRAGANA_KA,
    [CHAR_HIRAGANA_GI]             = CHAR_HIRAGANA_KI,
    [CHAR_HIRAGANA_GU]             = CHAR_HIRAGANA_KU,
    [CHAR_HIRAGANA_GE]             = CHAR_HIRAGANA_KE,
    [CHAR_HIRAGANA_GO]             = CHAR_HIRAGANA_KO,
    [CHAR_HIRAGANA_ZA]             = CHAR_HIRAGANA_SA,
    [CHAR_HIRAGANA_JI]             = CHAR_HIRAGANA_SHI,
    [CHAR_HIRAGANA_ZU]             = CHAR_HIRAGANA_SU,
    [CHAR_HIRAGANA_ZE]             = CHAR_HIRAGANA_SE,
    [CHAR_HIRAGANA_ZO]             = CHAR_HIRAGANA_SO,
    [CHAR_HIRAGANA_DA]             = CHAR_HIRAGANA_TA,
    [CHAR_HIRAGANA_DI]             = CHAR_HIRAGANA_CHI,
    [CHAR_HIRAGANA_DU]             = CHAR_HIRAGANA_SMALL_TSU,
    [CHAR_HIRAGANA_DE]             = CHAR_HIRAGANA_TE,
    [CHAR_HIRAGANA_DO]             = CHAR_HIRAGANA_TO,
    [CHAR_HIRAGANA_BA]             = CHAR_HIRAGANA_PA,
    [CHAR_HIRAGANA_BI]             = CHAR_HIRAGANA_PI,
    [CHAR_HIRAGANA_BU]             = CHAR_HIRAGANA_PU,
    [CHAR_HIRAGANA_BE]             = CHAR_HIRAGANA_PE,
    [CHAR_HIRAGANA_BO]             = CHAR_HIRAGANA_PO,
    [CHAR_HIRAGANA_PA]             = CHAR_HIRAGANA_HA,
    [CHAR_HIRAGANA_PI]             = CHAR_HIRAGANA_HI,
    [CHAR_HIRAGANA_PU]             = CHAR_HIRAGANA_FU,
    [CHAR_HIRAGANA_PE]             = CHAR_HIRAGANA_HE,
    [CHAR_HIRAGANA_PO]             = CHAR_HIRAGANA_HO,
    [CHAR_HIRAGANA_SMALL_TSU]      = CHAR_HIRAGANA_TSU,
    [CHAR_KATAKANA_A]              = CHAR_KATAKANA_SMALL_A,
    [CHAR_KATAKANA_I]              = CHAR_KATAKANA_SMALL_I,
    [CHAR_KATAKANA_U]              = CHAR_KATAKANA_SMALL_U,
    [CHAR_KATAKANA_E]              = CHAR_KATAKANA_SMALL_E,
    [CHAR_KATAKANA_O]              = CHAR_KATAKANA_SMALL_O,
    [CHAR_KATAKANA_KA]             = CHAR_KATAKANA_GA,
    [CHAR_KATAKANA_KI]             = CHAR_KATAKANA_GI,
    [CHAR_KATAKANA_KU]             = CHAR_KATAKANA_GU,
    [CHAR_KATAKANA_KE]             = CHAR_KATAKANA_GE,
    [CHAR_KATAKANA_KO]             = CHAR_KATAKANA_GO,
    [CHAR_KATAKANA_SA]             = CHAR_KATAKANA_ZA,
    [CHAR_KATAKANA_SHI]            = CHAR_KATAKANA_JI,
    [CHAR_KATAKANA_SU]             = CHAR_KATAKANA_ZU,
    [CHAR_KATAKANA_SE]             = CHAR_KATAKANA_ZE,
    [CHAR_KATAKANA_SO]             = CHAR_KATAKANA_ZO,
    [CHAR_KATAKANA_TA]             = CHAR_KATAKANA_DA,
    [CHAR_KATAKANA_CHI]            = CHAR_KATAKANA_DI,
    [CHAR_KATAKANA_TSU]            = CHAR_KATAKANA_DU,
    [CHAR_KATAKANA_TE]             = CHAR_KATAKANA_DE,
    [CHAR_KATAKANA_TO]             = CHAR_KATAKANA_DO,
    [CHAR_KATAKANA_NA]             = CHAR_KATAKANA_NA,
    [CHAR_KATAKANA_NI]             = CHAR_KATAKANA_NI,
    [CHAR_KATAKANA_NU]             = CHAR_KATAKANA_NU,
    [CHAR_KATAKANA_NE]             = CHAR_KATAKANA_NE,
    [CHAR_KATAKANA_NO]             = CHAR_KATAKANA_NO,
    [CHAR_KATAKANA_HA]             = CHAR_KATAKANA_BA,
    [CHAR_KATAKANA_HI]             = CHAR_KATAKANA_BI,
    [CHAR_KATAKANA_FU]             = CHAR_KATAKANA_BU,
    [CHAR_KATAKANA_HE]             = CHAR_KATAKANA_BE,
    [CHAR_KATAKANA_HO]             = CHAR_KATAKANA_BO,
    [CHAR_KATAKANA_MA]             = CHAR_KATAKANA_MA,
    [CHAR_KATAKANA_MI]             = CHAR_KATAKANA_MI,
    [CHAR_KATAKANA_MU]             = CHAR_KATAKANA_MU,
    [CHAR_KATAKANA_ME]             = CHAR_KATAKANA_ME,
    [CHAR_KATAKANA_MO]             = CHAR_KATAKANA_MO,
    [CHAR_KATAKANA_YA]             = CHAR_KATAKANA_SMALL_YA,
    [CHAR_KATAKANA_YU]             = CHAR_KATAKANA_SMALL_YU,
    [CHAR_KATAKANA_YO]             = CHAR_KATAKANA_SMALL_YO,
    [CHAR_KATAKANA_RA]             = CHAR_KATAKANA_RA,
    [CHAR_KATAKANA_RI]             = CHAR_KATAKANA_RI,
    [CHAR_KATAKANA_RU]             = CHAR_KATAKANA_RU,
    [CHAR_KATAKANA_RE]             = CHAR_KATAKANA_RE,
    [CHAR_KATAKANA_RO]             = CHAR_KATAKANA_RO,
    [CHAR_KATAKANA_WA]             = CHAR_KATAKANA_WA,
    [CHAR_KATAKANA_WO]             = CHAR_KATAKANA_WO,
    [CHAR_KATAKANA_N]              = CHAR_KATAKANA_N,
    [CHAR_KATAKANA_SMALL_A]        = CHAR_KATAKANA_A,
    [CHAR_KATAKANA_SMALL_I]        = CHAR_KATAKANA_I,
    [CHAR_KATAKANA_SMALL_U]        = CHAR_KATAKANA_U,
    [CHAR_KATAKANA_SMALL_E]        = CHAR_KATAKANA_E,
    [CHAR_KATAKANA_SMALL_O]        = CHAR_KATAKANA_O,
    [CHAR_KATAKANA_SMALL_YA]       = CHAR_KATAKANA_YA,
    [CHAR_KATAKANA_SMALL_YU]       = CHAR_KATAKANA_YU,
    [CHAR_KATAKANA_SMALL_YO]       = CHAR_KATAKANA_YO,
    [CHAR_KATAKANA_GA]             = CHAR_KATAKANA_KA,
    [CHAR_KATAKANA_GI]             = CHAR_KATAKANA_KI,
    [CHAR_KATAKANA_GU]             = CHAR_KATAKANA_KU,
    [CHAR_KATAKANA_GE]             = CHAR_KATAKANA_KE,
    [CHAR_KATAKANA_GO]             = CHAR_KATAKANA_KO,
    [CHAR_KATAKANA_ZA]             = CHAR_KATAKANA_SA,
    [CHAR_KATAKANA_JI]             = CHAR_KATAKANA_SHI,
    [CHAR_KATAKANA_ZU]             = CHAR_KATAKANA_SU,
    [CHAR_KATAKANA_ZE]             = CHAR_KATAKANA_SE,
    [CHAR_KATAKANA_ZO]             = CHAR_KATAKANA_SO,
    [CHAR_KATAKANA_DA]             = CHAR_KATAKANA_TA,
    [CHAR_KATAKANA_DI]             = CHAR_KATAKANA_CHI,
    [CHAR_KATAKANA_DU]             = CHAR_KATAKANA_SMALL_TSU,
    [CHAR_KATAKANA_DE]             = CHAR_KATAKANA_TE,
    [CHAR_KATAKANA_DO]             = CHAR_KATAKANA_TO,
    [CHAR_KATAKANA_BA]             = CHAR_KATAKANA_PA,
    [CHAR_KATAKANA_BI]             = CHAR_KATAKANA_PI,
    [CHAR_KATAKANA_BU]             = CHAR_KATAKANA_PU,
    [CHAR_KATAKANA_BE]             = CHAR_KATAKANA_PE,
    [CHAR_KATAKANA_BO]             = CHAR_KATAKANA_PO,
    [CHAR_KATAKANA_PA]             = CHAR_KATAKANA_HA,
    [CHAR_KATAKANA_PI]             = CHAR_KATAKANA_HI,
    [CHAR_KATAKANA_PU]             = CHAR_KATAKANA_FU,
    [CHAR_KATAKANA_PE]             = CHAR_KATAKANA_HE,
    [CHAR_KATAKANA_PO]             = CHAR_KATAKANA_HO,
    [CHAR_KATAKANA_SMALL_TSU]      = CHAR_KATAKANA_TSU,
    [CHAR_A]                       = CHAR_a,
    [CHAR_B]                       = CHAR_b,
    [CHAR_C]                       = CHAR_c,
    [CHAR_D]                       = CHAR_d,
    [CHAR_E]                       = CHAR_e,
    [CHAR_F]                       = CHAR_f,
    [CHAR_G]                       = CHAR_g,
    [CHAR_H]                       = CHAR_h,
    [CHAR_I]                       = CHAR_i,
    [CHAR_J]                       = CHAR_j,
    [CHAR_K]                       = CHAR_k,
    [CHAR_L]                       = CHAR_l,
    [CHAR_M]                       = CHAR_m,
    [CHAR_N]                       = CHAR_n,
    [CHAR_O]                       = CHAR_o,
    [CHAR_P]                       = CHAR_p,
    [CHAR_Q]                       = CHAR_q,
    [CHAR_R]                       = CHAR_r,
    [CHAR_S]                       = CHAR_s,
    [CHAR_T]                       = CHAR_t,
    [CHAR_U]                       = CHAR_u,
    [CHAR_V]                       = CHAR_v,
    [CHAR_W]                       = CHAR_w,
    [CHAR_X]                       = CHAR_x,
    [CHAR_Y]                       = CHAR_y,
    [CHAR_Z]                       = CHAR_z,
    [CHAR_a]                       = CHAR_A,
    [CHAR_b]                       = CHAR_B,
    [CHAR_c]                       = CHAR_C,
    [CHAR_d]                       = CHAR_D,
    [CHAR_e]                       = CHAR_E,
    [CHAR_f]                       = CHAR_F,
    [CHAR_g]                       = CHAR_G,
    [CHAR_h]                       = CHAR_H,
    [CHAR_i]                       = CHAR_I,
    [CHAR_j]                       = CHAR_J,
    [CHAR_k]                       = CHAR_K,
    [CHAR_l]                       = CHAR_L,
    [CHAR_m]                       = CHAR_M,
    [CHAR_n]                       = CHAR_N,
    [CHAR_o]                       = CHAR_O,
    [CHAR_p]                       = CHAR_P,
    [CHAR_q]                       = CHAR_Q,
    [CHAR_r]                       = CHAR_R,
    [CHAR_s]                       = CHAR_S,
    [CHAR_t]                       = CHAR_T,
    [CHAR_u]                       = CHAR_U,
    [CHAR_v]                       = CHAR_V,
    [CHAR_w]                       = CHAR_W,
    [CHAR_x]                       = CHAR_X,
    [CHAR_y]                       = CHAR_Y,
    [CHAR_z]                       = CHAR_Z,
};

static const u8 *const sHiraganaRows[];
static const u8 *const sKatakanaRows[];
static const u8 *const sAlphabetRows[];

static const struct LayoutKeyboard sKeyboards[] =
{
    [PAGE_HIRAGANA] = { 11, 3, sHiraganaRows },
    [PAGE_KATAKANA] = { 11, 3, sKatakanaRows },
    [PAGE_ALPHABET] = { 11, 3, sAlphabetRows },
};

static const u8 sNewline[] = { CHAR_NEWLINE };
static const u16 sCursorPal[];
static const u32 sCursorGfx[];
static const u32 sCaretGfx[];

static const struct SpriteSheet sSpriteSheets[] =
{
    { sCursorGfx, 4 * TILE_SIZE_4BPP, 1 },
    { sCaretGfx,  2 * TILE_SIZE_4BPP, 0 },
    {}
};

static const struct SpritePalette sSpritePalette = { sCursorPal, 0 };

static const struct SpriteTemplate sCursorTemplate =
{
    .tileTag = 1,
    .paletteTag = 0,
    .oam = &gOamData_AffineOff_ObjNormal_16x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Cursor,
};

static const struct SpriteTemplate sCaretTemplate =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gOamData_AffineOff_ObjNormal_8x16,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_Caret,
};

static const u8 sText_Hiragana1[] = _("あいうえお かきくけこ さしすせそ たちつてと OK");
static const u8 sText_Hiragana2[] = _("なにぬねの はひふへほ まみむめも や ゆ よ CR");
static const u8 sText_Hiragana3[] = _("らりるれろ わをんー！ ？「」『』");
static const u8 sText_Katakana1[] = _("アイウエオ カキクケコ サシスセソ タチツテト OK");
static const u8 sText_Katakana2[] = _("ナニヌネノ ハヒフヘホ マミムメモ ヤ ユ ヨ CR");
static const u8 sText_Katakana3[] = _("ラリルレロ ワヲンー！ ？「」『』");
static const u8 sText_Alphabet1[] = _("ABCDE FGHIJ KLMNO PQRST OK");
static const u8 sText_Alphabet2[] = _("UVWXY Z0123 45678 9！？。. CR");
static const u8 sText_Alphabet3[] = _("· ‥「」 『』♂♀¥ ×/▶：");

static const u8 *const sHiraganaRows[] =
{
    sText_Hiragana1, sText_Hiragana2, sText_Hiragana3,
};

static const u8 *const sKatakanaRows[] =
{
    sText_Katakana1, sText_Katakana2, sText_Katakana3,
};

static const u8 *const sAlphabetRows[] =
{
    sText_Alphabet1, sText_Alphabet2, sText_Alphabet3,
};

static const u16 sCursorPal[] = INCBIN_U16("graphics/debug/layout/cursor.gbapal");
static const u32 sCursorGfx[] = INCBIN_U32("graphics/debug/layout/cursor.4bpp");
static const u32 sCaretGfx[] = INCBIN_U32("graphics/debug/layout/caret.4bpp");

void CB2_DebugLayout(void)
{
    struct DebugLayout *layout;
    u8 taskId;

    SetVBlankCallback(NULL);
    CpuFill32(0, (void *)VRAM, BG_VRAM_SIZE);
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    LoadPalette(sSettingsPal, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    LoadPalette(sPreviewPal, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    LoadPalette(sBackgroundPal, BG_PLTT_ID(2), PLTT_SIZE_4BPP);
    layout = Alloc(sizeof(*layout));
    layout->state = 0;
    layout->x = 2;
    layout->y = 15;
    layout->width = 26;
    layout->height = 4;
    layout->originX = 0;
    layout->originY = 0;
    layout->letterSpacing = 0;
    layout->lineSpacing = 0;
    layout->fontId = FONT_SMALL;
    layout->selection = 0;
    StringCopy(layout->text, sText_Default);
    layout->previewWindowId = WINDOW_NONE;

    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetBgTilemapBuffer(0, layout->tilemaps[0]);
    SetBgTilemapBuffer(1, layout->tilemaps[1]);
    SetBgTilemapBuffer(2, layout->tilemaps[2]);
    SetBgTilemapBuffer(3, layout->tilemaps[3]);
    FillBgTilemapBufferRect(0, 0, 0, 0, 32, 32, 17);
    FillBgTilemapBufferRect(1, 0, 0, 0, 32, 32, 17);
    FillBgTilemapBufferRect(2, 0, 0, 0, 32, 32, 17);
    FillBgTilemapBufferRect(3, 128, 0, 0, 32, 32, 2);
    DecompressAndLoadBgGfxUsingHeap(3, sBackgroundGfx, 0, 0, 0);
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    ChangeBgX(1, 0, BG_COORD_SET);
    ChangeBgY(1, 0, BG_COORD_SET);
    ChangeBgX(2, 0, BG_COORD_SET);
    ChangeBgY(2, 0, BG_COORD_SET);
    ChangeBgX(3, 0, BG_COORD_SET);
    ChangeBgY(3, 0, BG_COORD_SET);
    InitWindows(sWindowTemplates);
    PutWindowTilemap(WIN_SETTINGS);
    PutWindowTilemap(WIN_TEXT);
    PutWindowTilemap(WIN_KEYBOARD);
    CopyBgTilemapBufferToVram(0);
    CopyBgTilemapBufferToVram(2);
    CopyBgTilemapBufferToVram(3);
    PrintSettings(layout);
    DrawPreview(layout);

    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG2 | WININ_WIN0_OBJ);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL & ~WINOUT_WIN01_BG2);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(120, 120));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(0, DISPLAY_HEIGHT));
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(6, 12));
    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL);
    LoadKeyboardSprites();
    taskId = CreateTask(Task_DebugLayout, 0);
    SetWordTaskArg(taskId, 0, (u32)layout);
    SetMainCallback2(CB2_RunDebugLayout);
    SetVBlankCallback(VBlankCB_DebugLayout);
}

static void CB2_RunDebugLayout(void)
{
    RunTasks();
    UpdatePaletteFade();
    AnimateSprites();
    BuildOamBuffer();
}

static void VBlankCB_DebugLayout(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void Task_DebugLayout(u8 taskId)
{
    struct DebugLayout *layout = (struct DebugLayout *)GetWordTaskArg(taskId, 0);

    switch (layout->state)
    {
    case 0:
        BeginNormalPaletteFade(PALETTES_ALL, -1, 16, 0, RGB_BLACK);
        layout->state = 1;
        break;
    case 1:
        if (!gPaletteFade.active)
            layout->state = 2;
        break;
    case 2:
        switch (HandleSettingsInput(layout))
        {
        case 0:
            break;
        case 1:
            PrintSettings(layout);
            DrawPreview(layout);
            layout->state = 3;
            break;
        case 2:
            InitKeyboard(layout);
            layout->state = 4;
            break;
        case 3:
            BeginNormalPaletteFade(PALETTES_ALL, -1, 0, 16, RGB_BLACK);
            layout->state = 7;
            break;
        }
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
            layout->state = 2;
        break;
    case 4:
        if (!OpenKeyboard(layout))
            layout->state = 5;
        break;
    case 5:
        if (!UpdateKeyboard(layout))
            layout->state = 6;
        break;
    case 6:
        if (!CloseKeyboard(layout))
        {
            DrawPreview(layout);
            layout->state = 3;
        }
        break;
    case 7:
        if (!gPaletteFade.active)
        {
            FreeAllWindowBuffers();
            Free(layout);
            DestroyTask(taskId);
            SetMainCallback2(CB2_ReturnToField);
        }
        break;
    }
}

static u8 HandleSettingsInput(struct DebugLayout *layout)
{
    const struct LayoutSetting *setting = &sSettings[layout->selection];
    u16 *value = NULL;

    if (JOY_HELD(START_BUTTON))
    {
        if (JOY_HELD(SELECT_BUTTON))
            return 3;
    }
    else if (JOY_HELD(SELECT_BUTTON))
    {
        HideBg(0);
        return 0;
    }

    ShowBg(0);
    if (setting->offset != 0xFFFF)
        value = (u16 *)((u8 *)layout + setting->offset);

    if (JOY_HELD(L_BUTTON))
    {
        if (JOY_NEW(DPAD_LEFT))
        {
            setting = &sSettings[2];
            if (layout->width > setting->min)
                layout->width--;
            else
                layout->width = setting->wrap ? setting->max : 0;
            return 1;
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            setting = &sSettings[2];
            if (layout->width < setting->max)
                layout->width++;
            else if (setting->wrap)
                layout->width = setting->min;
            return 1;
        }
        else if (JOY_NEW(DPAD_UP))
        {
            setting = &sSettings[3];
            if (layout->height > setting->min)
                layout->height--;
            else
                layout->height = setting->wrap ? setting->max : 0;
            return 1;
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            setting = &sSettings[3];
            if (layout->height < setting->max)
                layout->height++;
            else if (setting->wrap)
                layout->height = setting->min;
            return 1;
        }
    }
    else if (JOY_HELD(R_BUTTON))
    {
        if (JOY_NEW(DPAD_LEFT))
        {
            setting = &sSettings[0];
            if (layout->x > setting->min)
                layout->x--;
            else
                layout->x = setting->wrap ? setting->max : 0;
            return 1;
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            setting = &sSettings[0];
            if (layout->x < setting->max)
                layout->x++;
            else if (setting->wrap)
                layout->x = setting->min;
            return 1;
        }
        else if (JOY_NEW(DPAD_UP))
        {
            setting = &sSettings[1];
            if (layout->y > setting->min)
                layout->y--;
            else
                layout->y = setting->wrap ? setting->max : 0;
            return 1;
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            setting = &sSettings[1];
            if (layout->y < setting->max)
                layout->y++;
            else if (setting->wrap)
                layout->y = setting->min;
            return 1;
        }
    }
    else if (JOY_NEW(DPAD_LEFT) && setting->left != ARRAY_COUNT(sSettings))
    {
        layout->selection = setting->left;
        return 1;
    }
    else if (JOY_NEW(DPAD_RIGHT) && setting->right != ARRAY_COUNT(sSettings))
    {
        layout->selection = setting->right;
        return 1;
    }
    else if (JOY_NEW(DPAD_UP) && setting->up != ARRAY_COUNT(sSettings))
    {
        layout->selection = setting->up;
        return 1;
    }
    else if (JOY_NEW(DPAD_DOWN) && setting->down != ARRAY_COUNT(sSettings))
    {
        layout->selection = setting->down;
        return 1;
    }
    else if (JOY_NEW(A_BUTTON))
    {
        if (value != NULL)
        {
            if (*value < setting->max)
                (*value)++;
            else if (setting->wrap)
                *value = setting->min;
            return 1;
        }
        return 2;
    }
    else if (JOY_NEW(B_BUTTON) && value != NULL)
    {
        if (*value > setting->min)
            (*value)--;
        else if (setting->wrap)
            *value = setting->max;
        return 1;
    }
    return 0;
}

static void PrintSettings(struct DebugLayout *layout)
{
    u8 *str;

    FillWindowPixelBuffer(WIN_SETTINGS, PIXEL_FILL(1));
    str = StringCopy(layout->buffer, sText_WindowX);
    str = PrintSettingValue(str, layout->x, layout->selection, 0);
    str = StringCopy(str, sText_WindowY);
    str = PrintSettingValue(str, layout->y, layout->selection, 1);
    str = StringCopy(str, sText_Width);
    str = PrintSettingValue(str, layout->width, layout->selection, 2);
    str = StringCopy(str, sText_Height);
    str = PrintSettingValue(str, layout->height, layout->selection, 3);
    AddTextPrinterParameterized(WIN_SETTINGS, FONT_SMALL, layout->buffer, 8, 0, TEXT_SKIP_DRAW, NULL);

    str = StringCopy(layout->buffer, sText_OriginX);
    str = PrintSettingValue(str, layout->originX, layout->selection, 4);
    str = StringCopy(str, sText_OriginY);
    str = PrintSettingValue(str, layout->originY, layout->selection, 5);
    str = StringCopy(str, sText_LetterSpacing);
    str = PrintSettingValue(str, layout->letterSpacing, layout->selection, 6);
    str = StringCopy(str, sText_LineSpacing);
    str = PrintSettingValue(str, layout->lineSpacing, layout->selection, 7);
    AddTextPrinterParameterized(WIN_SETTINGS, FONT_SMALL, layout->buffer, 8, 14, TEXT_SKIP_DRAW, NULL);

    str = StringCopy(layout->buffer, sText_FontType);
    if (layout->selection == 8)
    {
        *str++ = EXT_CTRL_CODE_BEGIN;
        *str++ = EXT_CTRL_CODE_COLOR_HIGHLIGHT_SHADOW;
        *str++ = 5;
        *str++ = 4;
        *str++ = 6;
    }
    StringCopy(str, sFontNames[layout->fontId]);
    AddTextPrinterParameterized(WIN_SETTINGS, FONT_SMALL, layout->buffer, 8, 28, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(WIN_SETTINGS, COPYWIN_GFX);
}

static u8 *PrintSettingValue(u8 *str, u16 value, s16 selection, s16 index)
{
    if (selection == index)
    {
        *str++ = EXT_CTRL_CODE_BEGIN;
        *str++ = EXT_CTRL_CODE_COLOR_HIGHLIGHT_SHADOW;
        *str++ = 5;
        *str++ = 4;
        *str++ = 6;
    }
    str = ConvertIntToDecimalStringN(str, value, STR_CONV_MODE_RIGHT_ALIGN, index == 4 || index == 5 ? 1 : 2);
    if (selection == index)
    {
        *str++ = EXT_CTRL_CODE_BEGIN;
        *str++ = EXT_CTRL_CODE_COLOR_HIGHLIGHT_SHADOW;
        *str++ = 2;
        *str++ = 1;
        *str++ = 3;
        *str = EOS;
    }
    return str;
}

static void DrawPreview(struct DebugLayout *layout)
{
    struct WindowTemplate window;
    struct TextPrinterTemplate printer;

    if (layout->previewWindowId != WINDOW_NONE)
    {
        RemoveWindow(layout->previewWindowId);
        FillBgTilemapBufferRect(1, 0, 0, 0, 32, 32, 17);
    }
    if (layout->y < 6)
        ChangeBgY(0, -(112 << 8), BG_COORD_SET);
    else
        ChangeBgY(0, 0, BG_COORD_SET);

    window.bg = 1;
    window.tilemapLeft = layout->x;
    window.tilemapTop = layout->y;
    window.width = layout->width;
    window.height = layout->height;
    window.paletteNum = 1;
    window.baseBlock = 1;
    layout->previewWindowId = AddWindow(&window);
    printer.currentChar = layout->text;
    printer.windowId = layout->previewWindowId;
    printer.fontId = layout->fontId;
    printer.x = layout->originX;
    printer.y = layout->originY;
    printer.currentX = layout->originX;
    printer.currentY = layout->originY;
    printer.letterSpacing = layout->letterSpacing;
    printer.lineSpacing = layout->lineSpacing;
    printer.unk = 0;
    if (layout->selection != 9)
    {
        printer.fgColor = 2;
        printer.bgColor = 1;
        printer.shadowColor = 3;
    }
    else
    {
        printer.fgColor = 5;
        printer.bgColor = 4;
        printer.shadowColor = 6;
    }
    FillWindowPixelBuffer(layout->previewWindowId, PIXEL_FILL(1));
    PutWindowTilemap(layout->previewWindowId);
    AddTextPrinter(&printer, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(layout->previewWindowId, COPYWIN_GFX);
    CopyBgTilemapBufferToVram(1);
}

static void InitKeyboard(struct DebugLayout *layout)
{
    layout->page = PAGE_HIRAGANA;
    layout->keyX = 0;
    layout->keyY = 0;
    layout->textPos = 0;
    layout->caretX = 0;
    layout->caretY = 0;
    layout->firstRow = 0;
    layout->keyboardWidth = 0;
    layout->keyboardState = 0;
    PrintEditedText(layout);
    PrintKeyboard(layout);
    CreateKeyboardSprites(layout);
}

static bool8 OpenKeyboard(struct DebugLayout *layout)
{
    if (layout->keyboardWidth == DISPLAY_WIDTH)
        return FALSE;
    layout->keyboardWidth += 24;
    if (layout->keyboardWidth >= DISPLAY_WIDTH)
        layout->keyboardWidth = DISPLAY_WIDTH;
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE((u8)(120 - layout->keyboardWidth / 2), (u8)(120 + layout->keyboardWidth / 2)));
    return TRUE;
}

static bool8 CloseKeyboard(struct DebugLayout *layout)
{
    if (layout->keyboardWidth == 0)
        return FALSE;
    if (layout->keyboardWidth == DISPLAY_WIDTH)
        DestroyKeyboardSprites(layout);
    if (layout->keyboardWidth >= 24)
        layout->keyboardWidth -= 24;
    else
        layout->keyboardWidth = 0;
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE((u8)(120 - layout->keyboardWidth / 2), (u8)(120 + layout->keyboardWidth / 2)));
    return TRUE;
}

static bool8 UpdateKeyboard(struct DebugLayout *layout)
{
    switch (layout->keyboardState)
    {
    case 0:
        switch (HandleKeyboardInput(layout))
        {
        case 0:
            break;
        case 1:
            PrintKeyboard(layout);
            layout->keyboardState++;
            break;
        case 2:
            PrintEditedText(layout);
            layout->keyboardState++;
            break;
        case 3:
            PrintKeyboard(layout);
            PrintEditedText(layout);
            layout->keyboardState++;
            break;
        case 4:
            return FALSE;
        }
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
            layout->keyboardState = 0;
        break;
    }
    return TRUE;
}

static void AdvanceCaret(struct DebugLayout *layout, u8 count, u16 length)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        if (layout->text[layout->textPos] == CHAR_EXTRA_SYMBOL)
            layout->textPos++;
        layout->textPos++;
    }
    if (layout->textPos > length)
        layout->textPos = length;
}

static void RetreatCaret(struct DebugLayout *layout, u8 count)
{
    s32 i;

    for (i = 0; i < count; i++)
    {
        if (layout->textPos == 0)
            return;
        layout->textPos--;
        if (layout->textPos != 0 && layout->text[layout->textPos - 1] == CHAR_EXTRA_SYMBOL)
            layout->textPos--;
    }
}

static u8 HandleKeyboardInput(struct DebugLayout *layout)
{
    if (JOY_HELD(L_BUTTON))
    {
        u16 length = StringLength(layout->text);

        if (JOY_REPT(DPAD_RIGHT))
        {
            AdvanceCaret(layout, 1, length);
            goto updateCaret;
        }
        goto checkLeft;

    checkVertical:
        if (JOY_REPT(DPAD_DOWN))
            goto moveDown;
        if (JOY_REPT(DPAD_UP))
            RetreatCaret(layout, 5);
        goto updateCaret;

    checkLeft:
        if (!JOY_REPT(DPAD_LEFT))
            goto checkVertical;
        RetreatCaret(layout, 1);
    updateCaret:
        UpdateCaret(layout);
        return 0;

    moveDown:
        AdvanceCaret(layout, 5, length);
        goto updateCaret;
    }
    else if (JOY_NEW(SELECT_BUTTON))
    {
        if (++layout->page > PAGE_EXTRA)
            layout->page = PAGE_HIRAGANA;
        if (layout->page == PAGE_EXTRA)
        {
            layout->keyX = 0;
            layout->keyY = 0;
        }
        return 1;
    }
    else if (JOY_REPT(DPAD_LEFT))
        MoveKeyboardCursor(layout, 0, JOY_HELD(R_BUTTON) ? 6 : 1);
    else if (JOY_REPT(DPAD_RIGHT))
        MoveKeyboardCursor(layout, 1, JOY_HELD(R_BUTTON) ? 6 : 1);
    else if (JOY_REPT(DPAD_UP))
        MoveKeyboardCursor(layout, 2, 1);
    else if (JOY_REPT(DPAD_DOWN))
    {
        MoveKeyboardCursor(layout, 3, 1);
        return 0;
    }
    else if (JOY_NEW(B_BUTTON))
    {
        layout->deleteTimer = 0;
        DeleteCharacter(layout);
        return 2;
    }
    else if (JOY_HELD(B_BUTTON))
    {
        if (++layout->deleteTimer > 90)
        {
            layout->text[layout->textPos] = EOS;
            return 2;
        }
    }
    else if (JOY_NEW(A_BUTTON))
    {
        if (InsertCharacter(layout))
        {
            AdvanceCaret(layout, 1, StringLength(layout->text));
            UpdateCaret(layout);
            return 2;
        }
        return 4;
    }
    else if (JOY_NEW(START_BUTTON))
    {
        if (!JOY_HELD(R_BUTTON))
        {
            ChangePreviousCharacter(layout);
            return 2;
        }
        if (layout->page != PAGE_EXTRA)
        {
            layout->keyX = 24;
            layout->keyY = 0;
        }
    }
    return 0;
}

static void UpdateCaret(struct DebugLayout *layout)
{
    s8 prevY = layout->caretY;
    s32 i;

    layout->caretX = 0;
    layout->caretY = 0;
    for (i = 0; i < layout->textPos; i++)
    {
        if (layout->text[i] == CHAR_NEWLINE)
        {
            layout->caretY++;
            layout->caretX = 0;
        }
        else if (layout->text[i] != CHAR_EXTRA_SYMBOL)
            layout->caretX++;
    }
    if (prevY >= 8 && layout->caretY > prevY)
        layout->firstRow += layout->caretY - prevY;
    if (layout->caretY < layout->firstRow)
        layout->caretY = layout->firstRow;
}

static void DeleteCharacter(struct DebugLayout *layout)
{
    if (layout->textPos != 0)
    {
        u8 *str;
        s32 size;

        RetreatCaret(layout, 1);
        UpdateCaret(layout);
        str = &layout->text[layout->textPos];
        size = *str == CHAR_EXTRA_SYMBOL ? 2 : 1;
        StringCopy(str, str + size);
    }
}

static bool8 InsertCharacter(struct DebugLayout *layout)
{
    u8 size;
    const u8 *key = GetSelectedKey(layout, &size);
    s32 i;

    if (key == NULL)
        return FALSE;
    for (i = layout->textPos; layout->text[i] != EOS; i++)
        ;
    for (i += size; i >= layout->textPos + size; i--)
        layout->text[i] = layout->text[i - size];
    for (i = 0; i < size; i++)
        layout->text[layout->textPos + i] = *key++;
    return TRUE;
}

static void ChangePreviousCharacter(struct DebugLayout *layout)
{
    if (layout->textPos != 0)
        layout->text[layout->textPos - 1] = GetAlternateChar(layout->text[layout->textPos - 1]);
}

static u8 GetAlternateChar(u8 ch)
{
    if (ch < ARRAY_COUNT(sAlternateChars))
    {
        const u8 *alt = &sAlternateChars[ch];
        if (*alt != 0)
            return *alt;
    }
    return ch;
}

static void MoveKeyboardCursor(struct DebugLayout *layout, u8 direction, u16 step)
{
    s32 maxX;

    switch (layout->page)
    {
    case PAGE_HIRAGANA:
    case PAGE_KATAKANA:
        switch (direction)
        {
        case 0:
            layout->keyX -= step;
            if (layout->keyX < 0)
            {
                if (step == 1)
                    layout->keyX = layout->keyY != 2 ? 24 : 16;
                else
                    layout->keyX = 0;
            }
            break;
        case 1:
            maxX = layout->keyY != 2 ? 24 : 16;
            layout->keyX += step;
            if (layout->keyX > maxX)
                layout->keyX = step == 1 ? 0 : maxX;
            break;
        case 2:
            if (--layout->keyY < 0)
            {
                layout->keyY = 2;
                if (layout->keyX > 16)
                    layout->keyX = 16;
            }
            break;
        case 3:
            if (++layout->keyY > 2)
                layout->keyY = 0;
            if (layout->keyY == 2 && layout->keyX > 16)
                layout->keyX = 16;
            break;
        }
        break;
    case PAGE_ALPHABET:
        switch (direction)
        {
        case 0:
            layout->keyX -= step;
            if (layout->keyX < 0)
            {
                if (step == 1)
                    layout->keyX = layout->keyY != 2 ? 24 : 15;
                else
                    layout->keyX = 0;
            }
            break;
        case 1:
            maxX = layout->keyY != 2 ? 24 : 15;
            layout->keyX += step;
            if (layout->keyX > maxX)
                layout->keyX = step == 1 ? 0 : maxX;
            break;
        case 2:
            if (--layout->keyY < 0)
            {
                layout->keyY = 2;
                if (layout->keyX > 15)
                    layout->keyX = 15;
            }
            break;
        case 3:
            if (++layout->keyY > 2)
                layout->keyY = 0;
            if (layout->keyY == 2 && layout->keyX > 15)
                layout->keyX = 15;
            break;
        }
        break;
    case PAGE_EXTRA:
        switch (direction)
        {
        case 0:
            if (--layout->keyX < 0)
                layout->keyX = 9;
            break;
        case 1:
            if (++layout->keyX > 9)
                layout->keyX = 0;
            break;
        case 2:
            if (--layout->keyY < 0)
                layout->keyY = 1;
            break;
        case 3:
            if (++layout->keyY > 1)
                layout->keyY = 2;
            break;
        }
        break;
    }
}

static void PrintEditedText(struct DebugLayout *layout)
{
    FillWindowPixelBuffer(WIN_TEXT, PIXEL_FILL(1));
    AddTextPrinterParameterized(WIN_TEXT, FONT_SMALL, layout->text, 0, 0, TEXT_SPEED_INSTANT, NULL);
}

static void PrintKeyboard(struct DebugLayout *layout)
{
    // BUG: PAGE_EXTRA has no entry in sKeyboards.
    const struct LayoutKeyboard *keyboard = &sKeyboards[layout->page];
    const u8 *const *rows;
    s32 i;

    FillWindowPixelBuffer(WIN_KEYBOARD, PIXEL_FILL(1));
    rows = keyboard->rows;
    for (i = 0; i < keyboard->height; i++)
        AddTextPrinterParameterized(WIN_KEYBOARD, FONT_SMALL, *rows++, 0, i * 12, TEXT_SKIP_DRAW, NULL);
    CopyWindowToVram(WIN_KEYBOARD, COPYWIN_GFX);
}

static const u8 *GetSelectedKey(struct DebugLayout *layout, u8 *size)
{
    const struct LayoutKeyboard *keyboard = &sKeyboards[layout->page];
    const u8 *const *rows = keyboard->rows;

    if (layout->page != PAGE_EXTRA)
    {
        *size = 1;
        if (layout->keyX == 24)
        {
            if (layout->keyY == 0)
                return NULL;
            if (layout->keyY == 1)
                return sNewline;
        }
        rows += layout->keyY;
        return *rows + layout->keyX;
    }
    *size = 2;
    rows += layout->keyY;
    return *rows + layout->keyX * 2;
}

static void LoadKeyboardSprites(void)
{
    LoadSpriteSheets(sSpriteSheets);
    LoadSpritePalette(&sSpritePalette);
}

static void CreateKeyboardSprites(struct DebugLayout *layout)
{
    u16 lo, hi;
    u8 spriteId;

    spriteId = CreateSprite(&sCursorTemplate, 0, 0, 0);
    gSprites[spriteId].oam.priority = 1;
    layout->cursor = &gSprites[spriteId];
    spriteId = CreateSprite(&sCaretTemplate, 0, 0, 0);
    gSprites[spriteId].oam.priority = 1;
    layout->caret = &gSprites[spriteId];
    gSprites[spriteId].oam.objMode = ST_OAM_OBJ_BLEND;
    lo = LOHALF((u32)layout);
    hi = HIHALF((u32)layout);
    layout->caret->data[0] = lo;
    layout->caret->data[1] = hi;
    layout->cursor->data[0] = lo;
    layout->cursor->data[1] = hi;
}

static void DestroyKeyboardSprites(struct DebugLayout *layout)
{
    DestroySprite(layout->caret);
    DestroySprite(layout->cursor);
}

static void SpriteCB_Caret(struct Sprite *sprite)
{
    struct DebugLayout *layout = (struct DebugLayout *)(sprite->data[0] | (sprite->data[1] << 16));

    sprite->x = layout->caretX * 8 + 4;
    sprite->y = layout->caretY * 12 + 8;
}

static void SpriteCB_Cursor(struct Sprite *sprite)
{
    struct DebugLayout *layout = (struct DebugLayout *)(sprite->data[0] | (sprite->data[1] << 16));

    sprite->x = layout->keyX * 8 + 12;
    sprite->y = layout->keyY * 12 + 128;
}
#endif
