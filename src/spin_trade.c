#include "global.h"
#include "bg.h"
#include "decompress.h"
#include "digit_obj_util.h"
#include "dynamic_placeholder_text_util.h"
#include "gpu_regs.h"
#include "link.h"
#include "link_rfu.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "new_menu_helpers.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokemon.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "strings.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_pokemon_sprites.h"
#include "trig.h"
#include "union_room.h"
#include "window.h"
#include "constants/songs.h"
#include "spin_trade.h"

// Functions of this screen that are defined further down, in retail order.
static void SpinTrade_Task_Intro(u8 taskId);
#if REVISION < 0xA
static void SpinTrade_DebugPrint(u8 taskId);
#endif
static void SpinTrade_WritePlayerNames(void);
static void SpinTrade_InitBgsAndWindows(void);
static void SpinTrade_FreeBgsAndWindows(void);
static void SpinTrade_ShowPlayerNames(void);
static int SpinTrade_InitSequence(void);
static void SpinTrade_SetPokemonGraphic(u8 taskId);
static void SpinTrade_ShowSelectedMonGraphic(u8 taskId);
static int SpinTrade_InitMonInBallDemo(void);
static int SpinTrade_InitMonOutBallDemo(int partnerId);
static void SpinTrade_SetupBalls(void);
static void SpinTrade_SetupSmokes(void);
static void SpinTrade_Task_RotateBalls(u8 taskId);
static void SpinTrade_Task_UpdateWheelPalette(u8 taskId);
static void SpinTrade_Task_ShowSelectedMon(u8 taskId);
static void SpinTrade_Task_StartRound(u8 taskId);
static void SpinTrade_Task_FinishSelection(u8 taskId);
static void SpinTrade_Task_ReceiveMon(u8 taskId);
static void SpinTrade_Task_NextSelection(u8 taskId);
static void SpinTrade_Task_HideMonInSmoke(u8 taskId);
static void SpinTrade_Task_RemoveBallInSmoke(u8 taskId);
static void SpinTrade_PrintMessage(u8 windowId, const u8 *str, u8 left, u8 top, int speed, int textType);
static int SpinTrade_AddBallSprite(u8 ballX, u8 ballY);
static int SpinTrade_AddPlatformSprite(u8 centerX, u8 centerY, int playerId);
static void SpriteCB_FollowNearestBall(struct Sprite *sprite);
static void SpriteCB_SpinTradeBall(struct Sprite *sprite);
static void SpriteCB_SpinTradePlatform(struct Sprite *sprite);
static void SpriteCB_SplitSmoke(struct Sprite *sprite);
static void SpriteCB_ExpandSmoke(struct Sprite *sprite);
static void SpriteCB_ScatterSmoke(struct Sprite *sprite);
static void SpinTrade_AddSmokeSmallSprite(int animationId, int originX, int originY, s16 xStep, s16 yStep);
static int SpinTrade_HasSelectedMon(u8 playerId);
static void SpinTrade_ScrollBgToMon(u16 monIndex, u16 spriteX, u16 spriteY);
void CB2_SpinTradeMain(void);

// Spin Trade is the Japanese-exclusive Union Room activity in which up to five
// linked players spin a table of Monster Balls around and swap the Pokemon
// that pop out of them.  The whole screen was dropped from the international
// releases, so it is ported here straight from the retail Japanese build
// (Japanese 0x14FEE4 - 0x15294C).

#if REVISION < 0xA
// The number display helpers live in the link test screen code, which is the
// only place the retail build implements them.
void InitLinkTestBG(u8 paletteNum, u8 bgNum, u8 screenBaseBlock, u8 charBaseBlock, u16 baseChar);
#endif

// The retail Japanese build links the window frame loader as a global helper
// (the international build only uses it internally).
void LoadUserWindowGfxByFrameOnBg(u8 bgId, u8 frameType, u16 destOffset, u8 palOffset);

#if REVISION < 0xA
// Number readout used by the retail build's link test screen (Japanese 0x08008F5C)
// and by the debug readouts of the wireless minigames.
void LinkTest_PrintHex(u32 num, u8 x, u8 y, u8 length);
#endif

// Rotation helper that the battle animations implement (Japanese 0x08074FFC).
void SetSpriteRotScale(u8 spriteId, s16 xScale, s16 yScale, u16 rotation);

// Empties the buffer of the commands the wireless transport has received
// (Japanese 0x080FCAA0).
void ClearRecvCommands(void);

// Window ids of the spin trade screen (Japanese 0x43D58C).
enum
{
    SPIN_TRADE_WIN_MESSAGE,
    SPIN_TRADE_WIN_PLAYER1,
    SPIN_TRADE_WIN_PLAYER2,
    SPIN_TRADE_WIN_PLAYER3,
    SPIN_TRADE_WIN_PLAYER4,
    SPIN_TRADE_WIN_PLAYER5,
    SPIN_TRADE_WIN_SPEED,
    SPIN_TRADE_WIN_POKE0,
    SPIN_TRADE_WIN_POKE1,
    SPIN_TRADE_WIN_POKE2,
    SPIN_TRADE_WIN_POKE3,
    SPIN_TRADE_WIN_POKE4,
    SPIN_TRADE_WIN_COUNT,
};

// Private work area of the spin trade screen (112 bytes in the retail build).
struct SpinTrade
{
    u32 monPicData[3];
    u32 initState;
    s32 wheelRotation;
    s32 targetVelocity;
    s32 angularVelocity;
    u16 monSpriteId;
    u16 playerBallSpriteId;
    u16 windowAnimData[5];
    u16 numButtonPresses;
    u16 inputTimer;
    u16 unused2E[10];
    u8 partyCount;
    u8 ballSpriteIds[5];
    u8 platformSpriteIds[5];
    u8 ballAnimFinished[5];
    u16 unused52;
    u8 textColors[3];
    u8 recvWaitTimer;
    u8 showSpeed;
    u8 receivedBlockMask;
    u8 maskSpriteId;
    u8 spinState;
    u8 inputTaskId;
    u16 selectionInfo[4];
    u8 playerCountText[10];
};

EWRAM_DATA static struct SpinTrade *sSpinTrade = NULL;

// Counters of the wireless transport that the debug readout of the retail
// build displays (Japanese 0x0203AB80).
struct SpinTradeLinkStats
{
    u32 unused;
    u16 frameCounter;
    u16 recvCount;
};

static struct SpinTradeLinkStats sSpinTradeLinkStats;

extern struct SpinTradeLinkStats sRfuDebug;

static const u16 sSpinTradeBallPaletteData[] = INCBIN_U16("graphics/spin_trade/ball.gbapal");
static const u16 sSpinTradePlatformPalette1[] = INCBIN_U16("graphics/spin_trade/platform_1.gbapal");
static const u16 sSpinTradePlatformPalette2[] = INCBIN_U16("graphics/spin_trade/platform_2.gbapal");
static const u16 sSpinTradePlatformPalette3[] = INCBIN_U16("graphics/spin_trade/platform_3.gbapal");
static const u16 sSpinTradePlatformPalette4[] = INCBIN_U16("graphics/spin_trade/platform_4.gbapal");
static const u16 sSpinTradePlatformPalette5[] = INCBIN_U16("graphics/spin_trade/platform_5.gbapal");
static const u32 sSpinTradeBallsNormal[] = INCBIN_U32("graphics/spin_trade/balls_normal.4bpp.lz");
static const u32 sSpinTradeBallsTransparent[] = INCBIN_U32("graphics/spin_trade/balls_transparent.4bpp.lz");
static const u32 sSpinTradeBallsSpin[] = INCBIN_U32("graphics/spin_trade/balls_spin.4bpp.lz");
static const u32 sSpinTradeBallsMini[] = INCBIN_U32("graphics/spin_trade/balls_mini.4bpp.lz");
static const u32 sSpinTradePlatform[] = INCBIN_U32("graphics/spin_trade/platform.4bpp.lz");
static const u16 sSpinTradeSmokePaletteData[] = INCBIN_U16("graphics/spin_trade/smoke.gbapal");
static const u32 sSpinTradeLargeSmokeGfx[] = INCBIN_U32("graphics/spin_trade/smoke_large.4bpp.lz");
static const u32 sSpinTradeSmallSmokeGfx[] = INCBIN_U32("graphics/spin_trade/smoke_small.4bpp.lz");
static const u16 sSpinTradePalette[] = INCBIN_U16("graphics/spin_trade/palette.gbapal");
static const u32 sSpinTradeBg1Gfx[] = INCBIN_U32("graphics/spin_trade/bg1.4bpp.lz");
static const u32 sSpinTradeBg1Tilemap[] = INCBIN_U32("graphics/spin_trade/bg1.bin.lz");
static const u32 sSpinTradeBg3Gfx[] = INCBIN_U32("graphics/spin_trade/bg3.4bpp.lz");
static const u32 sSpinTradeBg3Tilemap0[] = INCBIN_U32("graphics/spin_trade/bg3_0.bin.lz");
static const u32 sSpinTradeBg3Tilemap1[] = INCBIN_U32("graphics/spin_trade/bg3_1.bin.lz");
static const u32 sSpinTradeBg3Tilemap2[] = INCBIN_U32("graphics/spin_trade/bg3_2.bin.lz");
static const u16 sSpinTradeSpeedDigitsPal[] = INCBIN_U16("graphics/spin_trade/speed_digits.pal");
static const u32 sSpinTradeSpeedDigitsGfx[] = INCBIN_U32("graphics/spin_trade/speed_digits.4bpp.lz");

// Tags of the sprite graphics of the spin trade actors (Japanese 0x43D30C).
#define SPIN_TRADE_BALL_TAG        20000
#define SPIN_TRADE_BALL_PAL_TAG    20001
#define SPIN_TRADE_BALL_SMALL_TAG  25000
#define SPIN_TRADE_PLATFORM_TAG 30000
#define SPIN_TRADE_SMOKE_BIG_TAG   10002
#define SPIN_TRADE_SMOKE_SMALL_TAG 10003
#define SPIN_TRADE_SMOKE_PAL_TAG   10001

// Shape of the path the monster balls ride on (Japanese 0x15109C).
#define SPIN_TRADE_RADIUS_X 80
#define SPIN_TRADE_RADIUS_Y 20
#define SPIN_TRADE_PLATFORM_HEIGHT 12

// Affine scale decreases as the ball moves toward the front of the wheel.
#define SPIN_TRADE_SCALE_FRONT 0x100
#define SPIN_TRADE_SCALE_BACK  0x280
#define SPIN_TRADE_SCALE_STEP  ((SPIN_TRADE_SCALE_BACK - SPIN_TRADE_SCALE_FRONT) / (2 * SPIN_TRADE_RADIUS_Y))

// Speed of the wheel and the command the players use to share it.
#define SPIN_TRADE_MAX_SPEED 0x800
#define SPIN_TRADE_SPEED_STEP  (SPIN_TRADE_MAX_SPEED / 10)
#define SPIN_TRADE_RFU_COMMAND     0x2F00
// Part of the background palette that holds the table of the wheel.
#define SPIN_TRADE_TABLE_PAL_OFFSET 33
#define SPIN_TRADE_TABLE_PAL_SIZE   12

