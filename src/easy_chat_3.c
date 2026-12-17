#include "global.h"
#include "gflib.h"
#include "keyboard_text.h"
#include "decompress.h"
#include "easy_chat.h"
#include "graphics.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "strings.h"
#include "text_window.h"
#include "text.h"
#include "constants/easy_chat.h"
#include <string.h>

extern const u8 gText_NamingScreenKeyboard_KanaRow1[];
extern const u8 gText_NamingScreenKeyboard_KanaRow2[];
extern const u8 gText_NamingScreenKeyboard_KanaRow3[];

#define EC_WORD_SPACING             2
#define EC_EMPTY_WORD_WIDTH         5
#define EC_GROUP_COLUMNS            3
#define EC_GROUP_COLUMN_WIDTH      7
#define EC_WORD_X_INSET   2
#define EC_WORD_COLUMN_WIDTH     9
#define EC_EDIT_LINE_BUFFER_SIZE    192
#define EC_SCREEN_BUFFER_SIZE       512
#define EC_BLUE_BOX_CURSOR_X          0xFF
#define EC_MODE_GROUPS              0
#define EC_MODE_ALPHABET            1
#define EC_VISIBLE_WORD_ROWS        4
#define EC_WORD_COLUMNS             3

enum EasyChatCmd {
    EC_CMD_NONE = 0,
    EC_CMD_REDRAW_PHRASE = 1,
    EC_CMD_POSITION_PHRASE_CURSOR = 2,
    EC_CMD_POSITION_MENU_CURSOR = 3,
    EC_CMD_ASK_ERASE = 4,
    EC_CMD_ASK_QUIT = 5,
    EC_CMD_CONFIRM_PHRASE = 6,
    EC_CMD_RESUME_EDITING = 7,
    EC_CMD_DELETE_WORD = 8,
    EC_CMD_OPEN_CATEGORY_WINDOW = 9,
    EC_CMD_CLOSE_CATEGORY_WINDOW = 10,
    EC_CMD_OPEN_WORD_WINDOW = 11,
    EC_CMD_CLOSE_WORD_WINDOW = 12,
    EC_CMD_RETURN_CATEGORY_WINDOW = 13,
    EC_CMD_POSITION_GROUP_CURSOR = 14,
    EC_CMD_SCROLL_LINE_DOWN = 15,
    EC_CMD_SCROLL_LINE_UP = 16,
    EC_CMD_MOVE_WORD_CURSOR = 17,
    EC_CMD_SCROLL_WORDS_UP = 18,
    EC_CMD_SCROLL_WORDS_DOWN = 19,
    EC_CMD_PAGE_WORDS_UP = 20,
    EC_CMD_PAGE_WORDS_DOWN = 21,
    EC_CMD_CHANGE_CATEGORY_MODE = 22,
    EC_CMD_EXIT = 23
};

enum {
    EC_TEXT_INSTRUCTIONS,
    EC_TEXT_CONFIRM_ERASE,
    EC_TEXT_CONFIRM_QUIT,
    EC_TEXT_CONFIRM_PHRASE,
};

enum {
    EC_SCROLL_GROUPS,
    EC_SCROLL_WORDS,
};

enum {
    EC_FRAME_ANIM_OPEN_GROUPS,
    EC_FRAME_ANIM_CLOSE_GROUPS,
    EC_FRAME_ANIM_OPEN_WORDS,
    EC_FRAME_ANIM_CLOSE_WORDS,
    EC_FRAME_ANIM_RETURN_TO_GROUPS,
    EC_FRAME_ANIM_HIDE,
    EC_FRAME_ANIM_SHOW,
};

enum {
    EC_MENU_GROUPS,
    EC_MENU_KEYBOARD,
    EC_MENU_WORDS,
};

enum {
    GFXTAG_TRIANGLE_CURSOR,
    GFXTAG_RECTANGLE_CURSOR,
    GFXTAG_SCROLL_INDICATOR,
    GFXTAG_START_SELECT_BUTTONS,
    GFXTAG_MODE_WINDOW,
    GFXTAG_RS_INTERVIEW_FRAME,
    GFXTAG_BUTTON_WINDOW,
};

enum {
    PALTAG_TRIANGLE_CURSOR,
    PALTAG_RECTANGLE_CURSOR,
    PALTAG_MISC_UI,
    PALTAG_RS_INTERVIEW_FRAME,
};

struct ECWork
{
    u16 state;
    u16 windowId;
    u16 id;
    u8 frameAnimIdx;
    u8 frameAnimTarget;
    s8 frameAnimDelta;
    u8 modeIconState;
    u8 ecPrintBuffer[EC_EDIT_LINE_BUFFER_SIZE + 1];
    u8 ecPaddedWordBuffer[EC_SCREEN_BUFFER_SIZE];
    u16 bg2ScrollRow;
    u32 tgtBgY;
    s32 deltaBgY;
    struct Sprite *selectDestFieldCursorSprite;
    struct Sprite *rectCursorSprite;
    struct Sprite *selectWordCursorSprite;
    struct Sprite *selectGroupHelpSprite;
    struct Sprite *modeIconsSprite;
    struct Sprite *upTriangleCursorSprite;
    struct Sprite *downTriangleCursorSprite;
    struct Sprite *startPgUpButtonSprite;
    struct Sprite *selectPgDnButtonSprite;
    u16 bg1TilemapBuffer[0x400];
    u16 bg3TilemapBuffer[0x400];
};

struct EasyChatPhraseFrameDimensions
{
    u8 left;
    u8 top;
    u8 width;
    u8 height;
};

static EWRAM_DATA struct ECWork *sEasyChatGraphicsResources = NULL;

static bool8 ECInterfaceCmd_01(void);
static bool8 ECInterfaceCmd_02(void);
static bool8 ECInterfaceCmd_03(void);
static bool8 ECInterfaceCmd_05(void);
static bool8 ECInterfaceCmd_06(void);
static bool8 ECInterfaceCmd_04(void);
static bool8 ECInterfaceCmd_07(void);
static bool8 ECInterfaceCmd_08(void);
static bool8 ECInterfaceCmd_09(void);
static bool8 ECInterfaceCmd_10(void);
static bool8 ECInterfaceCmd_22(void);
static bool8 ECInterfaceCmd_14(void);
static bool8 ECInterfaceCmd_15(void);
static bool8 ECInterfaceCmd_16(void);
static bool8 ECInterfaceCmd_11(void);
static bool8 ECInterfaceCmd_12(void);
static bool8 ECInterfaceCmd_13(void);
static bool8 ECInterfaceCmd_17(void);
static bool8 ECInterfaceCmd_19(void);
static bool8 ECInterfaceCmd_18(void);
static bool8 ECInterfaceCmd_21(void);
static bool8 ECInterfaceCmd_20(void);

static bool8 InitEasyChatGraphicsWork_Internal(void);
static void SetGpuRegsForEasyChatInit(void);
static void LoadEasyChatPals(void);
static void PrintTitleText(void);
static void EC_AddTextPrinterParameterized(u8 windowId, u8 fontId, const u8 *str, u8 left, u8 top, u8 speed, void (*callback)(struct TextPrinterTemplate *, u16));
static void EC_AddTextPrinterParameterized2(u8 windowId, u8 fontId, const u8 *str, u8 left, u8 top, u8 speed, u8 bg, u8 fg, u8 shadow);
static void PrintECInstructionsText(void);
static void PrintECInterfaceTextById(u8 textId);
static void EC_CreateYesNoMenuWithInitialCursorPos(u8 initialCursorPos);
static void CreatePhraseFrameWindow(void);
static void PrintECFields(void);
static void DrawECFrameInTilemapBuffer(u16 *tilemap);
static void PutWin2TilemapAndCopyToVram(void);
static void PrintECMenuById(u32 id);
static void PrintECGroupOrAlphaMenu(void);
static void PrintECGroupsMenu(void);
static void PrintEasyChatKeyboardText(void);
static void PrintECWordsMenu(void);
static void UpdateWin2PrintWordsScrollDown(void);
static void UpdateWin2PrintWordsScrollUp(void);
static void UpdateWin2PrintWordsScrollPageDown(void);
static void UpdateWin2PrintWordsScrollPageUp(void);
static void PrintECRowsWin2(u8 row, u8 remrow);
static void ClearECRowsWin2(u8 row, u8 remrow);
static void ClearWin2AndCopyToVram(void);
static void StartWin2FrameAnim(u32 animNo);
static bool8 AnimateFrameResize(void);
static void RedrawFrameByIndex(u8 direction);
static void RedrawFrameByRect(int left, int top, int width, int height);
static void InitBg2Scroll(void);
static void ScheduleBg2VerticalScroll(s16 direction, u8 speed);
static bool8 AnimateBg2VerticalScroll(void);
static u16 GetBg2ScrollRow(void);
static void SetRegWin0Coords(u8 left, u8 top, u8 width, u8 height);
static void LoadSpriteGfx(void);
static void CreateSelectDestFieldCursorSprite(void);
static void SpriteCB_BounceCursor(struct Sprite *sprite);
static void SetSelectDestFieldCursorSpritePosAndResetAnim(u8 x, u8 y);
static void FreezeSelectDestFieldCursorSprite(void);
static void UnfreezeSelectDestFieldCursorSprite(void);
static void CreateRedRectangularCursorSpritePair(void);
static void DestroyRedRectangularCursor(void);
static void EC_MoveCursor(void);
static void MoveCursor_Group(s8 x, s8 y);
static void MoveCursor_Alpha(s8 cursorX, s8 cursorY);
static void CreateSelectWordCursorSprite(void);
static void SpriteCB_SelectWordCursorSprite(struct Sprite *sprite);
static void SetSelectWordCursorSpritePos(void);
static void SetSelectWordCursorSpritePosExplicit(u8 x, u8 y);
static void DestroySelectWordCursorSprite(void);
static void CreateSelectGroupHelpSprite(void);
static bool8 AnimateSeletGroupModeAndHelpSpriteEnter(void);
static void StartModeIconHidingAnimation(void);
static bool8 RunModeIconHidingAnimation(void);
static void ShrinkModeIconsSprite(void);
static void ShowModeIconsSprite(void);
static bool8 ModeIconsSpriteAnimIsEnded(void);
static void CreateVerticalScrollArrowSprites(void);
static void UpdateVerticalScrollArrowVisibility(void);
static void HideVerticalScrollArrowSprites(void);
static void UpdateVerticalScrollArrowSpriteXPos(int direction);
static void CreateStartSelectButtonsSprites(void);
static void UpdateStartSelectButtonSpriteVisibility(void);
static void HideStartSelectButtonSprites(void);