// The templates below hold the addresses of the sprite graphics of the retail
// build.  Those graphics are stored in a part of its read only data that is
// not covered by this translation unit, so they are spelled out here.

static const struct OamData sSpinTradeBallOamData =
{
    .affineMode = ST_OAM_AFFINE_NORMAL,
    .size = SPRITE_SIZE(64x64),
    .shape = SPRITE_SHAPE(64x64),
    .priority = 1,
};

static const union AnimCmd sSpinTradeBallAnim0[] = { ANIMCMD_FRAME(0, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim1[] = { ANIMCMD_FRAME(64, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim2[] = { ANIMCMD_FRAME(128, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim3[] = { ANIMCMD_FRAME(192, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim4[] = { ANIMCMD_FRAME(256, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim5[] = { ANIMCMD_FRAME(320, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim6[] = { ANIMCMD_FRAME(384, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim7[] = { ANIMCMD_FRAME(448, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim8[] = { ANIMCMD_FRAME(512, 11), ANIMCMD_END };
static const union AnimCmd sSpinTradeBallAnim9[] = { ANIMCMD_FRAME(576, 11), ANIMCMD_END };

static const union AnimCmd *const sSpinTradeBallAnimTable[] =
{
    sSpinTradeBallAnim0,
    sSpinTradeBallAnim1,
    sSpinTradeBallAnim2,
    sSpinTradeBallAnim3,
    sSpinTradeBallAnim4,
    sSpinTradeBallAnim5,
    sSpinTradeBallAnim6,
    sSpinTradeBallAnim7,
    sSpinTradeBallAnim8,
    sSpinTradeBallAnim9,
};

static const struct CompressedSpriteSheet sSpinTradeBallSheet0 =
{
    .data = sSpinTradeBallsNormal,
    .size = 0x2000,
    .tag = SPIN_TRADE_BALL_TAG,
};

static const struct CompressedSpriteSheet sSpinTradeBallSheet1 =
{
    .data = sSpinTradeBallsTransparent,
    .size = 0x2000,
    .tag = SPIN_TRADE_BALL_TAG + 10,
};

static const struct CompressedSpriteSheet sSpinTradeBallSheet2 =
{
    .data = sSpinTradeBallsSpin,
    .size = 0x1000,
    .tag = SPIN_TRADE_BALL_TAG + 20,
};

static const struct CompressedSpriteSheet sSpinTradeBallSmallSheet =
{
    .data = sSpinTradeBallsMini,
    .size = 0x200,
    .tag = SPIN_TRADE_BALL_SMALL_TAG,
};

static const struct CompressedSpriteSheet sSpinTradePlatformSheet =
{
    .data = sSpinTradePlatform,
    .size = 0x400,
    .tag = SPIN_TRADE_PLATFORM_TAG,
};

static const struct SpritePalette sSpinTradeBallPalette =
{
    .data = sSpinTradeBallPaletteData,
    .tag = SPIN_TRADE_BALL_PAL_TAG,
};

// Sprites of the ball that is drawn on top of the wheel.
static const u8 sBallAnimByAngle[] =
{
    0, 1, 2, 3, 4, 5, 6, 7,
    8, 9, 9, 9, 9, 9, 9, 9,
};

static const struct SpriteTemplate sSpinTradeBallTemplate =
{
    .tileTag = SPIN_TRADE_BALL_TAG,
    .paletteTag = SPIN_TRADE_BALL_PAL_TAG,
    .oam = &sSpinTradeBallOamData,
    .anims = sSpinTradeBallAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_SpinTradeBall,
};

static const struct OamData sSpinTradePlatformOamData =
{
    .affineMode = ST_OAM_AFFINE_NORMAL,
    .size = SPRITE_SIZE(64x32),
    .shape = SPRITE_SHAPE(64x32),
    .priority = 1,
};

static const union AnimCmd sSpinTradePlatformAnim0[] = { ANIMCMD_FRAME(0, 11), ANIMCMD_END };

static const struct SpritePalette sSpinTradePlatformPalettes[] =
{
    { .data = sSpinTradePlatformPalette1, .tag = SPIN_TRADE_PLATFORM_TAG + 1 },
    { .data = sSpinTradePlatformPalette2, .tag = SPIN_TRADE_PLATFORM_TAG + 2 },
    { .data = sSpinTradePlatformPalette3, .tag = SPIN_TRADE_PLATFORM_TAG + 3 },
    { .data = sSpinTradePlatformPalette4, .tag = SPIN_TRADE_PLATFORM_TAG + 4 },
    { .data = sSpinTradePlatformPalette5, .tag = SPIN_TRADE_PLATFORM_TAG + 5 },
};

static const union AnimCmd *const sSpinTradePlatformAnimTable[] =
{
    sSpinTradePlatformAnim0,
};

static const struct SpriteTemplate sSpinTradePlatformTemplate[] =
{
    {
        .tileTag = SPIN_TRADE_PLATFORM_TAG,
        .paletteTag = SPIN_TRADE_PLATFORM_TAG + 1,
        .oam = &sSpinTradePlatformOamData,
        .anims = sSpinTradePlatformAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_SpinTradePlatform,
    }, {
        .tileTag = SPIN_TRADE_PLATFORM_TAG,
        .paletteTag = SPIN_TRADE_PLATFORM_TAG + 2,
        .oam = &sSpinTradePlatformOamData,
        .anims = sSpinTradePlatformAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_SpinTradePlatform,
    }, {
        .tileTag = SPIN_TRADE_PLATFORM_TAG,
        .paletteTag = SPIN_TRADE_PLATFORM_TAG + 3,
        .oam = &sSpinTradePlatformOamData,
        .anims = sSpinTradePlatformAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_SpinTradePlatform,
    }, {
        .tileTag = SPIN_TRADE_PLATFORM_TAG,
        .paletteTag = SPIN_TRADE_PLATFORM_TAG + 4,
        .oam = &sSpinTradePlatformOamData,
        .anims = sSpinTradePlatformAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_SpinTradePlatform,
    }, {
        .tileTag = SPIN_TRADE_PLATFORM_TAG,
        .paletteTag = SPIN_TRADE_PLATFORM_TAG + 5,
        .oam = &sSpinTradePlatformOamData,
        .anims = sSpinTradePlatformAnimTable,
        .images = NULL,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_SpinTradePlatform,
    },
};

static const struct OamData sOam_LargeSmoke =
{
    .size = SPRITE_SIZE(64x64),
    .shape = SPRITE_SHAPE(64x64),
};

static const struct OamData sOam_SmallSmoke =
{
    .size = SPRITE_SIZE(32x32),
    .shape = SPRITE_SHAPE(32x32),
};

static const union AnimCmd sSpinTradeSmokeBigAnim0[] = { ANIMCMD_FRAME(0, 6), ANIMCMD_END };
static const union AnimCmd sSpinTradeSmokeSmallAnim0[] = { ANIMCMD_FRAME(0, 6), ANIMCMD_END };

static const union AnimCmd sSpinTradeSmokeSmallAnim1[] =
{
    ANIMCMD_FRAME(0x10, 6),
    ANIMCMD_FRAME(0x20, 6),
    ANIMCMD_FRAME(0x30, 6),
    ANIMCMD_END,
};

static const union AnimCmd sSpinTradeSmokeSmallAnim2[] =
{
    ANIMCMD_FRAME(0x10, 6, TRUE, FALSE),
    ANIMCMD_FRAME(0x20, 6, TRUE, FALSE),
    ANIMCMD_FRAME(0x30, 6, TRUE, FALSE),
    ANIMCMD_END,
};

static const union AnimCmd sSpinTradeSmokeSmallAnim3[] =
{
    ANIMCMD_FRAME(0x10, 6, FALSE, TRUE),
    ANIMCMD_FRAME(0x20, 6, FALSE, TRUE),
    ANIMCMD_FRAME(0x30, 6, FALSE, TRUE),
    ANIMCMD_END,
};

static const union AnimCmd sSpinTradeSmokeSmallAnim4[] =
{
    ANIMCMD_FRAME(0x10, 6, TRUE, TRUE),
    ANIMCMD_FRAME(0x20, 6, TRUE, TRUE),
    ANIMCMD_FRAME(0x30, 6, TRUE, TRUE),
    ANIMCMD_END,
};

static const union AnimCmd *const sSpinTradeSmokeBigAnimTable[] =
{
    sSpinTradeSmokeBigAnim0,
};

static const union AnimCmd *const sSpinTradeSmokeSmallAnimTable[] =
{
    sSpinTradeSmokeSmallAnim0,
    sSpinTradeSmokeSmallAnim1,
    sSpinTradeSmokeSmallAnim2,
    sSpinTradeSmokeSmallAnim3,
    sSpinTradeSmokeSmallAnim4,
};

static const struct CompressedSpriteSheet sSpinTradeSmokeBigSheet =
{
    .data = sSpinTradeLargeSmokeGfx,
    .size = 0x800,
    .tag = SPIN_TRADE_SMOKE_BIG_TAG,
};

static const struct CompressedSpriteSheet sSpinTradeSmokeSmallSheet =
{
    .data = sSpinTradeSmallSmokeGfx,
    .size = 0x800,
    .tag = SPIN_TRADE_SMOKE_SMALL_TAG,
};

static const struct SpritePalette sSpinTradeSmokePal =
{
    .data = sSpinTradeSmokePaletteData,
    .tag = SPIN_TRADE_SMOKE_PAL_TAG,
};

static const struct SpriteTemplate sSpinTradeSmokeBigTemplate =
{
    .tileTag = SPIN_TRADE_SMOKE_BIG_TAG,
    .paletteTag = SPIN_TRADE_SMOKE_PAL_TAG,
    .oam = &sOam_LargeSmoke,
    .anims = sSpinTradeSmokeBigAnimTable,
    .images = NULL,
    .affineAnims = NULL,
    .callback = SpriteCB_SplitSmoke,
};

static const struct SpriteTemplate sSpinTradeSmokeSmallTemplate =
{
    .tileTag = SPIN_TRADE_SMOKE_SMALL_TAG,
    .paletteTag = SPIN_TRADE_SMOKE_PAL_TAG,
    .oam = &sOam_SmallSmoke,
    .anims = sSpinTradeSmokeSmallAnimTable,
    .images = NULL,
    .affineAnims = NULL,
    .callback = SpriteCB_ExpandSmoke,
};

static const union AnimCmd sSpinTradeBallSmallAnim0[] = { ANIMCMD_FRAME(0, 11), ANIMCMD_END };

static const union AnimCmd *const sSpinTradeBallSmallAnimTable[] =
{
    sSpinTradeBallSmallAnim0,
};

static const struct SpriteTemplate sSpinTradeBallSmallTemplate =
{
    .tileTag = SPIN_TRADE_BALL_SMALL_TAG,
    .paletteTag = SPIN_TRADE_BALL_PAL_TAG,
    .oam = &sOam_SmallSmoke,
    .anims = sSpinTradeBallSmallAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

// Frame descriptors handed to InitBgsFromTemplates (Japanese 0x43D57C).
static const struct BgTemplate sSpinTradeBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 3, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 0, .mapBaseIndex = 21, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
    { .bg = 2, .charBaseIndex = 1, .mapBaseIndex = 22, .screenSize = 0, .paletteMode = 0, .priority = 2, .baseTile = 0 },
    { .bg = 3, .charBaseIndex = 2, .mapBaseIndex = 23, .screenSize = 0, .paletteMode = 0, .priority = 3, .baseTile = 0 },
};

// Window templates of the spin trade screen (Japanese 0x43D58C).
static const struct WindowTemplate sSpinTradeWindowTemplates[] =
{
    { 0,  2, 15, 26, 4, 15,  20 },  // message box
    { 0,  0,  0,  9, 3, 15, 124 },  // player 1 name
    { 0,  0,  3,  9, 2, 15, 151 },  // player 2 name
    { 0, 21,  3,  9, 2, 15, 169 },  // player 3 name
    { 0,  0,  5,  9, 3, 15, 187 },  // player 4 name
    { 0, 21,  5,  9, 3, 15, 214 },  // player 5 name
    { 0, 21,  0,  9, 2, 15, 241 },  // wheel speed
    { 2,  1,  1,  8, 8,  8,   1 },  // Pokemon 0
    { 2,  9,  1,  8, 8,  9,  65 },  // Pokemon 1
    { 2, 17,  1,  8, 8, 10, 129 },  // Pokemon 2
    { 2,  1,  9,  8, 8, 11, 193 },  // Pokemon 3
    { 2,  9,  9,  8, 8, 12, 257 },  // Pokemon 4
    DUMMY_WIN_TEMPLATE,
};

// Yes/No prompt window (Japanese 0x43D5F4).
static const struct WindowTemplate sSpinTradeYesNoWindowTemplate =
    { 0, 21, 9, 6, 4, 15, 321 };

static const u8 *const sSpinTradeBg3Tilemaps[] =
{
    (const u8 *)sSpinTradeBg3Tilemap0,
    (const u8 *)sSpinTradeBg3Tilemap1,
    (const u8 *)sSpinTradeBg3Tilemap2,
};

static const u8 sBlankTile[] =
{
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};

// Tag of the tiles and the palette of the digit object that prints the turn
// speed of the wheel (Japanese 0x43D628).
#define SPIN_TRADE_SPEED_DIGITS_TAG 23000

static const struct SpriteSheet sSpeedDigitsSheet =
{
    .data = sSpinTradeSpeedDigitsGfx,
    .size = 0,
    .tag = SPIN_TRADE_SPEED_DIGITS_TAG,
};

static const struct SpritePalette sSpeedDigitsPalette =
{
    .data = sSpinTradeSpeedDigitsPal,
    .tag = SPIN_TRADE_SPEED_DIGITS_TAG + 1,
};

static const struct DigitObjUtilTemplate sSpeedDigitsTemplate =
{
    .strConvMode = 1,
    .shape = SPRITE_SHAPE(8x16),
    .size = SPRITE_SIZE(8x16),
    .priority = 0,
    .oamCount = 7,
    .xDelta = 10,
    .x = 160,
    .y = 2,
    .spriteSheet = {.uncompressed = &sSpeedDigitsSheet},
    .spritePal = &sSpeedDigitsPalette,
};

// Messages of the screen, in the text encoding of the retail build
// (Japanese 0x43D648).
static const u8 sText_SpinTradeGreeting[] = {
    0xF7, 0x00, 0x16, 0x2E, 0x44, 0xFE,
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00,
    0x1A, 0x3D, 0x22, 0x1F, 0x0D, 0xAB, 0xFB, 0xFF,
};

static const u8 sText_SpinTradeInstructions[] = {
    0x0A, 0x03, 0x06, 0x2E, 0x16, 0x00, 0x41, 0x0D, 0x00,
    0x9F, 0x59, 0x73, 0x7E, 0x2D, 0xFE,
    0x04, 0x27, 0x2E, 0x44, 0x08, 0x41, 0x0B, 0x02, 0xAB, 0xFB, 0xFF,
};

static const u8 sText_EnterPokeBall[] = {
    0x04, 0x27, 0x2E, 0x41, 0x00, 0x9F, 0x59, 0x73, 0x7E, 0x2D, 0xFE,
    0x0A, 0x03, 0x06, 0x2E, 0x9A, 0xAE, 0x79, 0x16, 0x00, 0x02, 0x2A, 0x1F, 0x0D, 0xAB, 0xFF,
};

static const u8 sText_ByeByeMon[] = {
    0x46, 0x02, 0x46, 0x02, 0x00, 0xF7, 0x01, 0xAB, 0xFF,
};

// Position of the Pokemon windows of the wheel (Japanese 0x43D69D).
static const u16 sMonWindowCoords[][2] =
{
    { 1, 1 },
    { 9, 1 },
    { 17, 1 },
    { 1, 9 },
    { 9, 9 },
};

static const u8 sText_ContinueSpinTrade[] = {
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00,
    0x12, 0x43, 0x09, 0x1F, 0x0D, 0x06, 0xAC, 0xFF,
};

static const u8 sText_SpinTradeOver[] = {
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00,
    0x05, 0x2C, 0x28, 0x1F, 0x0D, 0xAB, 0xFF,
};

static const u8 sText_MonArrived[] = {
    0xF7, 0x02, 0x19, 0xFE, 0xF7, 0x03, 0x37, 0x00,
    0x24, 0x50, 0x13, 0x07, 0x10, 0xAB, 0xFF,
};

static const u8 sText_TakeCareOfMon[] = {
    0xF7, 0x03, 0x2D, 0x00, 0x06, 0x2C, 0x02, 0x37, 0x50,
    0x13, 0x00, 0x01, 0x3A, 0x13, 0x18, 0xAB, 0xFF,
};

static const u8 sText_SpinTradeAgainWithPlayers[] = {
    0x23, 0x03, 0x02, 0x11, 0x45, 0x00, 0xF7, 0x00, 0x16, 0x2E, 0x44, 0xFE,
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00,
    0x0C, 0x1F, 0x0D, 0x06, 0xAC, 0xFE, 0xFF,
};

static const u8 sText_SpinTradeOverLink[] = {
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00,
    0x05, 0x2C, 0x28, 0x1F, 0x0D, 0xAB, 0xFF,
};

static const u8 sText_FriendCanceledSpinTrade[] = {
    0x39, 0x29, 0x39, 0x29, 0x0A, 0x03, 0x06, 0x2E, 0x1A, 0x00,
    0x14, 0x23, 0x41, 0x11, 0x16, 0xFE,
    0x57, 0x84, 0x7E, 0x5E, 0x79, 0x00, 0x0B, 0x2A, 0x1F, 0x0C, 0x10, 0xFA, 0xFF,
};

static void VBlankCB_SpinTrade(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void SpinTrade_InitBgsAndWindows(void)
{
    int i;

    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, sSpinTradeBgTemplates, ARRAY_COUNT(sSpinTradeBgTemplates));
    ResetTempTileDataBuffers();
    if (InitWindows(sSpinTradeWindowTemplates) == FALSE)
        return;
    DeactivateAllTextPrinters();
    for (i = 1; i < ARRAY_COUNT(sSpinTradeWindowTemplates); i++)
    {
        ClearWindowTilemap(i);
        FillWindowPixelBuffer(i, 0);
    }
    FillWindowPixelBuffer(SPIN_TRADE_WIN_MESSAGE, 0x11);
    FillBgTilemapBufferRect(0, 0, 0, 0, 30, 20, 15);
    SetBgTilemapBuffer(1, Alloc(0x800));
    SetBgTilemapBuffer(2, Alloc(0x800));
    SetBgTilemapBuffer(3, Alloc(0x800));
    LoadUserWindowGfx(0, 1, 0xD0);
    LoadUserWindowGfxByFrameOnBg(0, 3, 1, 0xE0);
    LoadPalette(sSpinTradePalette, 0, 96);
    Menu_LoadStdPalAt(0xF0);
    DecompressAndLoadBgGfxUsingHeap(1, sSpinTradeBg1Gfx, 0, 0, 0);
    DecompressAndLoadBgGfxUsingHeap(3, sSpinTradeBg3Gfx, 0, 0, 0);
    CopyToBgTilemapBuffer(1, sSpinTradeBg1Tilemap, 0, 0);
    LoadBgTiles(2, sBlankTile, 32, 0);
    FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 32, 32);
    CopyToBgTilemapBuffer(3, sSpinTradeBg3Tilemaps[2], 0, 0);
    CopyBgTilemapBufferToVram(1);
    CopyBgTilemapBufferToVram(2);
    CopyBgTilemapBufferToVram(3);
    for (i = 0; i < 8; i++)
        SetGpuReg(REG_OFFSET_BG0VOFS + i * 2, 0);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
#if REVISION < 0xA
    InitLinkTestBG(12, 0, 31, 3, 1);
#endif
}

static void SpinTrade_FreeBgsAndWindows(void)
{
    DigitObjUtil_DeletePrinter(0);
    DigitObjUtil_Free();
    sSpinTrade->showSpeed = 0;
    Free(GetBgTilemapBuffer(3));
    Free(GetBgTilemapBuffer(2));
    Free(GetBgTilemapBuffer(1));
    FreeAllWindowBuffers();
}

#if REVISION < 0xA
// Debug readout of the wireless state, enabled in the retail build together
// with the debug sprite sheet.
static void SpinTrade_DebugPrint(u8 taskId)
{
    int playerId;
    struct LinkPlayer *linkPlayer;

    LinkTest_PrintHex(gRfu.sendQueue.count, 10, 1, 2);
    LinkTest_PrintHex(gRfu.recvQueue.count, 13, 1, 2);
    LinkTest_PrintHex(gRfu.backupQueue.count, 16, 1, 2);
    LinkTest_PrintHex(GetBlockReceivedStatus(), 10, 2, 2);
    LinkTest_PrintHex(gRfuLinkStatus->connSlotFlag, 10, 3, 1);
    LinkTest_PrintHex(gRfuLinkStatus->linkLossSlotFlag, 13, 3, 1);
    for (playerId = 0; playerId < 4; playerId++)
        LinkTest_PrintHex(gRfuLinkStatus->strength[playerId], 10 + 3 * playerId, 4, 2);
    if (sRfuDebug.frameCounter++ == 60)
    {
        LinkTest_PrintHex(sRfuDebug.recvCount, 10, 5, 2);
        sRfuDebug.frameCounter = 0;
        sRfuDebug.recvCount = 0;
    }
    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        linkPlayer = &gLinkPlayers[playerId];
        LinkTest_PrintHex((linkPlayer->progressFlags & 0xF), 10, 6 + playerId, 1);
        LinkTest_PrintHex((linkPlayer->progressFlags >> 4), 12, 6 + playerId, 1);
    }
    LinkTest_PrintHex(sSpinTrade->angularVelocity, 17, 6, 3);
    LinkTest_PrintHex(sSpinTrade->targetVelocity, 13, 6, 3);
    LinkTest_PrintHex(sSpinTrade->numButtonPresses, 21, 6, 1);
    LinkTest_PrintHex(sSpinTrade->spinState, 23, 6, 1);
}
#endif

static void SpinTrade_CreateSprites(void)
{
    int spriteId, playerId;

    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        spriteId = SpinTrade_AddBallSprite(120, -40);
        gSprites[spriteId].data[2] = playerId * (255 / GetLinkPlayerCount());
        sSpinTrade->ballSpriteIds[playerId] = spriteId;
        spriteId = SpinTrade_AddPlatformSprite(120, 92, playerId);
        gSprites[spriteId].data[2] = playerId * (255 / GetLinkPlayerCount());
        sSpinTrade->platformSpriteIds[playerId] = spriteId;
    }
    spriteId = SpinTrade_AddBallSprite(120, 80);
    gSprites[spriteId].oam.objMode = 2;
    gSprites[spriteId].callback = SpriteCB_FollowNearestBall;
    gSprites[spriteId].data[0] = spriteId;
    sSpinTrade->maskSpriteId = spriteId;
    SetGpuReg(REG_OFFSET_WINOUT, 0x343B);
    SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJWIN_ON);
}

static void SpinTrade_InitWork(struct SpinTrade *work)
{
    int i;

    work->numButtonPresses = 0;
    work->inputTimer = 0;
    work->spinState = 0;
    work->initState = 0;
    work->wheelRotation = 0;
    work->angularVelocity = 0;
    work->targetVelocity = 0;
    for (i = 0; i < 5; i++)
        work->ballAnimFinished[i] = 0;
}

static void SpinTrade_ShowPlayerNames(void)
{
    int playerId, windowOffset;

    windowOffset = 0;
    if (GetLinkPlayerCount() == 4)
        windowOffset = 1;
    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        PutWindowTilemap(SPIN_TRADE_WIN_PLAYER1 + windowOffset + playerId);
        CopyWindowToVram(SPIN_TRADE_WIN_PLAYER1 + windowOffset + playerId, 2);
    }
    CopyWindowToVram(SPIN_TRADE_WIN_PLAYER2, 1);
}

static int SpinTrade_InitSequence(void)
{
    switch (sSpinTrade->initState)
    {
    case 0:
        ResetSpriteData();
        FreeAllSpritePalettes();
        ResetTasks();
        SetVBlankCallback(VBlankCB_SpinTrade);
        break;
    case 1:
        SpinTrade_InitBgsAndWindows();
        break;
    case 2:
        SpinTrade_WritePlayerNames();
        break;
    case 3:
        DynamicPlaceholderTextUtil_Reset();
        ConvertIntToDecimalStringN(sSpinTrade->playerCountText, GetLinkPlayerCount(),
                                   STR_CONV_MODE_LEFT_ALIGN, 1);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(0, sSpinTrade->playerCountText);
        LoadWirelessStatusIndicatorSpriteGfx();
        CreateWirelessStatusIndicatorSprite(0, 0);
        sSpinTrade->initState = 0;
        return 1;
    }
    sSpinTrade->initState++;
    return 0;
}

void CB2_StartSpinTrade(void)
{
    switch (gMain.state)
    {
    case 0:
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        sSpinTrade = AllocZeroed(sizeof(struct SpinTrade));
        SpinTrade_InitWork(sSpinTrade);
        gMain.state++;
        break;
    case 1:
        if (SpinTrade_InitSequence() == 1)
        {
            SpinTrade_ShowPlayerNames();
            gMain.state++;
        }
        break;
    case 2:
        sSpinTrade->initState = 0;
        CreateTask(SpinTrade_Task_Intro, 5);
#if REVISION < 0xA
        CreateTask(SpinTrade_DebugPrint, 6);
#endif
        SetMainCallback2(CB2_SpinTradeMain);
        break;
    }
    RunTasks();
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

// The five Pokemon windows use palettes 8 through 12 and windows 7 through 11.
#define SPIN_TRADE_POKE_PAL 8

// Object palette slot that holds the picture of a Pokemon of this screen.
#define SPIN_TRADE_MON_PAL 7

// Turn commands that the wheel accepts from the players.
#define SPIN_TRADE_INPUT_A     0x1111
#define SPIN_TRADE_INPUT_B     0x5555
#define SPIN_TRADE_INPUT_RIGHT 0x6666

// Kinds of text the message printer of this screen can write.
enum
{
    SPIN_TRADE_TEXT_NAME,
    SPIN_TRADE_TEXT_MESSAGE,
};

// Wait value that makes the message printer put the whole text at once.
#define SPIN_TRADE_PRINT_INSTANT 0

// Colors of the text of this screen, as indices into its background palette.
#define SPIN_TRADE_COL_TRANSPARENT 0
#define SPIN_TRADE_COL_WHITE       1
#define SPIN_TRADE_COL_BLACK       2
#define SPIN_TRADE_COL_SHADOW      3

// Kind of the Pokemon list the Union Room sends the players to.
#define SPIN_TRADE_PARTY_MENU_TYPE 10

// Loads the front picture of the Pokemon the player picked in the party menu
// into the window of that player (Japanese 0x150494).
static void SpinTrade_SetPokemonGraphic(u8 taskId)
{
    s16 *taskData;
    int partyIdx, multiplayerId;

    taskData = gTasks[taskId].data;
    partyIdx = GetCursorSelectionMonId();
    multiplayerId = GetMultiplayerId();

    switch (taskData[0])
    {
    case 0:
        sSpinTrade->monPicData[0] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_SPECIES);
        sSpinTrade->monPicData[1] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_OT_ID);
        sSpinTrade->monPicData[2] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_PERSONALITY);
        taskData[0]++;
        break;
    case 1:
        LoadMonPicInWindow(sSpinTrade->monPicData[0], sSpinTrade->monPicData[1], sSpinTrade->monPicData[2],
                           TRUE, SPIN_TRADE_POKE_PAL + multiplayerId, SPIN_TRADE_WIN_POKE0 + multiplayerId);
        taskData[0]++;
        break;
    case 2:
        PutWindowTilemap(SPIN_TRADE_WIN_POKE0 + multiplayerId);
        CopyWindowToVram(SPIN_TRADE_WIN_POKE0 + multiplayerId, 2);
        CopyWindowToVram(SPIN_TRADE_WIN_POKE0, 1);
        DestroyTask(taskId);
        break;
    }
}

// Does the same for every other player of the link, one window at a time
// (Japanese 0x150568).
static void SpinTrade_ShowSelectedMonGraphic(u8 taskId)
{
    s16 *taskData;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        if (taskData[1] == GetMultiplayerId())
        {
            taskData[0] = 2;
        }
        else
        {
            sSpinTrade->monPicData[0] = GetMonData(&gEnemyParty[taskData[1]], MON_DATA_SPECIES);
            sSpinTrade->monPicData[1] = GetMonData(&gEnemyParty[taskData[1]], MON_DATA_OT_ID);
            sSpinTrade->monPicData[2] = GetMonData(&gEnemyParty[taskData[1]], MON_DATA_PERSONALITY);
            taskData[0]++;
        }
        break;
    case 1:
        LoadMonPicInWindow(sSpinTrade->monPicData[0], sSpinTrade->monPicData[1], sSpinTrade->monPicData[2],
                           TRUE, SPIN_TRADE_POKE_PAL + taskData[1], SPIN_TRADE_WIN_POKE0 + taskData[1]);
        taskData[0]++;
        break;
    case 2:
        PutWindowTilemap(SPIN_TRADE_WIN_POKE0 + taskData[1]);
        CopyWindowToVram(SPIN_TRADE_WIN_POKE0 + taskData[1], 2);
        if (taskData[1] == GetLinkPlayerCount() - 1)
        {
            CopyWindowToVram(SPIN_TRADE_WIN_POKE0, 1);
            DestroyTask(taskId);
        }
        else
        {
            taskData[0] = 0;
            taskData[1]++;
        }
        break;
    }
}

// Puts the Pokemon the player picked into the small ball that is thrown into
// the wheel for the demonstration at the start of the screen (Japanese 0x150674).
static int SpinTrade_InitMonInBallDemo(void)
{
    int partyIdx;

    switch (sSpinTrade->initState)
    {
    case 0:
        ResetAllPicSprites();
        partyIdx = GetCursorSelectionMonId();
        sSpinTrade->monPicData[0] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_SPECIES);
        sSpinTrade->monPicData[1] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_OT_ID);
        sSpinTrade->monPicData[2] = GetMonData(&gPlayerParty[partyIdx], MON_DATA_PERSONALITY);
        sSpinTrade->monSpriteId = CreateMonPicSprite_HandleDeoxys(sSpinTrade->monPicData[0],
            sSpinTrade->monPicData[1], sSpinTrade->monPicData[2], TRUE, 240, 70,
            SPIN_TRADE_MON_PAL, TAG_NONE);
        sSpinTrade->initState++;
        break;
    case 1:
        sSpinTrade->playerBallSpriteId = CreateSprite(&sSpinTradeBallSmallTemplate, 0, 70, 10);
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 32, 20);
        CopyBgTilemapBufferToVram(0);
        sSpinTrade->initState = 0;
        return 1;
    }
    return 0;
}

// Takes the ball of every player of the link off the wheel again and puts the
// Pokemon that comes out of it into the middle of the screen (Japanese 0x150740).
static int SpinTrade_InitMonOutBallDemo(int partnerId)
{
    int playerId;

    switch (sSpinTrade->initState)
    {
    case 0:
        HideBg(1);
        HideBg(2);
        HideBg(3);
        for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
        {
            gSprites[sSpinTrade->ballSpriteIds[playerId]].invisible = TRUE;
            gSprites[sSpinTrade->platformSpriteIds[playerId]].invisible = TRUE;
        }
        DigitObjUtil_DeletePrinter(0);
        ResetAllPicSprites();
        sSpinTrade->initState++;
        break;
    case 1:
        sSpinTrade->monPicData[0] = GetMonData(&gEnemyParty[partnerId], MON_DATA_SPECIES);
        sSpinTrade->monPicData[1] = GetMonData(&gEnemyParty[partnerId], MON_DATA_OT_ID);
        sSpinTrade->monPicData[2] = GetMonData(&gEnemyParty[partnerId], MON_DATA_PERSONALITY);
        sSpinTrade->initState++;
        break;
    case 2:
        sSpinTrade->monSpriteId = CreateMonPicSprite_HandleDeoxys(sSpinTrade->monPicData[0],
            sSpinTrade->monPicData[1], sSpinTrade->monPicData[2], TRUE, 120, 70,
            SPIN_TRADE_MON_PAL, TAG_NONE);
        gSprites[sSpinTrade->monSpriteId].invisible = TRUE;
        sSpinTrade->playerBallSpriteId = CreateSprite(&sSpinTradeBallSmallTemplate, 120, 120, 10);
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 32, 32);
        sSpinTrade->initState++;
        break;
    case 3:
        sSpinTrade->initState = 0;
        return 1;
    }
    return 0;
}

// Puts the screen back into the state it is left in when the player returns
// to the Union Room, so that the trade may be started again (Japanese 0x150894).
void CB2_ReturnToSpinTrade(void)
{
    switch (gMain.state)
    {
    case 0:
        SpinTrade_InitWork(sSpinTrade);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        gMain.state++;
        sSpinTrade->initState = 0;
        break;
    case 1:
        if (SpinTrade_InitSequence() == 1)
        {
            SetGpuReg(REG_OFFSET_DISPCNT, 0);
            gMain.state++;
        }
        break;
    case 2:
        SpinTrade_SetupBalls();
        gMain.state++;
        break;
    case 3:
        SpinTrade_SetupSmokes();
        gMain.state++;
        break;
    case 4:
        if (GetCursorSelectionMonId() >= 6)
        {
            CreateTask(SpinTrade_Task_FinishSelection, 5);
            CreateTask(SpinTrade_Task_RotateBalls, 5);
            CreateTask(SpinTrade_Task_UpdateWheelPalette, 5);
            gMain.state++;
        }
        else
        {
            CreateTask(SpinTrade_Task_ShowSelectedMon, 5);
            gMain.state++;
        }
        break;
    case 5:
        SetMainCallback2(CB2_SpinTradeMain);
        break;
    }
    RunTasks();
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

// Stops the wheel when it has been turned far enough and tells the other
// players about the position it stopped at (Japanese 0x150990).
static void SpinTrade_Task_StopWheel(u8 taskId)
{
    u16 packet[6];
    int sector, playerId;

    memset(packet, 0, 12);
    switch (gTasks[taskId].data[0])
    {
    case 0:
        sSpinTrade->angularVelocity = 100;
        sector = (sSpinTrade->wheelRotation >> 8) & 0xFF;
        sector = sector / (256 / GetLinkPlayerCount());
        gTasks[taskId].data[1] = (sector + 1) % GetLinkPlayerCount();
        gTasks[taskId].data[0]++;
        break;
    case 1:
        sector = (sSpinTrade->wheelRotation >> 8) & 0xFF;
        sector = sector / (256 / GetLinkPlayerCount());
        if (sector == gTasks[taskId].data[1])
        {
            sSpinTrade->angularVelocity = 0;
            sSpinTrade->targetVelocity = 0;
            gTasks[taskId].data[0]++;
        }
        break;
    case 2:
        for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
            gSprites[sSpinTrade->ballSpriteIds[playerId]].y--;
        if (gSprites[sSpinTrade->ballSpriteIds[0]].y < 20)
            gTasks[taskId].data[0]++;
        break;
    case 3:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
        gTasks[taskId].data[0]++;
        break;
    case 4:
        if (UpdatePaletteFade() == 0)
        {
            DestroyTask(sSpinTrade->inputTaskId);
            CreateTask(SpinTrade_Task_ReceiveMon, 5);
        }
        break;
    }
    if (GetMultiplayerId() == 0)
    {
        packet[1] = sSpinTrade->wheelRotation;
        packet[2] = sSpinTrade->angularVelocity;
        packet[2] = sSpinTrade->spinState;
        Rfu_SendPacket(packet);
    }
}

// Reads the turn commands of the player and broadcasts them, and hands the
// task over to the routine that stops the wheel (Japanese 0x150B6C).
static void SpinTrade_Task_SendInput(u8 taskId)
{
    u16 packet[6];

    memset(packet, 0, 12);

    if (gMain.newKeys & A_BUTTON)
        packet[0] = SPIN_TRADE_INPUT_A;
    if (gMain.newKeys & B_BUTTON)
        packet[0] = SPIN_TRADE_INPUT_B;
    else if (gMain.heldKeys & DPAD_RIGHT)
        packet[0] = SPIN_TRADE_INPUT_RIGHT;

    if (GetMultiplayerId() == 0)
    {
        if (sSpinTrade->angularVelocity < 0x10 && sSpinTrade->spinState == 1)
            sSpinTrade->spinState = 2;
        packet[1] = sSpinTrade->wheelRotation;
        packet[2] = sSpinTrade->angularVelocity;
        packet[3] = sSpinTrade->spinState;
        Rfu_SendPacket(packet);
    }
    else if (packet[0] != 0)
    {
        Rfu_SendPacket(packet);
    }

    if (sSpinTrade->spinState == 2)
        gTasks[taskId].func = SpinTrade_Task_StopWheel;
}

// Main callback of the screen: runs everything the spin trade needs per frame
// (Japanese 0x150C3C).
void CB2_SpinTradeMain(void)
{
    if (sSpinTrade->showSpeed)
        DigitObjUtil_PrintNumOn(0, sSpinTrade->angularVelocity);
    RunTasks();
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

// Prints a message of the screen and is done with it once its text printer has
// run dry (Japanese 0x150C70).
static int SpinTrade_PrintMessageAndWait(s16 *state, const u8 *str, int speed)
{
    switch (*state)
    {
    case 0:
        DrawTextBorderOuter(SPIN_TRADE_WIN_MESSAGE, 1, 224);
        SpinTrade_PrintMessage(SPIN_TRADE_WIN_MESSAGE, str, 1, 1, speed, SPIN_TRADE_TEXT_MESSAGE);
        PutWindowTilemap(SPIN_TRADE_WIN_MESSAGE);
        CopyWindowToVram(SPIN_TRADE_WIN_MESSAGE, 3);
        (*state)++;
        break;
    case 1:
        if (IsTextPrinterActive(SPIN_TRADE_WIN_MESSAGE) == 0)
        {
            *state = 0;
            return 1;
        }
        break;
    }
    return 0;
}

// Prepares the object that shows the turn speed of the wheel (Japanese 0x150CD8).
static void SpinTrade_InitNumObj(void)
{
    sSpinTrade->showSpeed = 1;
    DigitObjUtil_Init(1);
    DigitObjUtil_CreatePrinter(0, 0, &sSpeedDigitsTemplate);
}

// Shows the greeting of the screen and hands the players over to the board
// where they pick the Pokemon they want to trade (Japanese 0x150D00).
static void SpinTrade_Task_Intro(u8 taskId)
{
    switch (gTasks[taskId].data[0])
    {
    case 0:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        SpinTrade_InitNumObj();
        gTasks[taskId].data[0]++;
        break;
    case 1:
        if (UpdatePaletteFade() == 0)
            gTasks[taskId].data[0]++;
        break;
    case 2:
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_SpinTradeGreeting);
        if (SpinTrade_PrintMessageAndWait(&gTasks[taskId].data[1], gStringVar4, GetTextSpeedSetting()))
            gTasks[taskId].data[0]++;
        break;
    case 3:
        if (SpinTrade_PrintMessageAndWait(&gTasks[taskId].data[1], sText_SpinTradeInstructions, GetTextSpeedSetting()))
        {
            BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
            gTasks[taskId].data[0]++;
        }
        break;
    case 4:
        if (UpdatePaletteFade() == 0)
        {
            gMain.savedCallback = CB2_ReturnToSpinTrade;
            gLinkPlayers[GetMultiplayerId() ^ 1].version = 0x4003;
            ChooseMonForTradingBoard(SPIN_TRADE_PARTY_MENU_TYPE, CB2_ReturnToSpinTrade);
            SpinTrade_FreeBgsAndWindows();
            DestroyTask(taskId);
        }
        break;
    }
}

// Writes the name of every player of the link into the name windows above the
// wheel (Japanese 0x150E80).
static void SpinTrade_WritePlayerNames(void)
{
    int playerId, y, playerCount, firstWindowOffset;

    playerCount = GetLinkPlayerCount();
    firstWindowOffset = 0;
    if (playerCount == 4)
        firstWindowOffset = 1;
    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        y = 1;
        if (sSpinTradeWindowTemplates[SPIN_TRADE_WIN_PLAYER1 + firstWindowOffset + playerId].height == 3)
            y = 5;
        SpinTrade_PrintMessage(SPIN_TRADE_WIN_PLAYER1 + firstWindowOffset + playerId, gLinkPlayers[playerId].name, 1, y,
                               SPIN_TRADE_PRINT_INSTANT, SPIN_TRADE_TEXT_NAME);
    }
}

// Clears a window and prints a name or a message into it (Japanese 0x150EEC).
static void SpinTrade_PrintMessage(u8 windowId, const u8 *str, u8 left, u8 top, int speed, int textType)
{
    int letterSpacing, lineSpacing;

    letterSpacing = 1;
    lineSpacing = 1;

    switch (textType)
    {
    case SPIN_TRADE_TEXT_NAME:
        sSpinTrade->textColors[0] = SPIN_TRADE_COL_TRANSPARENT;
        sSpinTrade->textColors[1] = SPIN_TRADE_COL_WHITE;
        sSpinTrade->textColors[2] = SPIN_TRADE_COL_SHADOW;
        break;
    case SPIN_TRADE_TEXT_MESSAGE:
        sSpinTrade->textColors[0] = SPIN_TRADE_COL_WHITE;
        sSpinTrade->textColors[1] = SPIN_TRADE_COL_BLACK;
        sSpinTrade->textColors[2] = SPIN_TRADE_COL_SHADOW;
        break;
    }

    FillWindowPixelBuffer(windowId, sSpinTrade->textColors[0] | (sSpinTrade->textColors[0] << 4));
    AddTextPrinterParameterized4(windowId, FONT_NORMAL_COPY_2, left, top, letterSpacing, lineSpacing,
                                 sSpinTrade->textColors, speed, str);
}

// Loads the graphics of the monster balls and of their platforms (Japanese 0x150F94).
static void SpinTrade_SetupBalls(void)
{
    int i;

    LoadSpritePalette(&sSpinTradeBallPalette);
    for (i = 0; i < GetLinkPlayerCount(); i++)
        LoadSpritePalette(&sSpinTradePlatformPalettes[i]);
    LoadCompressedSpriteSheet(&sSpinTradeBallSheet0);
    LoadCompressedSpriteSheet(&sSpinTradeBallSheet1);
    LoadCompressedSpriteSheet(&sSpinTradeBallSheet2);
    LoadCompressedSpriteSheet(&sSpinTradePlatformSheet);
    LoadCompressedSpriteSheet(&sSpinTradeBallSmallSheet);
}

// Loads the graphics of the smoke that the balls leave behind (Japanese 0x150FFC).
static void SpinTrade_SetupSmokes(void)
{
    LoadSpritePalette(&sSpinTradeSmokePal);
    LoadCompressedSpriteSheet(&sSpinTradeSmokeBigSheet);
    LoadCompressedSpriteSheet(&sSpinTradeSmokeSmallSheet);
}

// Creates a monster ball that rides on the wheel (Japanese 0x151020).
static int SpinTrade_AddBallSprite(u8 ballX, u8 ballY)
{
    int spriteId;

    spriteId = CreateSprite(&sSpinTradeBallTemplate, ballX, ballY, 10);
    gSprites[spriteId].data[0] = spriteId;
    return spriteId;
}

// Creates the platform that carries the ball of a player (Japanese 0x151054).
static int SpinTrade_AddPlatformSprite(u8 centerX, u8 centerY, int playerId)
{
    int spriteId;

    spriteId = CreateSprite(&sSpinTradePlatformTemplate[playerId], centerX, centerY + 24, 12);
    gSprites[spriteId].data[0] = spriteId;
    return spriteId;
}

// Moves a monster ball along the path of the wheel and squeezes it while it
// travels (Japanese 0x15109C).
static void SpriteCB_SpinTradeBall(struct Sprite *sprite)
{
    int offsetX, offsetY, animationIndex;

    offsetX = Cos(sprite->data[3], SPIN_TRADE_RADIUS_X);
    offsetY = Sin(sprite->data[3], SPIN_TRADE_RADIUS_Y);
    sprite->x2 = offsetX;
    sprite->y2 = offsetY;

    sprite->data[1] = SPIN_TRADE_SCALE_BACK - SPIN_TRADE_SCALE_STEP * (offsetY + SPIN_TRADE_RADIUS_Y);
    sprite->subpriority = sprite->data[1];

    animationIndex = sBallAnimByAngle[((sprite->data[3] + 8) / (256 / 16)) & 15];
    if (sprite->data[4] != animationIndex)
    {
        sprite->data[4] = animationIndex;
        StartSpriteAnim(sprite, animationIndex);
    }

    SetSpriteRotScale(sprite->data[0], sprite->data[1], sprite->data[1], 0);
}

// Returns the player whose ball is closest to the top of the wheel (Japanese 0x151120).
static int SpinTrade_FindNearestBall(int angleOffset)
{
    int playerId, angle;

    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        angle = (gSprites[sSpinTrade->ballSpriteIds[playerId]].data[3] + angleOffset) & 0xFF;
        if (angle > (0x40 - 0x20) && angle < (0x40 + 0x20))
            return playerId;
    }
    return -1;
}

// Keeps the window mask on top of the monster ball that is closest to the top
// of the wheel and fades the ball out with it (Japanese 0x151174).
static void SpriteCB_FollowNearestBall(struct Sprite *sprite)
{
    int ballId, blendCoeff, angleDiff;
    struct Sprite *ballSprite;

    blendCoeff = 0;
    ballId = SpinTrade_FindNearestBall(0);

    if (ballId == -1)
    {
        sprite->invisible = TRUE;
    }
    else
    {
        ballSprite = &gSprites[sSpinTrade->ballSpriteIds[ballId]];
        sprite->x = ballSprite->x;
        sprite->y = ballSprite->y;
        sprite->x2 = ballSprite->x2;
        sprite->y2 = ballSprite->y2;
        sprite->centerToCornerVecX = ballSprite->centerToCornerVecX;
        sprite->centerToCornerVecY = ballSprite->centerToCornerVecY;
        sprite->data[1] = ballSprite->data[1];
        sprite->invisible = FALSE;

        if (sSpinTrade->spinState == 2)
        {
            blendCoeff = Sin(sprite->data[5], 16);
            BlendPalettes((ballId + SPIN_TRADE_POKE_PAL) * 16, blendCoeff, 0xFFFF);
            sprite->data[5] += 20;
            sprite->data[5] &= 0xFF;
        }
        if ((angleDiff = abs(gSprites[sSpinTrade->ballSpriteIds[ballId]].data[3] - 64)) > 16)
            blendCoeff = (angleDiff - 16) / 2 + 8;
        else
            blendCoeff = 8;
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(blendCoeff, 4));
        SpinTrade_ScrollBgToMon(ballId, ballSprite->x + ballSprite->x2 + sprite->centerToCornerVecX,
                                  ballSprite->y + ballSprite->y2 + ballSprite->centerToCornerVecY);
    }
    SetSpriteRotScale(sprite->data[0], sprite->data[1], sprite->data[1], 0);
}

// Moves the platform of a monster ball along the path of the wheel (Japanese 0x1512C0).
static void SpriteCB_SpinTradePlatform(struct Sprite *sprite)
{
    int offsetX, offsetY, cursorY;

    offsetX = Cos(sprite->data[3], SPIN_TRADE_RADIUS_X);
    offsetY = Sin(sprite->data[3], SPIN_TRADE_RADIUS_Y);
    cursorY = (SPIN_TRADE_PLATFORM_HEIGHT * ((SPIN_TRADE_RADIUS_Y * 2) - (offsetY + SPIN_TRADE_RADIUS_Y)))
        / (SPIN_TRADE_RADIUS_Y * 2);
    sprite->x2 = offsetX;
    sprite->data[1] = SPIN_TRADE_SCALE_BACK - SPIN_TRADE_SCALE_STEP * (offsetY + SPIN_TRADE_RADIUS_Y);
    sprite->y2 = offsetY - cursorY;
    sprite->subpriority = sprite->data[1] + 1;
    SetSpriteRotScale(sprite->data[0], sprite->data[1], sprite->data[1], 0);
}

// Tells whether the wireless transport has handed every command of the last
// exchange over to the players (Japanese 0x15132C).
static int SpinTrade_WaitForRecvCommands(void)
{
    int playerId;

    if (++sSpinTrade->recvWaitTimer > 60)
    {
        for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
        {
            if (gRecvCmds[playerId][1] != 0)
                break;
        }
        if (playerId == GetLinkPlayerCount())
        {
            ClearRecvCommands();
            sSpinTrade->recvWaitTimer = 0;
            return 0;
        }
        else
        {
            return 1;
        }
    }
    return 1;
}

// Lets the turn speed of the wheel approach the speed the player asked for
// (Japanese 0x151394).
static void SpinTrade_UpdateSpinSpeed(struct SpinTrade *work)
{
    if (work->angularVelocity != work->targetVelocity)
    {
        if (work->targetVelocity < work->angularVelocity)
            work->angularVelocity -= 1;
        else
            work->angularVelocity += 1;
    }
}

// Turns the wheel of the player that started the trade and shares the angle
// it reached with the other players (Japanese 0x1513B0).
static void SpinTrade_Task_RotateBalls(u8 taskId)
{
    int index, ballAngle;

    if (GetMultiplayerId() == 0)
    {
        for (index = 0; index < GetLinkPlayerCount(); index++)
        {
            if (gRecvCmds[index][1] == SPIN_TRADE_INPUT_A)
                sSpinTrade->numButtonPresses++;
        }
        if (++sSpinTrade->inputTimer == 30)
        {
            if (sSpinTrade->spinState == 0)
            {
                if (sSpinTrade->angularVelocity <= SPIN_TRADE_MAX_SPEED)
                    sSpinTrade->targetVelocity += sSpinTrade->numButtonPresses * SPIN_TRADE_SPEED_STEP;
                else if (sSpinTrade->targetVelocity > SPIN_TRADE_MAX_SPEED)
                    sSpinTrade->spinState = 1;
            }
            else if (sSpinTrade->spinState == 1)
            {
                sSpinTrade->targetVelocity -= SPIN_TRADE_SPEED_STEP;
                sSpinTrade->targetVelocity += (sSpinTrade->angularVelocity * sSpinTrade->numButtonPresses) / 100;
            }
            sSpinTrade->inputTimer = 0;
            sSpinTrade->numButtonPresses = 0;
        }

        for (index = 0; index < 5; index++)
            SpinTrade_UpdateSpinSpeed(sSpinTrade);

        if (SpinTrade_WaitForRecvCommands())
            sSpinTrade->wheelRotation += sSpinTrade->angularVelocity;
    }

    if (GetMultiplayerId() != 0)
    {
        if ((gRecvCmds[0][0] & 0xFF00) == SPIN_TRADE_RFU_COMMAND)
        {
            sSpinTrade->wheelRotation = gRecvCmds[0][2];
            sSpinTrade->angularVelocity = gRecvCmds[0][3];
            sSpinTrade->spinState = gRecvCmds[0][4];
        }
    }

    for (index = 0; index < GetLinkPlayerCount(); index++)
    {
        ballAngle = (sSpinTrade->wheelRotation / 256) + gSprites[sSpinTrade->ballSpriteIds[index]].data[2];
        gSprites[sSpinTrade->ballSpriteIds[index]].data[3] = ballAngle & 0xFF;
        gSprites[sSpinTrade->platformSpriteIds[index]].data[3] = gSprites[sSpinTrade->ballSpriteIds[index]].data[3];
    }
}

// Shows the table of the wheel turning by loading the palette of the angle it
// has reached (Japanese 0x15151C).
static void SpinTrade_Task_UpdateWheelPalette(u8 taskId)
{
    int paletteIndex;

    paletteIndex = (sSpinTrade->wheelRotation & 0xFFFF) / (65536 / 6);
    if (gTasks[taskId].data[1] != paletteIndex)
    {
        LoadPalette(&sSpinTradePalette[((10 + paletteIndex) * 16) + 1], SPIN_TRADE_TABLE_PAL_OFFSET,
                    SPIN_TRADE_TABLE_PAL_SIZE);
        gTasks[taskId].data[1] = paletteIndex;
    }
}

// Scrolls the table of the wheel so that it follows the ball of a player
// (Japanese 0x151570).
static void SpinTrade_ScrollBgToMon(u16 monIndex, u16 spriteX, u16 spriteY)
{
    u16 bgXOffset, bgYOffset;

    bgXOffset = (0xFFFF - spriteX) + sMonWindowCoords[monIndex][0] * 8;
    bgYOffset = (0xFFFF - spriteY) + sMonWindowCoords[monIndex][1] * 8;

    SetGpuReg(REG_OFFSET_BG2HOFS, bgXOffset);
    SetGpuReg(REG_OFFSET_BG2VOFS, bgYOffset);
}

// Closing sequences of the screen: the demonstration of the Pokemon that is
// put into a ball, the smoke it leaves behind, the exchange of the picked
// Pokemon and the return to the Union Room.

// Countdown the players see before the wheel starts to turn (Japanese 0x08147BB0,
// 0x08147BFC and 0x08147C30).
u8 CreateStaticCountdownTask(u8 funcSetId, u8 taskPriority);
bool32 StartStaticCountdown(void);
bool8 IsStaticCountdownRunning(void);

// Task of the save screen the player is sent to before the screen closes
// (Japanese 0x080DB61C).
void Task_LinkFullSave(u8 taskId);

// Demonstrates how the Pokemon the player picked is put into its ball and
// thrown into the wheel (Japanese 0x1515C0).
static void SpinTrade_Task_ShowSelectedMon(u8 taskId)
{
    s16 *taskData;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        if (SpinTrade_InitMonInBallDemo() == 1)
            taskData[0]++;
        break;
    case 1:
#if REVISION < 0xA
        CreateTask(SpinTrade_DebugPrint, 6);
#endif
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
        ShowBg(0);
        taskData[0]++;
        break;
    case 2:
        if (UpdatePaletteFade() == 0)
            taskData[0]++;
        break;
    case 3: // Shows the name of the Pokemon on the ball
        if (SpinTrade_PrintMessageAndWait(&taskData[1], sText_EnterPokeBall, SPIN_TRADE_PRINT_INSTANT))
        {
            GetMonData(&gPlayerParty[GetCursorSelectionMonId()], MON_DATA_NICKNAME, gStringVar2);
            DynamicPlaceholderTextUtil_SetPlaceholderPtr(1, gStringVar2);
            taskData[0] = 10;
        }
        break;
    case 10: // Makes the Pokemon and its ball meet in the middle of the wheel
        gSprites[sSpinTrade->monSpriteId].x -= 2;
        gSprites[sSpinTrade->playerBallSpriteId].x += 2;
        if (gSprites[sSpinTrade->monSpriteId].x < 120 && gSprites[sSpinTrade->playerBallSpriteId].x > 120)
        {
            DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_ByeByeMon);
            taskData[0] = 20;
        }
        break;
    case 20:
        taskData[0] = 21;
        break;
    case 21:
        CreateTask(SpinTrade_Task_HideMonInSmoke, 5);
        gSprites[sSpinTrade->monSpriteId].x = 120;
        taskData[0] = 22;
        break;
    case 22:
        if (FuncIsActiveTask(SpinTrade_Task_HideMonInSmoke) == FALSE)
            taskData[0] = 30;
        break;
    case 30: // Bows out
        if (SpinTrade_PrintMessageAndWait(&taskData[1], gStringVar4, SPIN_TRADE_PRINT_INSTANT))
            taskData[0] = 31;
        break;
    case 31:
        if (++taskData[2] > 60)
        {
            HideBg(0);
            taskData[0] = 40;
        }
        break;
    case 40: // Drops the ball into the wheel
        gSprites[sSpinTrade->playerBallSpriteId].y++;
        sSpinTrade->windowAnimData[2]++;
        SpinTrade_ScrollBgToMon(sSpinTrade->windowAnimData[0], sSpinTrade->windowAnimData[1],
                                  sSpinTrade->windowAnimData[2]);
        if (gSprites[sSpinTrade->playerBallSpriteId].y > 100)
        {
            BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
            taskData[0] = 41;
        }
        break;
    case 41:
        gSprites[sSpinTrade->playerBallSpriteId].y++;
        sSpinTrade->windowAnimData[2]++;
        SpinTrade_ScrollBgToMon(sSpinTrade->windowAnimData[0], sSpinTrade->windowAnimData[1],
                                  sSpinTrade->windowAnimData[2]);
        if (UpdatePaletteFade() == 0)
        {
            gTasks[taskId].func = SpinTrade_Task_StartRound;
            taskData[0] = 0;
            DestroySprite(&gSprites[sSpinTrade->playerBallSpriteId]);
            DestroySprite(&gSprites[sSpinTrade->monSpriteId]);
        }
        break;
    }
}

// Drops the ball of a player that has already picked a Pokemon into the wheel
// (Japanese 0x1518EC).
static void SpriteCB_DropSpinTradeBall(struct Sprite *sprite)
{
    sprite->y++;
    sprite->y &= 0xFF;
    if (sprite->y >= 92 && sprite->y <= 160)
    {
        sprite->y = 92;
        sSpinTrade->ballAnimFinished[sprite->data[5]] = 1;
        sprite->callback = SpriteCB_SpinTradeBall;
    }
}

// Replaces a puff of smoke with a bigger one (Japanese 0x151928).
static void SpriteCB_ExpandSmoke(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        CreateSprite(&sSpinTradeSmokeBigTemplate, sprite->x, sprite->y, 10);
        DestroySprite(sprite);
    }
}

// Scatters a puff of smoke that the bigger one leaves behind (Japanese 0x151958).
static void SpriteCB_ScatterSmoke(struct Sprite *sprite)
{
    if (sprite->data[0] > 6)
    {
        if ((sprite->data[0] - 6) % 2 == 0)
        {
            sprite->x2 += sprite->data[1];
            sprite->y2 += sprite->data[2];
        }
    }
    sprite->data[0]++;
    if (sprite->animEnded)
        DestroySprite(sprite);
}

// Creates one of the puffs of smoke that the bigger one leaves behind
// (Japanese 0x15199C).
static void SpinTrade_AddSmokeSmallSprite(int animationId, int originX, int originY, s16 xStep, s16 yStep)
{
    u8 spriteId;

    spriteId = CreateSprite(&sSpinTradeSmokeSmallTemplate, originX + 20 * xStep, originY + 20 * yStep, 10);
    StartSpriteAnim(&gSprites[spriteId], animationId);
    gSprites[spriteId].callback = SpriteCB_ScatterSmoke;
    gSprites[spriteId].data[1] = xStep;
    gSprites[spriteId].data[2] = yStep;
}