extern const u16 sTriangleCursor_Pal[16];
extern const u16 sRectangleCursor_Pal[16];
extern const u16 sTriangleCursor_Gfx[16];
extern const u16 sScrollIndicator_Gfx[128];
extern const u16 sStartSelectButtons_Gfx[128];
extern const u16 sRSInterviewFrame_Pal[16];
extern const u32 sRSInterviewFrame_Gfx[77];
extern const u16 sTextInputFrameOrange_Pal[16];
extern const u16 sTextInputFrameGreen_Pal[16];
extern const u32 sTextInputFrame_Gfx[50];
extern const u16 sTitleText_Pal[4];
extern const u16 sText_Pal[5];

extern const u16 gEasyChatButtonWindow_Pal[16];
extern const u32 gEasyChatRectangleCursor_Gfx[129];
extern const u32 gEasyChatButtonWindow_Gfx[130];
extern const u32 gEasyChatMode_Gfx[197];
extern const u32 gEasyChatWindow_Pal[8];
extern const u32 gEasyChatWindow_Gfx[127];
extern const u32 gEasyChatWindow_Tilemap[58];

const u16 sTriangleCursor_Pal[16] = INCBIN_U16("graphics/easy_chat/triangle_cursor.gbapal");
const u16 sRectangleCursor_Pal[16] = INCBIN_U16("graphics/easy_chat/rectangle_cursor.gbapal");
const u16 sTriangleCursor_Gfx[16] = INCBIN_U16("graphics/easy_chat/triangle_cursor.4bpp");
// Unused 16-color palette retained from the original Japanese layout.
const u16 sUnusedEasyChatPal[16] = INCBIN_U16("graphics/easy_chat/unused_easy_chat.gbapal");
const u32 gEasyChatRectangleCursor_Gfx[129] = INCBIN_U32("graphics/easy_chat/rectangle_cursor.4bpp.lz");
const u16 sScrollIndicator_Gfx[128] = INCBIN_U16("graphics/easy_chat/scroll_indicator.4bpp");
const u16 sStartSelectButtons_Gfx[128] = INCBIN_U16("graphics/easy_chat/start_select_buttons.4bpp");
const u16 gEasyChatButtonWindow_Pal[16] = INCBIN_U16("graphics/easy_chat/button_window.gbapal");
const u32 gEasyChatMode_Gfx[197] = INCBIN_U32("graphics/easy_chat/mode.4bpp.lz");
const u32 gEasyChatButtonWindow_Gfx[130] = INCBIN_U32("graphics/easy_chat/button_window.4bpp.lz");
const u16 sRSInterviewFrame_Pal[16] = INCBIN_U16("graphics/easy_chat/interview_frame.gbapal");
const u32 sRSInterviewFrame_Gfx[77] = INCBIN_U32("graphics/easy_chat/interview_frame.4bpp.lz");
const u32 gEasyChatWindow_Pal[8] = INCBIN_U32("graphics/easy_chat/window.gbapal");
const u32 gEasyChatWindow_Gfx[127] = INCBIN_U32("graphics/easy_chat/window.4bpp.lz");
const u32 gEasyChatWindow_Tilemap[58] = INCBIN_U32("graphics/easy_chat/window.bin.lz");
const u16 sTextInputFrameOrange_Pal[16] = INCBIN_U16("graphics/easy_chat/text_input_frame_orange.gbapal");
const u16 sTextInputFrameGreen_Pal[16] = INCBIN_U16("graphics/easy_chat/text_input_frame_green.gbapal");
const u32 sTextInputFrame_Gfx[50] = INCBIN_U32("graphics/easy_chat/text_input_frame.4bpp.lz");
const u16 sTitleText_Pal[4] = INCBIN_U16("graphics/easy_chat/title_text.gbapal");
const u16 sText_Pal[5] = INCBIN_U16("graphics/easy_chat/text.gbapal");
// Preserve the trailing alignment bytes before the next rodata object.
const u16 sEasyChatGfxTailPadding = 0;

static const struct EasyChatPhraseFrameDimensions sPhraseFrameDimensions[] = {
    {
        .left = 6,
        .top = 4,
        .width = 18,
        .height = 4
    }, {
        .left = 1,
        .top = 4,
        .width = 27,
        .height = 4
    }, {
        .left = 1,
        .top = 2,
        .width = 28,
        .height = 6
    }, {
        .left = 6,
        .top = 6,
        .width = 18,
        .height = 4
    }, {
        .left = 16,
        .top = 4,
        .width = 9,
        .height = 2
    }, {
        .left = 14,
        .top = 4,
        .width = 18,
        .height = 4
    }
};

static const struct BgTemplate sEasyChatBgTemplates[] = {
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 28, .priority = 0 },
    { .bg = 1, .charBaseIndex = 3, .mapBaseIndex = 29, .priority = 1 },
    { .bg = 2, .charBaseIndex = 0, .mapBaseIndex = 30, .priority = 2, .baseTile = 0x80 },
    { .bg = 3, .charBaseIndex = 2, .mapBaseIndex = 31, .priority = 3 }
};

static const struct WindowTemplate sEasyChatWindowTemplates[] = {
    { .bg = 1, .tilemapLeft = 7, .tilemapTop = 0, .width = 16, .height = 2, .paletteNum = 10, .baseBlock = 0x10 },
    { .bg = 0, .tilemapLeft = 4, .tilemapTop = 15, .width = 22, .height = 4, .paletteNum = 15, .baseBlock = 0xA },
    { .bg = 2, .tilemapLeft = 1, .tilemapTop = 0, .width = 28, .height = 32, .paletteNum = 3, .baseBlock = 0 },
    DUMMY_WIN_TEMPLATE,
};

static const struct WindowTemplate sEasyChatYesNoWindowTemplate = {
    .bg = 0, .tilemapLeft = 22, .tilemapTop = 9, .width = 5, .height = 4, .paletteNum = 15, .baseBlock = 0x062
};

static const u8 *const sEasyChatKeyboardAlphabet[4] = {
    gText_AllTextBeingEditedWill,
    gText_NamingScreenKeyboard_KanaRow1,
    gText_NamingScreenKeyboard_KanaRow2,
    gText_NamingScreenKeyboard_KanaRow3
};

static const struct SpriteSheet sEasyChatSpriteSheets[] = {
    {.data = sTriangleCursor_Gfx,     .size = 0x0020, .tag = GFXTAG_TRIANGLE_CURSOR},
    {.data = sScrollIndicator_Gfx,    .size = 0x0100, .tag = GFXTAG_SCROLL_INDICATOR},
    {.data = sStartSelectButtons_Gfx, .size = 0x0100, .tag = GFXTAG_START_SELECT_BUTTONS},
    {}
};

static const struct SpritePalette sEasyChatSpritePalettes[] = {
    {.data = sTriangleCursor_Pal,       .tag = PALTAG_TRIANGLE_CURSOR},
    {.data = sRectangleCursor_Pal,      .tag = PALTAG_RECTANGLE_CURSOR},
    {.data = gEasyChatButtonWindow_Pal, .tag = PALTAG_MISC_UI},
    {.data = sRSInterviewFrame_Pal,     .tag = PALTAG_RS_INTERVIEW_FRAME},
    {}
};

static const struct CompressedSpriteSheet sEasyChatCompressedSpriteSheets[] = {
    {.data = sRSInterviewFrame_Gfx,        .size = 0x0800, .tag = GFXTAG_RS_INTERVIEW_FRAME},
    {.data = gEasyChatRectangleCursor_Gfx, .size = 0x1000, .tag = GFXTAG_RECTANGLE_CURSOR},
    {.data = gEasyChatButtonWindow_Gfx,    .size = 0x0800, .tag = GFXTAG_BUTTON_WINDOW},
    {.data = gEasyChatMode_Gfx,            .size = 0x1000, .tag = GFXTAG_MODE_WINDOW}
};