// Leaves four puffs of smoke behind when the big one is over (Japanese 0x151A24).
static void SpriteCB_SplitSmoke(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        SpinTrade_AddSmokeSmallSprite(1, sprite->x, sprite->y, -1, -1);
        SpinTrade_AddSmokeSmallSprite(2, sprite->x, sprite->y, 1, -1);
        SpinTrade_AddSmokeSmallSprite(3, sprite->x, sprite->y, -1, 1);
        SpinTrade_AddSmokeSmallSprite(4, sprite->x, sprite->y, 1, 1);
        DestroySprite(sprite);
    }
}

// Shows the puff of smoke the ball disappears in (Japanese 0x151A94).
static void SpinTrade_Task_HideMonInSmoke(u8 taskId)
{
    if (gTasks[taskId].data[0] == 0)
    {
        PlaySE(SE_BALL_OPEN);
        CreateSprite(&sSpinTradeSmokeSmallTemplate, 120, 75, 10);
    }

    if (gTasks[taskId].data[0] == 10)
        gSprites[sSpinTrade->monSpriteId].invisible = TRUE;

    if (gTasks[taskId].data[0] == 100)
        DestroyTask(taskId);

    gTasks[taskId].data[0]++;
}

// Shows the puff of smoke the Pokemon of a player leaves behind and takes the
// ball off the screen (Japanese 0x151B0C).
static void SpinTrade_Task_RemoveBallInSmoke(u8 taskId)
{
    if (gTasks[taskId].data[0] == 0)
    {
        PlaySE(SE_BALL_OPEN);
        CreateSprite(&sSpinTradeSmokeSmallTemplate, 120, 75, 10);
    }

    if (gTasks[taskId].data[0] == 10)
    {
        gSprites[sSpinTrade->monSpriteId].invisible = FALSE;
        gSprites[sSpinTrade->playerBallSpriteId].invisible = TRUE;
    }

    if (gTasks[taskId].data[0] == 50)
        DestroyTask(taskId);

    gTasks[taskId].data[0]++;
}

// Takes the balls of the players that are already done with the screen
// straight down to the wheel (Japanese 0x151B9C).
static void SpinTrade_PlaceReceivedBalls(int blockReceivedStatus)
{
    int playerId;

    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        if (blockReceivedStatus & 1)
        {
            gSprites[sSpinTrade->ballSpriteIds[playerId]].y = 92;
            sSpinTrade->ballAnimFinished[playerId] = 1;
        }
        blockReceivedStatus >>= 1;
    }
    sSpinTrade->receivedBlockMask = blockReceivedStatus;
}

// Starts the animation of the ball of every player that has just sent the
// Pokemon it picked (Japanese 0x151BF8).
static void SpinTrade_StartBallDropAnimations(int blockReceivedStatus)
{
    int playerId;

    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        if (blockReceivedStatus & 1)
        {
            if (SpinTrade_HasSelectedMon(playerId))
            {
                gSprites[sSpinTrade->ballSpriteIds[playerId]].callback = SpriteCB_DropSpinTradeBall;
                gSprites[sSpinTrade->ballSpriteIds[playerId]].data[5] = playerId;
            }
            else
            {
                sSpinTrade->ballAnimFinished[playerId] = 1;
            }
        }
        blockReceivedStatus >>= 1;
    }
}

// Tells whether the player of that slot has picked a Pokemon to exchange
// (Japanese 0x151C78).
static int SpinTrade_HasSelectedMon(u8 playerId)
{
    struct Pokemon *mon;

    mon = (struct Pokemon *)gBlockRecvBuffer[playerId];
    if (GetMonData(mon, MON_DATA_LEVEL) == 0xFF)
        return 0;
    return 1;
}