static const struct OamData sOamData_TriangleCursor = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(8x8), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(8x8),
    .tileNum = 0x000, .priority = 3, .paletteNum = 0
};

static const struct SpriteTemplate sSpriteTemplate_TriangleCursor = {
    .tileTag = GFXTAG_TRIANGLE_CURSOR, .paletteTag = PALTAG_TRIANGLE_CURSOR, .oam = &sOamData_TriangleCursor,
    .anims = gDummySpriteAnimTable, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCB_BounceCursor
};

static const struct OamData sOamData_RectangleCursor = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x32), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(64x32),
    .tileNum = 0x000, .priority = 1, .paletteNum = 0
};

static const union AnimCmd sAnim_RectangleCursor_0[] = { ANIMCMD_FRAME(0x00, 0), ANIMCMD_END };
static const union AnimCmd sAnim_RectangleCursor_1[] = { ANIMCMD_FRAME(0x20, 0), ANIMCMD_END };
static const union AnimCmd sAnim_RectangleCursor_2[] = { ANIMCMD_FRAME(0x40, 0), ANIMCMD_END };
static const union AnimCmd sAnim_RectangleCursor_3[] = { ANIMCMD_FRAME(0x60, 0), ANIMCMD_END };
static const union AnimCmd *const sAnims_RectangleCursor[] = { sAnim_RectangleCursor_0, sAnim_RectangleCursor_1, sAnim_RectangleCursor_2, sAnim_RectangleCursor_3 };

static const struct SpriteTemplate sSpriteTemplate_RectangleCursor = {
    .tileTag = GFXTAG_RECTANGLE_CURSOR, .paletteTag = PALTAG_RECTANGLE_CURSOR, .oam = &sOamData_RectangleCursor,
    .anims = sAnims_RectangleCursor, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCB_BounceCursor
};

static const struct OamData sOamData_ModeWindow = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x32), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(64x32),
    .tileNum = 0x000, .priority = 1, .paletteNum = 0
};

static const union AnimCmd sAnim_ModeWindow_Hidden[] = { ANIMCMD_FRAME(0x60, 0), ANIMCMD_END };
static const union AnimCmd sAnim_ModeWindow_ToGroup[] = { ANIMCMD_FRAME(0x40, 4), ANIMCMD_FRAME(0x20, 4), ANIMCMD_END };
static const union AnimCmd sAnim_ModeWindow_ToAlphabet[] = { ANIMCMD_FRAME(0x40, 4), ANIMCMD_FRAME(0x00, 4), ANIMCMD_END };
static const union AnimCmd sAnim_ModeWindow_ToHidden[] = { ANIMCMD_FRAME(0x40, 4), ANIMCMD_FRAME(0x60, 0), ANIMCMD_END };
static const union AnimCmd sAnim_ModeWindow_Transition[] = { ANIMCMD_FRAME(0x40, 4), ANIMCMD_END };

enum {
    MODEWINDOW_ANIM_HIDDEN,
    MODEWINDOW_ANIM_TO_GROUP,
    MODEWINDOW_ANIM_TO_ALPHABET,
    MODEWINDOW_ANIM_TO_HIDDEN,
    MODEWINDOW_ANIM_TRANSITION,
};

static const union AnimCmd *const sAnims_ModeWindow[] = {
    [MODEWINDOW_ANIM_HIDDEN]      = sAnim_ModeWindow_Hidden,
    [MODEWINDOW_ANIM_TO_GROUP]    = sAnim_ModeWindow_ToGroup,
    [MODEWINDOW_ANIM_TO_ALPHABET] = sAnim_ModeWindow_ToAlphabet,
    [MODEWINDOW_ANIM_TO_HIDDEN]   = sAnim_ModeWindow_ToHidden,
    [MODEWINDOW_ANIM_TRANSITION]  = sAnim_ModeWindow_Transition,
};

static const struct SpriteTemplate sSpriteTemplate_ModeWindow = {
    .tileTag = GFXTAG_MODE_WINDOW, .paletteTag = PALTAG_MISC_UI, .oam = &sOamData_ModeWindow,
    .anims = sAnims_ModeWindow, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy
};

static const struct OamData sOamData_ButtonWindow = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(64x64),
    .tileNum = 0x000, .priority = 3, .paletteNum = 0
};

static const struct SpriteTemplate sSpriteTemplate_ButtonWindow = {
    .tileTag = GFXTAG_BUTTON_WINDOW, .paletteTag = PALTAG_MISC_UI, .oam = &sOamData_ButtonWindow,
    .anims = gDummySpriteAnimTable, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy
};

static const struct OamData sOamData_StartSelectButton = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(32x8), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(32x8),
    .tileNum = 0x000, .priority = 1, .paletteNum = 0
};

static const struct OamData sOamData_ScrollIndicator = {
    .y = 0, .affineMode = ST_OAM_AFFINE_OFF, .objMode = ST_OAM_OBJ_NORMAL, .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(16x16), .x = 0, .matrixNum = 0, .size = SPRITE_SIZE(16x16),
    .tileNum = 0x000, .priority = 1, .paletteNum = 0
};

static const union AnimCmd sAnim_Frame0[] = { ANIMCMD_FRAME(0, 0), ANIMCMD_END };
static const union AnimCmd sAnim_Frame1[] = { ANIMCMD_FRAME(4, 0), ANIMCMD_END };
static const union AnimCmd *const sAnims_TwoFrame[] = { sAnim_Frame0, sAnim_Frame1 };

static const struct SpriteTemplate sSpriteTemplate_StartSelectButtons = {
    .tileTag = GFXTAG_START_SELECT_BUTTONS, .paletteTag = PALTAG_MISC_UI, .oam = &sOamData_StartSelectButton,
    .anims = sAnims_TwoFrame, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

static const struct SpriteTemplate sSpriteTemplate_ScrollIndicator = {
    .tileTag = GFXTAG_SCROLL_INDICATOR, .paletteTag = PALTAG_MISC_UI, .oam = &sOamData_ScrollIndicator,
    .anims = sAnims_TwoFrame, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

bool8 InitEasyChatGraphicsWork(void)
{
    if (!InitEasyChatGraphicsWork_Internal())
        return FALSE;
    return TRUE;
}

bool8 LoadEasyChatGraphics(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sEasyChatBgTemplates, NELEMS(sEasyChatBgTemplates));
        SetBgTilemapBuffer(3, sEasyChatGraphicsResources->bg3TilemapBuffer);
        SetBgTilemapBuffer(1, sEasyChatGraphicsResources->bg1TilemapBuffer);
        InitWindows(sEasyChatWindowTemplates);
        DeactivateAllTextPrinters();
        LoadEasyChatPals();
        SetGpuRegsForEasyChatInit();
        CpuFastFill(0, (void *)VRAM + 0x1000000, 0x400);
        break;
    case 1:
        DecompressAndLoadBgGfxUsingHeap(3, gEasyChatWindow_Gfx, 0, 0, 0);
        CopyToBgTilemapBuffer(3, gEasyChatWindow_Tilemap, 0, 0);
        CreatePhraseFrameWindow();
        CopyBgTilemapBufferToVram(3);
        break;
    case 2:
        DrawECFrameInTilemapBuffer(sEasyChatGraphicsResources->bg1TilemapBuffer);
        DecompressAndLoadBgGfxUsingHeap(1, sTextInputFrame_Gfx, 0, 0, 0);
        CopyBgTilemapBufferToVram(1);
        break;
    case 3:
        PrintTitleText();
        PrintECInstructionsText();
        PrintECFields();
        PutWin2TilemapAndCopyToVram();
        break;
    case 4:
        LoadSpriteGfx();
        CreateSelectDestFieldCursorSprite();
        break;
    case 5:
        if (IsDma3ManagerBusyWithBgCopy())
            return TRUE;
        SetRegWin0Coords(0, 0, 0, 0);
        SetGpuReg(REG_OFFSET_WININ, WIN_RANGE(0, 63));
        SetGpuReg(REG_OFFSET_WINOUT, WIN_RANGE(0, 59));
        ShowBg(3);
        ShowBg(1);
        ShowBg(2);
        ShowBg(0);
        CreateVerticalScrollArrowSprites();
        CreateStartSelectButtonsSprites();
        break;
    default:
        return FALSE;
    }

    sEasyChatGraphicsResources->state++;
    return TRUE;
}

void DestroyEasyChatGraphicsResources(void)
{
    if (sEasyChatGraphicsResources)
        Free(sEasyChatGraphicsResources);
}

void EasyChatInterfaceCommand_Setup(u16 id)
{
    sEasyChatGraphicsResources->id = id;
    sEasyChatGraphicsResources->state = 0;
    EasyChatInterfaceCommand_Run();
}