// Copies the Pokemon of every player into the parts of the party the trade
// uses, or tells that one of them cancelled (Japanese 0x151C9C).
static int SpinTrade_TryCopyPartnerMons(void)
{
    int playerId;

    for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
    {
        if (SpinTrade_HasSelectedMon(playerId) == 0)
        {
            return 0;
        }
        else
        {
            gEnemyParty[playerId] = *(struct Pokemon *)gBlockRecvBuffer[playerId];
        }
    }
    return 1;
}

// Stops the wheel and runs the exchange of the picked Pokemon
// (Japanese 0x151CE4).
static void SpinTrade_Task_StartRound(u8 taskId)
{
    int playerId, numBalls;
    s16 *taskData;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        CreateTask(SpinTrade_Task_RotateBalls, 5);
        CreateTask(SpinTrade_Task_UpdateWheelPalette, 5);
        SpinTrade_ShowPlayerNames();
        taskData[0]++;
        break;
    case 1:
        SpinTrade_CreateSprites();
        taskData[0]++;
        break;
    case 2:
        rbox_fill_rectangle(SPIN_TRADE_WIN_MESSAGE);
        CopyBgTilemapBufferToVram(0);
        taskData[0] = 100;
        break;
    case 100: // Shows the Pokemon the player picked on BG2
        CreateTask(SpinTrade_SetPokemonGraphic, 3);
        taskData[0] = 101;
        break;
    case 101: // Waits for the graphic
        if (FuncIsActiveTask(SpinTrade_SetPokemonGraphic) == FALSE)
            taskData[0] = 3;
        break;
    case 3:
        sSpinTrade->showSpeed = 1;
        DigitObjUtil_Init(1);
        DigitObjUtil_CreatePrinter(0, 0, &sSpeedDigitsTemplate);
        SpinTrade_PlaceReceivedBalls(GetBlockReceivedStatus());
        ShowBg(2);
        SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_EFFECT_BLEND | BLDCNT_TGT1_OBJ
                  | BLDCNT_TGT1_BG1 | BLDCNT_TGT1_BG3 | BLDCNT_TGT2_BG2);
        taskData[0]++;
        break;
    case 4:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        taskData[0]++;
        break;
    case 5:
        if (UpdatePaletteFade() == 0)
        {
            SendBlock(0, &gPlayerParty[GetCursorSelectionMonId()], sizeof(struct Pokemon));
            taskData[0]++;
        }
        break;
    case 6: // Waits for the Pokemon of the other players
        if (GetBlockReceivedStatus() != sSpinTrade->receivedBlockMask)
        {
            int receivedMask = GetBlockReceivedStatus() & ~sSpinTrade->receivedBlockMask;
            SpinTrade_StartBallDropAnimations(receivedMask);
            if (GetBlockReceivedStatus() == GetLinkPlayerCountAsBitFlags())
            {
                taskData[0]++;
                ResetBlockReceivedFlags();
            }
        }
        sSpinTrade->receivedBlockMask = GetBlockReceivedStatus();
        break;
    case 7:
        numBalls = 0;
        for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
            numBalls += sSpinTrade->ballAnimFinished[playerId];
        if (numBalls == GetLinkPlayerCount())
        {
            if (SpinTrade_TryCopyPartnerMons())
            {
                CreateTask(SpinTrade_ShowSelectedMonGraphic, 2);
                CreateStaticCountdownTask(0, 0);
                taskData[0]++;
            }
            else
            {
                gTasks[taskId].func = SpinTrade_Task_NextSelection;
                taskData[0] = 8;
            }
        }
        break;
    case 8: // Waits for the graphic of the picked Pokemon
        if (FuncIsActiveTask(SpinTrade_ShowSelectedMonGraphic) == FALSE)
            taskData[0]++;
        break;
    case 9:
        StartStaticCountdown();
        taskData[0]++;
        break;
    case 10:
        if (IsStaticCountdownRunning() == 0)
            taskData[0]++;
        break;
    case 11: // Hands the wheel over to the player
        sSpinTrade->inputTaskId = CreateTask(SpinTrade_Task_SendInput, 2);
        sSpinTrade->angularVelocity = SPIN_TRADE_SPEED_STEP;
        taskData[0]++;
        DestroyTask(taskId);
        break;
    }
}