bool8 EasyChatInterfaceCommand_Run(void)
{
    switch (sEasyChatGraphicsResources->id)
    {
    case EC_CMD_NONE:                     break;
    case EC_CMD_REDRAW_PHRASE:            return ECInterfaceCmd_01();
    case EC_CMD_POSITION_PHRASE_CURSOR:   return ECInterfaceCmd_02();
    case EC_CMD_POSITION_MENU_CURSOR:     return ECInterfaceCmd_03();
    case EC_CMD_ASK_ERASE:                return ECInterfaceCmd_04();
    case EC_CMD_ASK_QUIT:                 return ECInterfaceCmd_05();
    case EC_CMD_CONFIRM_PHRASE:           return ECInterfaceCmd_06();
    case EC_CMD_RESUME_EDITING:           return ECInterfaceCmd_07();
    case EC_CMD_DELETE_WORD:              return ECInterfaceCmd_08();
    case EC_CMD_OPEN_CATEGORY_WINDOW:     return ECInterfaceCmd_09();
    case EC_CMD_CLOSE_CATEGORY_WINDOW:    return ECInterfaceCmd_10();
    case EC_CMD_OPEN_WORD_WINDOW:         return ECInterfaceCmd_11();
    case EC_CMD_CLOSE_WORD_WINDOW:        return ECInterfaceCmd_12();
    case EC_CMD_RETURN_CATEGORY_WINDOW:   return ECInterfaceCmd_13();
    case EC_CMD_POSITION_GROUP_CURSOR:    return ECInterfaceCmd_14();
    case EC_CMD_SCROLL_LINE_DOWN:         return ECInterfaceCmd_15();
    case EC_CMD_SCROLL_LINE_UP:           return ECInterfaceCmd_16();
    case EC_CMD_MOVE_WORD_CURSOR:         return ECInterfaceCmd_17();
    case EC_CMD_SCROLL_WORDS_UP:          return ECInterfaceCmd_18();
    case EC_CMD_SCROLL_WORDS_DOWN:        return ECInterfaceCmd_19();
    case EC_CMD_PAGE_WORDS_UP:            return ECInterfaceCmd_20();
    case EC_CMD_PAGE_WORDS_DOWN:          return ECInterfaceCmd_21();
    case EC_CMD_CHANGE_CATEGORY_MODE:     return ECInterfaceCmd_22();
    }
    return FALSE;
}