// Asks the players whether they want to keep exchanging Pokemon
// (Japanese 0x1520D0).
static void SpinTrade_Task_FinishSelection(u8 taskId)
{
    s8 menuInput;
    s16 *taskData;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        SpinTrade_ShowPlayerNames();
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        taskData[0]++;
        break;
    case 1:
        if (UpdatePaletteFade() == 0)
            taskData[0]++;
        break;
    case 2: // Asks whether the exchange goes on
        if (SpinTrade_PrintMessageAndWait(&taskData[1], sText_ContinueSpinTrade, GetTextSpeedSetting()))
            taskData[0]++;
        break;
    case 3: // Asks the player
        CreateYesNoMenu(&sSpinTradeYesNoWindowTemplate, FONT_NORMAL_COPY_2, 2, 2,
                        1, 13, 0);
        taskData[0]++;
        /* fall through */
    case 4:
        menuInput = Menu_ProcessInputNoWrapClearOnChoose();
        switch (menuInput)
        {
        case 0:
            gTasks[taskId].func = SpinTrade_Task_Intro;
            taskData[0] = 1;
            taskData[1] = 0;
            break;
        case 1:
        case MENU_B_PRESSED:
            taskData[0] = 5;
            break;
        }
        break;
    case 5:
        if (SpinTrade_PrintMessageAndWait(&taskData[1], sText_SpinTradeOver, GetTextSpeedSetting()))
            taskData[0] = 100;
        break;
    case 100: // Tells the other players that this player is done
        memset(gBlockSendBuffer, 0xFF, sizeof(struct Pokemon));
        SendBlock(0, gBlockSendBuffer, sizeof(struct Pokemon));
        taskData[0]++;
        break;
    case 101:
        if (GetBlockReceivedStatus() == GetLinkPlayerCountAsBitFlags())
        {
            ResetBlockReceivedFlags();
            taskData[0]++;
        }
        break;
    case 102:
        SetCloseLinkCallback();
        taskData[0]++;
        break;
    case 103:
        if (gReceivedRemoteLinkPlayers == 0)
            SetMainCallback2(CB2_ReturnToField);
        break;
    }
}

// Shows the Pokemon that came out of the ball of every player and puts the
// one of this player into the party (Japanese 0x152278).
static void SpinTrade_Task_ReceiveMon(u8 taskId)
{
    s16 *taskData;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        taskData[3] = (SpinTrade_FindNearestBall(0) + GetMultiplayerId()) % GetLinkPlayerCount();
        taskData[0] = 100;
        sSpinTrade->selectionInfo[0] = sSpinTrade->wheelRotation / 256;
        sSpinTrade->selectionInfo[1] = (sSpinTrade->wheelRotation / 256)
            + (256 / GetLinkPlayerCount()) * GetMultiplayerId();
        sSpinTrade->selectionInfo[3] = taskData[3];
        sSpinTrade->selectionInfo[2] = taskData[3];
        break;
    case 100:
        if (SpinTrade_InitMonOutBallDemo(taskData[3]))
            taskData[0] = 1;
        break;
    case 1:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        gSprites[sSpinTrade->playerBallSpriteId].y = 120;
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
        ShowBg(0);
        taskData[0]++;
        break;
    case 2:
        gSprites[sSpinTrade->playerBallSpriteId].y--;
        if (gSprites[sSpinTrade->playerBallSpriteId].y == 70)
        {
            CreateTask(SpinTrade_Task_RemoveBallInSmoke, 5);
            taskData[0] = 21;
        }
        break;
    case 21:
        if (FuncIsActiveTask(SpinTrade_Task_RemoveBallInSmoke) == FALSE)
            taskData[0] = 3;
        break;
    case 3: // Shows the name of the Pokemon that was received
        GetMonData(&gEnemyParty[taskData[3]], MON_DATA_NICKNAME, gStringVar1);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(2, gLinkPlayers[taskData[3]].name);
        DynamicPlaceholderTextUtil_SetPlaceholderPtr(3, gStringVar1);
        DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_MonArrived);
        PlayFanfare(MUS_EVOLVED);
        taskData[0]++;
        break;
    case 4: // Shows the Pokemon that arrived
        if (SpinTrade_PrintMessageAndWait(&taskData[1], gStringVar4, SPIN_TRADE_PRINT_INSTANT))
            taskData[0]++;
        break;
    case 5:
        if (IsFanfareTaskInactive())
        {
            DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_TakeCareOfMon);
            taskData[0]++;
        }
        break;
    case 6: // Wishes the player well with the Pokemon
        if (SpinTrade_PrintMessageAndWait(&taskData[1], gStringVar4, SPIN_TRADE_PRINT_INSTANT))
        {
            gPlayerParty[GetCursorSelectionMonId()] = gEnemyParty[taskData[3]];
            taskData[0]++;
        }
        break;
    case 7:
        if (++taskData[2] > 120)
            taskData[0]++;
        break;
    case 8: // Saves the game
        if (SpinTrade_PrintMessageAndWait(&taskData[1], gText_SavingDontTurnOffPower2, SPIN_TRADE_PRINT_INSTANT))
        {
            CreateTask(Task_LinkFullSave, 0);
            taskData[0]++;
        }
        break;
    case 9: // Waits for the save
        if (FuncIsActiveTask(Task_LinkFullSave) == FALSE)
        {
            BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
            taskData[0]++;
        }
        break;
    case 10: // Asks whether the screen is left
        if (UpdatePaletteFade() == 0)
        {
            taskData[0] = 0;
            gTasks[taskId].func = SpinTrade_Task_NextSelection;
            DestroySprite(&gSprites[sSpinTrade->monSpriteId]);
        }
        break;
    }
}

// Asks the players whether they want to leave the screen or exchange Pokemon
// once more (Japanese 0x1526EC).
static void SpinTrade_Task_NextSelection(u8 taskId)
{
    s16 *taskData;
    int playerId;
    s8 menuInput;

    taskData = gTasks[taskId].data;

    switch (taskData[0])
    {
    case 0:
        taskData[0]++;
        break;
    case 1:
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        taskData[0]++;
        break;
    case 2: // Takes the platforms off the screen
        for (playerId = 0; playerId < GetLinkPlayerCount(); playerId++)
            gSprites[sSpinTrade->platformSpriteIds[playerId]].invisible = FALSE;
        rbox_fill_rectangle(SPIN_TRADE_WIN_MESSAGE);
        SpinTrade_ShowPlayerNames();
        taskData[0]++;
        break;
    case 3:
        BeginNormalPaletteFade(0xFFFFFFFF, 0, 16, 0, RGB_BLACK);
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON);
        ShowBg(0);
        ShowBg(1);
        ShowBg(3);
        taskData[0]++;
        break;
    case 4:
        if (UpdatePaletteFade() == 0)
        {
            DynamicPlaceholderTextUtil_ExpandPlaceholders(gStringVar4, sText_SpinTradeAgainWithPlayers);
            taskData[1] = 0;
            taskData[0]++;
        }
        break;
    case 5: // Asks whether the exchange goes on
        if (SpinTrade_PrintMessageAndWait(&taskData[1], gStringVar4, GetTextSpeedSetting()))
        {
            CreateYesNoMenu(&sSpinTradeYesNoWindowTemplate, FONT_NORMAL_COPY_2, 2, 2,
                            1, 13, 0);
            taskData[0]++;
        }
        break;
    case 6: // Asks the player
        menuInput = Menu_ProcessInputNoWrapClearOnChoose();
        switch (menuInput)
        {
        case 0: // Yes: hand the empty Pokemon over
            memcpy(gBlockSendBuffer, 0, sizeof(struct Pokemon));
            SendBlock(0, gBlockSendBuffer, sizeof(struct Pokemon));
            taskData[0]++;
            break;
        case 1:
        case MENU_B_PRESSED: // No: the screen is left
            gTasks[taskId].func = SpinTrade_Task_FinishSelection;
            taskData[0] = 5;
            taskData[1] = 0;
            break;
        }
        break;
    case 7:
        if (GetBlockReceivedStatus() == GetLinkPlayerCountAsBitFlags())
        {
            ResetBlockReceivedFlags();
            if (SpinTrade_TryCopyPartnerMons() == 0) // Somebody cancelled
            {
                taskData[0]++;
            }
            else
            {
                gTasks[taskId].func = SpinTrade_Task_Intro;
                taskData[0] = 1;
                taskData[1] = 0;
            }
        }
        break;
    case 8: // The exchange was cancelled
        if (SpinTrade_PrintMessageAndWait(&taskData[1], sText_FriendCanceledSpinTrade, GetTextSpeedSetting()))
            taskData[0]++;
        break;
    case 9:
        if (SpinTrade_PrintMessageAndWait(&taskData[1], sText_SpinTradeOverLink, GetTextSpeedSetting()))
        {
            SetCloseLinkCallback();
            taskData[0]++;
        }
        break;
    case 10: // Ends the link
        if (gReceivedRemoteLinkPlayers == 0)
        {
            BeginNormalPaletteFade(0xFFFFFFFF, 0, 0, 16, RGB_BLACK);
            taskData[0]++;
        }
        break;
    case 11: // Returns to the field
        if (UpdatePaletteFade() == 0)
            SetMainCallback2(CB2_ReturnToField);
        break;
    }
}