static bool8 ECInterfaceCmd_01(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        PrintECFields();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_02(void)
{
    u8 frameId, cursorColumn, cursorRow, i;
    u16 cursorX, cursorY;
    const u16 *ecWordBuffer;

    ecWordBuffer = GetEasyChatWordBuffer();
    frameId = GetEasyChatScreenFrameId();
    cursorColumn = GetMainCursorColumn();
    cursorRow = GetMainCursorRow();

    ecWordBuffer += (cursorRow * GetNumColumns());

    cursorX = sPhraseFrameDimensions[frameId].left + (EC_WORD_SPACING - 1);
    for (i = 0; i < cursorColumn; i++)
    {
        if (*ecWordBuffer != 0xFFFF)
            cursorX += (GetEasyChatWordStringLength(*ecWordBuffer) + EC_WORD_SPACING);
        else
            cursorX += (EC_EMPTY_WORD_WIDTH + EC_WORD_SPACING);
        ecWordBuffer++;
    }

    cursorY = sPhraseFrameDimensions[frameId].top + (cursorRow * 2);
    SetSelectDestFieldCursorSpritePosAndResetAnim(cursorX, cursorY);

    return FALSE;
}

static bool8 ECInterfaceCmd_03(void)
{
    u8 xOffset;
    switch (GetMainCursorColumn())
    {
    case 0:
        xOffset = 3;
        break;
    case 1:
        xOffset = 10;
        break;
    case 2:
        xOffset = 17;
        break;
    default:
        return FALSE;
    }
    SetSelectDestFieldCursorSpritePosAndResetAnim(xOffset, 10);
    return FALSE;
}

static bool8 ECInterfaceCmd_05(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        FreezeSelectDestFieldCursorSprite();
        PrintECInterfaceTextById(EC_TEXT_CONFIRM_QUIT);
        EC_CreateYesNoMenuWithInitialCursorPos(1);
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_06(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        FreezeSelectDestFieldCursorSprite();
        PrintECInterfaceTextById(EC_TEXT_CONFIRM_PHRASE);
        EC_CreateYesNoMenuWithInitialCursorPos(0);
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_04(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        FreezeSelectDestFieldCursorSprite();
        PrintECInterfaceTextById(EC_TEXT_CONFIRM_ERASE);
        EC_CreateYesNoMenuWithInitialCursorPos(1);
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_07(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UnfreezeSelectDestFieldCursorSprite();
        PrintECInterfaceTextById(EC_TEXT_INSTRUCTIONS);
        ShowBg(0);
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_08(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UnfreezeSelectDestFieldCursorSprite();
        PrintECInterfaceTextById(EC_TEXT_INSTRUCTIONS);
        PrintECFields();
        sEasyChatGraphicsResources->state++;
        // Fall through
    case 1:
        return IsDma3ManagerBusyWithBgCopy();
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_09(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        FreezeSelectDestFieldCursorSprite();
        HideBg(0);
        SetRegWin0Coords(0, 0, 0, 0);
        PrintECGroupOrAlphaMenu();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            StartWin2FrameAnim(EC_FRAME_ANIM_OPEN_GROUPS);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!IsDma3ManagerBusyWithBgCopy() && !AnimateFrameResize())
            sEasyChatGraphicsResources->state++;
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            CreateSelectGroupHelpSprite();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 4:
        if (!AnimateSeletGroupModeAndHelpSpriteEnter())
        {
            CreateRedRectangularCursorSpritePair();
            UpdateVerticalScrollArrowSpriteXPos(EC_SCROLL_GROUPS);
            UpdateVerticalScrollArrowVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_10(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        DestroyRedRectangularCursor();
        StartModeIconHidingAnimation();
        HideVerticalScrollArrowSprites();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (RunModeIconHidingAnimation() == TRUE)
            break;
        StartWin2FrameAnim(EC_FRAME_ANIM_CLOSE_GROUPS);
        sEasyChatGraphicsResources->state++;
        // Fall through
    case 2:
        if (!AnimateFrameResize())
            sEasyChatGraphicsResources->state++;
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            UnfreezeSelectDestFieldCursorSprite();
            ShowBg(0);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 4:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_22(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        DestroyRedRectangularCursor();
        HideVerticalScrollArrowSprites();
        ShrinkModeIconsSprite();
        StartWin2FrameAnim(EC_FRAME_ANIM_HIDE);
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!AnimateFrameResize() && !ModeIconsSpriteAnimIsEnded())
        {
            PrintECGroupOrAlphaMenu();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            StartWin2FrameAnim(EC_FRAME_ANIM_SHOW);
            ShowModeIconsSprite();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 3:
        if (!AnimateFrameResize() && !ModeIconsSpriteAnimIsEnded())
        {
            UpdateVerticalScrollArrowVisibility();
            CreateRedRectangularCursorSpritePair();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 4:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_14(void)
{
    EC_MoveCursor();
    return FALSE;
}

static bool8 ECInterfaceCmd_15(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        ScheduleBg2VerticalScroll(1, 2);
        sEasyChatGraphicsResources->state++;
        // Fall through
    case 1:
        if (!AnimateBg2VerticalScroll())
        {
            EC_MoveCursor();
            UpdateVerticalScrollArrowVisibility();
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_16(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        ScheduleBg2VerticalScroll(-1, 2);
        sEasyChatGraphicsResources->state++;
        // Fall through
    case 1:
        if (!AnimateBg2VerticalScroll())
        {
            UpdateVerticalScrollArrowVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 2:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_11(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        DestroyRedRectangularCursor();
        StartModeIconHidingAnimation();
        HideVerticalScrollArrowSprites();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!RunModeIconHidingAnimation())
        {
            ClearWin2AndCopyToVram();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            StartWin2FrameAnim(EC_FRAME_ANIM_OPEN_WORDS);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 3:
        if (!AnimateFrameResize())
        {
            PrintECMenuById(EC_MENU_WORDS);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 4:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            CreateSelectWordCursorSprite();
            UpdateVerticalScrollArrowSpriteXPos(EC_SCROLL_WORDS);
            UpdateVerticalScrollArrowVisibility();
            UpdateStartSelectButtonSpriteVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 5:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_12(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        PrintECFields();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        DestroySelectWordCursorSprite();
        HideVerticalScrollArrowSprites();
        HideStartSelectButtonSprites();
        ClearWin2AndCopyToVram();
        sEasyChatGraphicsResources->state++;
        break;
    case 2:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            StartWin2FrameAnim(EC_FRAME_ANIM_CLOSE_WORDS);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 3:
        if (!AnimateFrameResize())
        {
            ShowBg(0);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 4:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            UnfreezeSelectDestFieldCursorSprite();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 5:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_13(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        DestroySelectWordCursorSprite();
        HideVerticalScrollArrowSprites();
        HideStartSelectButtonSprites();
        ClearWin2AndCopyToVram();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            StartWin2FrameAnim(EC_FRAME_ANIM_RETURN_TO_GROUPS);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!AnimateFrameResize())
        {
            PrintECGroupOrAlphaMenu();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 3:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            CreateSelectGroupHelpSprite();
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 4:
        if (!AnimateSeletGroupModeAndHelpSpriteEnter())
        {
            CreateRedRectangularCursorSpritePair();
            UpdateVerticalScrollArrowSpriteXPos(EC_SCROLL_GROUPS);
            UpdateVerticalScrollArrowVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_17(void)
{
    SetSelectWordCursorSpritePos();
    return FALSE;
}

static bool8 ECInterfaceCmd_19(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UpdateWin2PrintWordsScrollDown();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            ScheduleBg2VerticalScroll(1, 2);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!AnimateBg2VerticalScroll())
        {
            SetSelectWordCursorSpritePos();
            UpdateVerticalScrollArrowVisibility();
            UpdateStartSelectButtonSpriteVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 3:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_18(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UpdateWin2PrintWordsScrollUp();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            ScheduleBg2VerticalScroll(-1, 2);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!AnimateBg2VerticalScroll())
        {
            UpdateVerticalScrollArrowVisibility();
            UpdateStartSelectButtonSpriteVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 3:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_21(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UpdateWin2PrintWordsScrollPageDown();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            s16 direction = GetECSelectWordRowsAbove() - GetBg2ScrollRow();
            ScheduleBg2VerticalScroll(direction, 4);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!AnimateBg2VerticalScroll())
        {
            SetSelectWordCursorSpritePos();
            UpdateVerticalScrollArrowVisibility();
            UpdateStartSelectButtonSpriteVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 3:
        return FALSE;
    }
    return TRUE;
}

static bool8 ECInterfaceCmd_20(void)
{
    switch (sEasyChatGraphicsResources->state)
    {
    case 0:
        UpdateWin2PrintWordsScrollPageUp();
        sEasyChatGraphicsResources->state++;
        break;
    case 1:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            s16 direction = GetECSelectWordRowsAbove() - GetBg2ScrollRow();
            ScheduleBg2VerticalScroll(direction, 4);
            sEasyChatGraphicsResources->state++;
        }
        break;
    case 2:
        if (!AnimateBg2VerticalScroll())
        {
            UpdateVerticalScrollArrowVisibility();
            UpdateStartSelectButtonSpriteVisibility();
            sEasyChatGraphicsResources->state++;
            return FALSE;
        }
        break;
    case 3:
        return FALSE;
    }
    return TRUE;
}

static bool8 InitEasyChatGraphicsWork_Internal(void)
{
    sEasyChatGraphicsResources = Alloc(sizeof(*sEasyChatGraphicsResources));
    if (sEasyChatGraphicsResources == NULL)
        return FALSE;

    sEasyChatGraphicsResources->state = 0;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite = NULL;
    sEasyChatGraphicsResources->rectCursorSprite = NULL;
    sEasyChatGraphicsResources->selectWordCursorSprite = NULL;
    sEasyChatGraphicsResources->selectGroupHelpSprite = NULL;
    sEasyChatGraphicsResources->modeIconsSprite = NULL;
    sEasyChatGraphicsResources->upTriangleCursorSprite = NULL;
    sEasyChatGraphicsResources->downTriangleCursorSprite = NULL;
    sEasyChatGraphicsResources->startPgUpButtonSprite = NULL;
    sEasyChatGraphicsResources->selectPgDnButtonSprite = NULL;
    return TRUE;
}

static void SetGpuRegsForEasyChatInit(void)
{
    ChangeBgX(3, 0, 0);
    ChangeBgY(3, 0, 0);
    ChangeBgX(1, 0, 0);
    ChangeBgY(1, 0, 0);
    ChangeBgX(2, 0, 0);
    ChangeBgY(2, 0, 0);
    ChangeBgX(0, 0, 0);
    ChangeBgY(0, 0, 0);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON | DISPCNT_WIN0_ON);
}

static void LoadEasyChatPals(void)
{
    ResetPaletteFade();
    LoadPalette(gEasyChatWindow_Pal, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    LoadPalette(sTextInputFrameOrange_Pal, BG_PLTT_ID(1), sizeof(sTextInputFrameOrange_Pal));
    LoadPalette(sTextInputFrameGreen_Pal, BG_PLTT_ID(4), sizeof(sTextInputFrameGreen_Pal));
    LoadPalette(sTitleText_Pal, BG_PLTT_ID(10), sizeof(sTitleText_Pal));
    LoadPalette(sText_Pal, BG_PLTT_ID(11), sizeof(sText_Pal));
    LoadPalette(sText_Pal, BG_PLTT_ID(15), sizeof(sText_Pal));
    LoadPalette(sText_Pal, BG_PLTT_ID(3), sizeof(sText_Pal));
}

static void PrintTitleText(void)
{
    u16 xOffset;
    const u8 *titleText = GetTitleText();
    if (titleText == NULL)
        return;

    xOffset = ((16 - StringLength(titleText)) / 2) * 8;
    FillWindowPixelBuffer(0, PIXEL_FILL(0));
    EC_AddTextPrinterParameterized2(0, FONT_NORMAL_COPY_1, titleText, xOffset, 0, TEXT_SKIP_DRAW, 0, 2, 3);
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_FULL);
}

static void EC_AddTextPrinterParameterized(u8 windowId, u8 fontId, const u8 *str, u8 x, u8 y, u8 speed, void (*callback)(struct TextPrinterTemplate *, u16))
{
    if (fontId == FONT_NORMAL_COPY_1)
        y += 2;
    AddTextPrinterParameterized(windowId, fontId, str, x, y, speed, callback);
}

static void EC_AddTextPrinterParameterized2(u8 windowId, u8 fontId, const u8 *str, u8 x, u8 y, u8 speed, u8 bg, u8 fg, u8 shadow)
{
    u8 color[3];
    if (fontId == FONT_NORMAL_COPY_1)
        y += 2;
    color[0] = bg;
    color[1] = fg;
    color[2] = shadow;
    AddTextPrinterParameterized3(windowId, fontId, x, y, color, speed, str);
}

static void PrintECInstructionsText(void)
{
    FillBgTilemapBufferRect(0, 0, 0, 0, 32, 20, 17);
    LoadUserWindowGfx(1, 1, BG_PLTT_ID(14));
    DrawTextBorderOuter(1, 1, 14);
    PrintECInterfaceTextById(EC_TEXT_INSTRUCTIONS);
    PutWindowTilemap(1);
    CopyBgTilemapBufferToVram(0);
}

static void PrintECInterfaceTextById(u8 textId)
{
    const u8 *text1, *text2;
    text2 = NULL;
    text1 = NULL;
    switch (textId)
    {
    case EC_TEXT_INSTRUCTIONS:
        GetEasyChatInstructionsText(&text1, &text2);
        break;
    case EC_TEXT_CONFIRM_QUIT:
        GetEasyChatConfirmCancelText(&text1, &text2);
        break;
    case EC_TEXT_CONFIRM_PHRASE:
        GetEasyChatConfirmText(&text1, &text2);
        break;
    case EC_TEXT_CONFIRM_ERASE:
        GetEasyChatConfirmDeletionText(&text1, &text2);
        break;
    }

    FillWindowPixelBuffer(1, PIXEL_FILL(1));
    if (text1)
        EC_AddTextPrinterParameterized(1, FONT_NORMAL_COPY_1, text1, 0, 0, TEXT_SKIP_DRAW, NULL);
    if (text2)
        EC_AddTextPrinterParameterized(1, FONT_NORMAL_COPY_1, text2, 0, 16, TEXT_SKIP_DRAW, NULL);

    CopyWindowToVram(1, COPYWIN_FULL);
}

static void EC_CreateYesNoMenuWithInitialCursorPos(u8 initialCursorPos)
{
    CreateYesNoMenu(&sEasyChatYesNoWindowTemplate, FONT_NORMAL_COPY_1, 0, 2, 0x001, 14, initialCursorPos);
}

static void CreatePhraseFrameWindow(void)
{
    u8 frameId;
    struct WindowTemplate template;

    frameId = GetEasyChatScreenFrameId();
    template.bg = 3;
    template.tilemapLeft = sPhraseFrameDimensions[frameId].left;
    template.tilemapTop = sPhraseFrameDimensions[frameId].top;
    template.width = sPhraseFrameDimensions[frameId].width;
    template.height = sPhraseFrameDimensions[frameId].height;
    template.paletteNum = 11;
    template.baseBlock = 0x030;
    sEasyChatGraphicsResources->windowId = AddWindow(&template);
    PutWindowTilemap(sEasyChatGraphicsResources->windowId);
}

static void PrintECFields(void)
{
    const u16 *ecWord;
    int numColumns, numRows;
    u8 *str;
    int i, j, k;

    ecWord = GetEasyChatWordBuffer();
    numColumns = GetNumColumns();
    numRows = GetNumRows();
    FillWindowPixelBuffer(sEasyChatGraphicsResources->windowId, PIXEL_FILL(1));

    for (i = 0; i < numRows; i++)
    {
        StringFill(sEasyChatGraphicsResources->ecPrintBuffer, CHAR_SPACE, EC_EDIT_LINE_BUFFER_SIZE);
        str = sEasyChatGraphicsResources->ecPrintBuffer + EC_WORD_SPACING;
        for (j = 0; j < numColumns; j++)
        {
            if (*ecWord != 0xFFFF)
            {
                str = CopyEasyChatWord(str, *ecWord);
            }
            else
            {
                str = WriteColorChangeControlCode(str, 0, TEXT_COLOR_RED);
                for (k = 0; k < EC_EMPTY_WORD_WIDTH; k++)
                {
                    *str++ = CHAR_EXTRA_SYMBOL;
                    *str++ = CHAR_UNDERSCORE;
                }
                str = WriteColorChangeControlCode(str, 0, TEXT_COLOR_DARK_GRAY);
            }
            *str = CHAR_SPACE;
            str += EC_WORD_SPACING;
            ecWord++;
        }
        *str = EOS;
        EC_AddTextPrinterParameterized(sEasyChatGraphicsResources->windowId, FONT_NORMAL_COPY_1, sEasyChatGraphicsResources->ecPrintBuffer, 0, i * 16, TEXT_SKIP_DRAW, NULL);
    }

    CopyWindowToVram(sEasyChatGraphicsResources->windowId, COPYWIN_FULL);
}

static void DrawECFrameInTilemapBuffer(u16 *tilemap)
{
    u8 frameId;
    int right, bottom;
    int x, y;

    frameId = GetEasyChatScreenFrameId();
    CpuFastFill(0, tilemap, BG_SCREEN_SIZE);
    y = sPhraseFrameDimensions[frameId].top - 1;
    x = sPhraseFrameDimensions[frameId].left - 1;
    right = sPhraseFrameDimensions[frameId].left + sPhraseFrameDimensions[frameId].width;
    bottom = sPhraseFrameDimensions[frameId].top + sPhraseFrameDimensions[frameId].height;
    tilemap[y * 32 + x] = 0x1001;
    x++;
    for (; x < right; x++)
        tilemap[y * 32 + x] = 0x1002;

    tilemap[y * 32 + x] = 0x1003;
    y++;
    for (; y < bottom; y++)
    {
        x = sPhraseFrameDimensions[frameId].left - 1;
        tilemap[y * 32 + x] = 0x1005;
        x++;
        for (; x < right; x++)
            tilemap[y * 32 + x] = 0x1000;

        tilemap[y * 32 + x] = 0x1007;
    }

    x = sPhraseFrameDimensions[frameId].left - 1;
    tilemap[y * 32 + x] = 0x1009;
    x++;
    for (; x < right; x++)
        tilemap[y * 32 + x] = 0x100A;

    tilemap[y * 32 + x] = 0x100B;
}

static void PutWin2TilemapAndCopyToVram(void)
{
    PutWindowTilemap(2);
    CopyBgTilemapBufferToVram(2);
}

static void PrintECMenuById(u32 id)
{
    InitBg2Scroll();
    FillWindowPixelBuffer(2, PIXEL_FILL(1));

    switch (id)
    {
    case EC_MENU_GROUPS:
        PrintECGroupsMenu();
        break;
    case EC_MENU_KEYBOARD:
        PrintEasyChatKeyboardText();
        break;
    case EC_MENU_WORDS:
        PrintECWordsMenu();
        break;
    }

    CopyWindowToVram(2, COPYWIN_GFX);
}

static void PrintECGroupOrAlphaMenu(void)
{
    if (IsEasyChatAlphaMode() == EC_MODE_GROUPS)
        PrintECMenuById(EC_MENU_GROUPS);
    else
        PrintECMenuById(EC_MENU_KEYBOARD);
}

static void PrintECGroupsMenu(void)
{
    int i;
    int x, y;

    i = 0;
    y = 96;
    while (1)
    {
        for (x = 0; x < EC_GROUP_COLUMNS; x++)
        {
            u8 groupId = GetSelectedGroupByIndex(i++);
            if (groupId == EC_NUM_GROUPS)
            {
                ScheduleBg2VerticalScroll(GetECSelectGroupRowsAbove(), 0);
                return;
            }

            EC_AddTextPrinterParameterized(2, FONT_NORMAL_COPY_1, GetEasyChatWordGroupName(groupId), x * EC_GROUP_COLUMN_WIDTH * 8 + 8, y, TEXT_SKIP_DRAW, NULL);
        }

        y += 16;
    }
}

static void PrintEasyChatKeyboardText(void)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sEasyChatKeyboardAlphabet); i++)
        EC_AddTextPrinterParameterized(2, FONT_NORMAL_COPY_1, sEasyChatKeyboardAlphabet[i], 8, 96 + i * 16, TEXT_SKIP_DRAW, NULL);
}

static void PrintECWordsMenu(void)
{
    PrintECRowsWin2(0, EC_VISIBLE_WORD_ROWS);
}

static void UpdateWin2PrintWordsScrollDown(void)
{
    u8 rowsAbove = GetECSelectWordRowsAbove() + EC_VISIBLE_WORD_ROWS - 1;
    ClearECRowsWin2(rowsAbove, 1);
    PrintECRowsWin2(rowsAbove, 1);
}

static void UpdateWin2PrintWordsScrollUp(void)
{
    u8 rowsAbove = GetECSelectWordRowsAbove();
    ClearECRowsWin2(rowsAbove, 1);
    PrintECRowsWin2(rowsAbove, 1);
}

static void UpdateWin2PrintWordsScrollPageDown(void)
{
    u8 row = GetECSelectWordRowsAbove();
    u8 maxrow = row + EC_VISIBLE_WORD_ROWS;
    u8 numrowsplus1 = GetECSelectWordNumRows() + 1;
    if (maxrow > numrowsplus1)
        maxrow = numrowsplus1;

    if (row < maxrow)
    {
        u8 remrow = maxrow - row;
        ClearECRowsWin2(row, remrow);
        PrintECRowsWin2(row, remrow);
    }
}

static void UpdateWin2PrintWordsScrollPageUp(void)
{
    u8 row = GetECSelectWordRowsAbove();
    u8 maxrow = GetBg2ScrollRow();
    if (row < maxrow)
    {
        u8 remrow = maxrow - row;
        ClearECRowsWin2(row, remrow);
        PrintECRowsWin2(row, remrow);
    }
}

static void PrintECRowsWin2(u8 row, u8 remrow)
{
    int i, j;
    int easyChatWord;
    int y;
    int ecWordIdx;

    ecWordIdx = row * EC_WORD_COLUMNS;
    y = (row * 16 + 96) & 0xFF;

    for (i = 0; i < remrow; i++)
    {
        for (j = 0; j < EC_WORD_COLUMNS; j++)
        {
            easyChatWord = GetDisplayedWordByIndex(ecWordIdx++);
            if (easyChatWord != 0xFFFF)
            {
                CopyEasyChatWordPadded(sEasyChatGraphicsResources->ecPaddedWordBuffer, easyChatWord, 0);
                EC_AddTextPrinterParameterized(2, FONT_NORMAL_COPY_1, sEasyChatGraphicsResources->ecPaddedWordBuffer, (j * EC_WORD_COLUMN_WIDTH + EC_WORD_X_INSET) * 8, y, TEXT_SKIP_DRAW, NULL);
            }
        }
        y += 16;
    }
    CopyWindowToVram(2, COPYWIN_GFX);
}

static void ClearECRowsWin2(u8 row, u8 remrow)
{
    int y;
    int totalHeight;
    int heightWrappedAround;
    int heightToBottom;

    y = (row * 16 + 96) & 0xFF;
    heightToBottom = remrow * 16;
    totalHeight = y + heightToBottom;
    if (totalHeight > 255)
    {
        heightWrappedAround = totalHeight - 256;
        heightToBottom = 256 - y;
    }
    else
    {
        heightWrappedAround = 0;
    }

    FillWindowPixelRect(2, PIXEL_FILL(1), 0, y, 224, heightToBottom);
    if (heightWrappedAround)
        FillWindowPixelRect(2, PIXEL_FILL(1), 0, 0, 224, heightWrappedAround);
}

static void ClearWin2AndCopyToVram(void)
{
    FillWindowPixelBuffer(2, PIXEL_FILL(1));
    CopyWindowToVram(2, COPYWIN_GFX);
}

static void StartWin2FrameAnim(u32 animNo)
{
    switch (animNo)
    {
    case EC_FRAME_ANIM_OPEN_GROUPS:
        sEasyChatGraphicsResources->frameAnimIdx = 0;
        sEasyChatGraphicsResources->frameAnimTarget = 10;
        break;
    case EC_FRAME_ANIM_CLOSE_GROUPS:
        sEasyChatGraphicsResources->frameAnimIdx = 9;
        sEasyChatGraphicsResources->frameAnimTarget = 0;
        break;
    case EC_FRAME_ANIM_OPEN_WORDS:
        sEasyChatGraphicsResources->frameAnimIdx = 11;
        sEasyChatGraphicsResources->frameAnimTarget = 17;
        break;
    case EC_FRAME_ANIM_CLOSE_WORDS:
        sEasyChatGraphicsResources->frameAnimIdx = 17;
        sEasyChatGraphicsResources->frameAnimTarget = 0;
        break;
    case EC_FRAME_ANIM_RETURN_TO_GROUPS:
        sEasyChatGraphicsResources->frameAnimIdx = 17;
        sEasyChatGraphicsResources->frameAnimTarget = 10;
        break;
    case EC_FRAME_ANIM_HIDE:
        sEasyChatGraphicsResources->frameAnimIdx = 18;
        sEasyChatGraphicsResources->frameAnimTarget = 22;
        break;
    case EC_FRAME_ANIM_SHOW:
        sEasyChatGraphicsResources->frameAnimIdx = 22;
        sEasyChatGraphicsResources->frameAnimTarget = 18;
        break;
    }
    sEasyChatGraphicsResources->frameAnimDelta = (sEasyChatGraphicsResources->frameAnimIdx < sEasyChatGraphicsResources->frameAnimTarget) ? 1 : -1;
}

static bool8 AnimateFrameResize(void)
{
    if (sEasyChatGraphicsResources->frameAnimIdx == sEasyChatGraphicsResources->frameAnimTarget)
        return FALSE;

    sEasyChatGraphicsResources->frameAnimIdx += sEasyChatGraphicsResources->frameAnimDelta;
    RedrawFrameByIndex(sEasyChatGraphicsResources->frameAnimIdx);

    return sEasyChatGraphicsResources->frameAnimIdx != sEasyChatGraphicsResources->frameAnimTarget;
}

static void RedrawFrameByIndex(u8 direction)
{
    FillBgTilemapBufferRect_Palette0(1, 0, 0, 10, 30, 10);
    switch (direction)
    {
    case 0:
        break;
    case 1:
        RedrawFrameByRect(11, 14, 3, 2);
        break;
    case 2:
        RedrawFrameByRect(9, 14, 7, 2);
        break;
    case 3:
        RedrawFrameByRect(7, 14, 11, 2);
        break;
    case 4:
        RedrawFrameByRect(5, 14, 15, 2);
        break;
    case 5:
        RedrawFrameByRect(3, 14, 19, 2);
        break;
    case 6:
        RedrawFrameByRect(1, 14, 23, 2);
        break;
    case 7:
        RedrawFrameByRect(1, 13, 23, 4);
        break;
    case 8:
        RedrawFrameByRect(1, 12, 23, 6);
        break;
    case 9:
        RedrawFrameByRect(1, 11, 23, 8);
        break;
    case 10:
        RedrawFrameByRect(1, 10, 23, 10);
        break;
    case 11:
        RedrawFrameByRect(1, 10, 24, 10);
        break;
    case 12:
        RedrawFrameByRect(1, 10, 25, 10);
        break;
    case 13:
        RedrawFrameByRect(1, 10, 26, 10);
        break;
    case 14:
        RedrawFrameByRect(1, 10, 27, 10);
        break;
    case 15:
        RedrawFrameByRect(1, 10, 28, 10);
        break;
    case 16:
        RedrawFrameByRect(1, 10, 29, 10);
        break;
    case 17:
        RedrawFrameByRect(0, 10, 30, 10);
        break;
    case 18:
        RedrawFrameByRect(1, 10, 23, 10);
        break;
    case 19:
        RedrawFrameByRect(1, 11, 23, 8);
        break;
    case 20:
        RedrawFrameByRect(1, 12, 23, 6);
        break;
    case 21:
        RedrawFrameByRect(1, 13, 23, 4);
        break;
    case 22:
        RedrawFrameByRect(1, 14, 23, 2);
        break;
    }
    CopyBgTilemapBufferToVram(1);
}

static void RedrawFrameByRect(int left, int top, int width, int height)
{
    u16 *tilemap;
    int right;
    int bottom;
    int x, y;

    tilemap = sEasyChatGraphicsResources->bg1TilemapBuffer;
    right = left + width - 1;
    bottom = top + height - 1;
    x = left;
    y = top;
    tilemap[y * 32 + x] = 0x4001;
    x++;
    for (; x < right; x++)
        tilemap[y * 32 + x] = 0x4002;

    tilemap[y * 32 + x] = 0x4003;
    y++;
    for (; y < bottom; y++)
    {
        tilemap[y * 32 + left] = 0x4005;
        x = left + 1;
        for (; x < right; x++)
            tilemap[y * 32 + x] = 0x4000;

        tilemap[y * 32 + x] = 0x4007;
    }

    tilemap[y * 32 + left] = 0x4009;
    x = left + 1;
    for (; x < right; x++)
        tilemap[y * 32 + x] = 0x400A;

    tilemap[y * 32 + x] = 0x400B;
    SetRegWin0Coords((left + 1) * 8, (top + 1) * 8, (width - 2) * 8, (height - 2) * 8);
}

static void InitBg2Scroll(void)
{
    ChangeBgY(2, 0x800, 0);
    sEasyChatGraphicsResources->bg2ScrollRow = 0;
}

static void ScheduleBg2VerticalScroll(s16 direction, u8 speed)
{
    u32 bgY;
    s16 totalDelta;

    bgY = GetBgY(2);
    sEasyChatGraphicsResources->bg2ScrollRow += direction;
    totalDelta = direction * 16;
    bgY += totalDelta * 256;
    if (speed)
    {
        sEasyChatGraphicsResources->tgtBgY = bgY;
        sEasyChatGraphicsResources->deltaBgY = speed * 256;
        if (totalDelta < 0)
            sEasyChatGraphicsResources->deltaBgY = -sEasyChatGraphicsResources->deltaBgY;
    }
    else
    {
        ChangeBgY(2, bgY, 0);
    }
}

static bool8 AnimateBg2VerticalScroll(void)
{
    int bgY;

    bgY = GetBgY(2);
    if (bgY == sEasyChatGraphicsResources->tgtBgY)
    {
        return FALSE;
    }
    else
    {
        ChangeBgY(2, sEasyChatGraphicsResources->deltaBgY, 1);
        return TRUE;
    }
}

static u16 GetBg2ScrollRow(void)
{
    return sEasyChatGraphicsResources->bg2ScrollRow;
}

static void SetRegWin0Coords(u8 left, u8 top, u8 width, u8 height)
{
    u16 horizontalDimensions = WIN_RANGE(left, left + width);
    u16 verticalDimensions = WIN_RANGE(top, top + height);
    SetGpuReg(REG_OFFSET_WIN0H, horizontalDimensions);
    SetGpuReg(REG_OFFSET_WIN0V, verticalDimensions);
}

static void LoadSpriteGfx(void)
{
    u32 i;
    LoadSpriteSheets(sEasyChatSpriteSheets);
    LoadSpritePalettes(sEasyChatSpritePalettes);
    for (i = 0; i < ARRAY_COUNT(sEasyChatCompressedSpriteSheets); i++)
        LoadCompressedSpriteSheet(&sEasyChatCompressedSpriteSheets[i]);
}

static void CreateSelectDestFieldCursorSprite(void)
{
    u8 frameId = GetEasyChatScreenFrameId();
    s16 x = (sPhraseFrameDimensions[frameId].left + EC_WORD_SPACING - 1) * 8 + 4;
    s16 y = (sPhraseFrameDimensions[frameId].top + 1) * 8;
    u8 spriteId = CreateSprite(&sSpriteTemplate_TriangleCursor, x, y, 2);
    sEasyChatGraphicsResources->selectDestFieldCursorSprite = &gSprites[spriteId];
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->data[1] = 1;
}

static void SpriteCB_BounceCursor(struct Sprite *sprite)
{
    if (sprite->data[1])
    {
        if (++sprite->data[0] > 2)
        {
            sprite->data[0] = 0;
            if (++sprite->x2 > 0)
                sprite->x2 = -6;
        }
    }
}

static void SetSelectDestFieldCursorSpritePosAndResetAnim(u8 x, u8 y)
{
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->x = x * 8 + 4;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->y = (y + 1) * 8;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->x2 = 0;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->data[0] = 0;
}

static void FreezeSelectDestFieldCursorSprite(void)
{
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->data[0] = 0;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->data[1] = 0;
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->x2 = 0;
}

static void UnfreezeSelectDestFieldCursorSprite(void)
{
    sEasyChatGraphicsResources->selectDestFieldCursorSprite->data[1] = 1;
}

static void CreateRedRectangularCursorSpritePair(void)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_RectangleCursor, 0, 0, 3);
    sEasyChatGraphicsResources->rectCursorSprite = &gSprites[spriteId];
    EC_MoveCursor();
}

static void DestroyRedRectangularCursor(void)
{
    DestroySprite(sEasyChatGraphicsResources->rectCursorSprite);
    sEasyChatGraphicsResources->rectCursorSprite = NULL;
}

static void EC_MoveCursor(void)
{
    s8 x;
    s8 y;

    if (sEasyChatGraphicsResources->rectCursorSprite != NULL)
    {
        GetECSelectGroupCursorCoords(&x, &y);
        if (!IsEasyChatAlphaMode())
            MoveCursor_Group(x, y);
        else
            MoveCursor_Alpha(x, y);
    }
}

static void MoveCursor_Group(s8 x, s8 y)
{
    if (x != (s8)EC_BLUE_BOX_CURSOR_X)
    {
        StartSpriteAnim(sEasyChatGraphicsResources->rectCursorSprite, 0);
        sEasyChatGraphicsResources->rectCursorSprite->x = x * 56 + 40;
        sEasyChatGraphicsResources->rectCursorSprite->y = y * 16 + 96;
    }
    else
    {
        StartSpriteAnim(sEasyChatGraphicsResources->rectCursorSprite, 1);
        sEasyChatGraphicsResources->rectCursorSprite->x = 216;
        sEasyChatGraphicsResources->rectCursorSprite->y = y * 16 + 112;
    }
}

static void MoveCursor_Alpha(s8 cursorX, s8 cursorY)
{
    if (cursorX != (s8)EC_BLUE_BOX_CURSOR_X)
    {
        if (cursorX == 10 && cursorY == 1)
        {
            StartSpriteAnim(sEasyChatGraphicsResources->rectCursorSprite, 2);
            sEasyChatGraphicsResources->rectCursorSprite->x = 124;
            sEasyChatGraphicsResources->rectCursorSprite->y = cursorY * 16 + 96;
        }
        else
        {
            StartSpriteAnim(sEasyChatGraphicsResources->rectCursorSprite, 3);
            sEasyChatGraphicsResources->rectCursorSprite->x = (cursorX + cursorX / 5) * 8 + 20;
            sEasyChatGraphicsResources->rectCursorSprite->y = cursorY * 16 + 96;
            if (cursorX >= 13)
                sEasyChatGraphicsResources->rectCursorSprite->x += 8;
        }
    }
    else
    {
        StartSpriteAnim(sEasyChatGraphicsResources->rectCursorSprite, 1);
        sEasyChatGraphicsResources->rectCursorSprite->x = 216;
        sEasyChatGraphicsResources->rectCursorSprite->y = cursorY * 16 + 112;
    }
}

static void CreateSelectWordCursorSprite(void)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_TriangleCursor, 0, 0, 4);
    sEasyChatGraphicsResources->selectWordCursorSprite = &gSprites[spriteId];
    sEasyChatGraphicsResources->selectWordCursorSprite->callback = SpriteCB_SelectWordCursorSprite;
    sEasyChatGraphicsResources->selectWordCursorSprite->oam.priority = 2;
    SetSelectWordCursorSpritePos();
}

static void SpriteCB_SelectWordCursorSprite(struct Sprite *sprite)
{
    if (++sprite->data[0] > 2)
    {
        sprite->data[0] = 0;
        if (++sprite->x2 > 0)
            sprite->x2 = -6;
    }
}

static void SetSelectWordCursorSpritePos(void)
{
    s8 cursorX, cursorY;
    GetECSelectWordCursorCoords(&cursorX, &cursorY);
    SetSelectWordCursorSpritePosExplicit(cursorX * EC_WORD_COLUMN_WIDTH + 2, cursorY * 2 + 11);
}

static void SetSelectWordCursorSpritePosExplicit(u8 x, u8 y)
{
    if (sEasyChatGraphicsResources->selectWordCursorSprite != NULL)
    {
        sEasyChatGraphicsResources->selectWordCursorSprite->x = x * 8 + 4;
        sEasyChatGraphicsResources->selectWordCursorSprite->y = (y + 1) * 8;
        sEasyChatGraphicsResources->selectWordCursorSprite->x2 = 0;
        sEasyChatGraphicsResources->selectWordCursorSprite->data[0] = 0;
    }
}

static void DestroySelectWordCursorSprite(void)
{
    if (sEasyChatGraphicsResources->selectWordCursorSprite != NULL)
    {
        DestroySprite(sEasyChatGraphicsResources->selectWordCursorSprite);
        sEasyChatGraphicsResources->selectWordCursorSprite = NULL;
    }
}

static void CreateSelectGroupHelpSprite(void)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_ButtonWindow, 208, 128, 6);
    sEasyChatGraphicsResources->selectGroupHelpSprite = &gSprites[spriteId];
    sEasyChatGraphicsResources->selectGroupHelpSprite->x2 = -64;

    spriteId = CreateSprite(&sSpriteTemplate_ModeWindow, 208, 80, 5);
    sEasyChatGraphicsResources->modeIconsSprite = &gSprites[spriteId];
    sEasyChatGraphicsResources->modeIconState = 0;
}

static bool8 AnimateSeletGroupModeAndHelpSpriteEnter(void)
{
    switch (sEasyChatGraphicsResources->modeIconState)
    {
    default:
        return FALSE;
    case 0:
        sEasyChatGraphicsResources->selectGroupHelpSprite->x2 += 8;
        if (sEasyChatGraphicsResources->selectGroupHelpSprite->x2 >= 0)
        {
            sEasyChatGraphicsResources->selectGroupHelpSprite->x2 = 0;
            if (!IsEasyChatAlphaMode())
                StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TO_GROUP);
            else
                StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TO_ALPHABET);

            sEasyChatGraphicsResources->modeIconState++;
        }
        break;
    case 1:
        if (sEasyChatGraphicsResources->modeIconsSprite->animEnded)
        {
            sEasyChatGraphicsResources->modeIconState = 2;
            return FALSE;
        }
    }

    return TRUE;
}

static void StartModeIconHidingAnimation(void)
{
    sEasyChatGraphicsResources->modeIconState = 0;
    StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TO_HIDDEN);
}

static bool8 RunModeIconHidingAnimation(void)
{
    switch (sEasyChatGraphicsResources->modeIconState)
    {
    default:
        return FALSE;
    case 0:
        if (sEasyChatGraphicsResources->modeIconsSprite->animEnded)
            sEasyChatGraphicsResources->modeIconState = 1;
        break;
    case 1:
        sEasyChatGraphicsResources->selectGroupHelpSprite->x2 -= 8;
        if (sEasyChatGraphicsResources->selectGroupHelpSprite->x2 <= -64)
        {
            DestroySprite(sEasyChatGraphicsResources->modeIconsSprite);
            DestroySprite(sEasyChatGraphicsResources->selectGroupHelpSprite);
            sEasyChatGraphicsResources->modeIconsSprite = NULL;
            sEasyChatGraphicsResources->selectGroupHelpSprite = NULL;
            sEasyChatGraphicsResources->modeIconState++;
            return FALSE;
        }
    }

    return TRUE;
}

static void ShrinkModeIconsSprite(void)
{
    StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TRANSITION);
}

static void ShowModeIconsSprite(void)
{
    if (IsEasyChatAlphaMode() == EC_MODE_GROUPS)
        StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TO_GROUP);
    else
        StartSpriteAnim(sEasyChatGraphicsResources->modeIconsSprite, MODEWINDOW_ANIM_TO_ALPHABET);
}

static bool8 ModeIconsSpriteAnimIsEnded(void)
{
    return (sEasyChatGraphicsResources->modeIconsSprite->animEnded == 0);
}

static void CreateVerticalScrollArrowSprites(void)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_ScrollIndicator, 96, 80, 0);
    if (spriteId != MAX_SPRITES)
        sEasyChatGraphicsResources->upTriangleCursorSprite = &gSprites[spriteId];

    spriteId = CreateSprite(&sSpriteTemplate_ScrollIndicator, 96, 156, 0);
    if (spriteId != MAX_SPRITES)
    {
        sEasyChatGraphicsResources->downTriangleCursorSprite = &gSprites[spriteId];
        sEasyChatGraphicsResources->downTriangleCursorSprite->vFlip = TRUE;
    }

    HideVerticalScrollArrowSprites();
}

static void UpdateVerticalScrollArrowVisibility(void)
{
    sEasyChatGraphicsResources->upTriangleCursorSprite->invisible = !ShouldDrawECUpArrow();
    sEasyChatGraphicsResources->downTriangleCursorSprite->invisible = !ShouldDrawECDownArrow();
}

static void HideVerticalScrollArrowSprites(void)
{
    sEasyChatGraphicsResources->upTriangleCursorSprite->invisible = TRUE;
    sEasyChatGraphicsResources->downTriangleCursorSprite->invisible = TRUE;
}

static void UpdateVerticalScrollArrowSpriteXPos(int direction)
{
    if (direction == EC_SCROLL_GROUPS)
    {
        sEasyChatGraphicsResources->upTriangleCursorSprite->x = 96;
        sEasyChatGraphicsResources->downTriangleCursorSprite->x = 96;
    }
    else
    {
        sEasyChatGraphicsResources->upTriangleCursorSprite->x = 120;
        sEasyChatGraphicsResources->downTriangleCursorSprite->x = 120;
    }
}

static void CreateStartSelectButtonsSprites(void)
{
    u8 spriteId = CreateSprite(&sSpriteTemplate_StartSelectButtons, 220, 84, 1);
    if (spriteId != MAX_SPRITES)
        sEasyChatGraphicsResources->startPgUpButtonSprite = &gSprites[spriteId];

    spriteId = CreateSprite(&sSpriteTemplate_StartSelectButtons, 220, 156, 1);
    if (spriteId != MAX_SPRITES)
    {
        sEasyChatGraphicsResources->selectPgDnButtonSprite = &gSprites[spriteId];
        StartSpriteAnim(sEasyChatGraphicsResources->selectPgDnButtonSprite, 1);
    }

    HideStartSelectButtonSprites();
}

static void UpdateStartSelectButtonSpriteVisibility(void)
{
    sEasyChatGraphicsResources->startPgUpButtonSprite->invisible = !ShouldDrawECUpArrow();
    sEasyChatGraphicsResources->selectPgDnButtonSprite->invisible = !ShouldDrawECDownArrow();
}

static void HideStartSelectButtonSprites(void)
{
    sEasyChatGraphicsResources->startPgUpButtonSprite->invisible = TRUE;
    sEasyChatGraphicsResources->selectPgDnButtonSprite->invisible = TRUE;
}

