#include "global.h"
#if DEBUG
#include "new_game.h"
#endif
#include "gflib.h"
#include "battle_anim.h"
#include "battle_interface.h"
#include "battle_message.h"
#include "decompress.h"
#include "graphics.h"
#include "menu.h"
#include "pokedex.h"
#include "pokemon_summary_screen.h"
#include "safari_zone.h"
#include "constants/songs.h"

struct TestingBar
{
    s32 maxValue;
    s32 oldValue;
    s32 receivedValue;
    u32 pal:5;
    u32 tileOffset;
};

// These are used as indexes for each "section of tiles" in gBattleInterface_Gfx
#define B_INTERFACE_GFX_TRANSPARENT             0
#define B_INTERFACE_GFX_HP_BAR_HP_TEXT          1
#define B_INTERFACE_GFX_HP_BAR_GREEN            3
#define B_INTERFACE_GFX_EXP_BAR                 12
#define B_INTERFACE_GFX_STATUS_PSN_BATTLER0     21 // BATTLER0: B_POSITION_PLAYER_LEFT
#define B_INTERFACE_GFX_STATUS_PAR_BATTLER0     24
#define B_INTERFACE_GFX_STATUS_SLP_BATTLER0     27
#define B_INTERFACE_GFX_STATUS_FRZ_BATTLER0     30
#define B_INTERFACE_GFX_STATUS_BRN_BATTLER0     33
// tiles 36 through 38 are unused
#define B_INTERFACE_GFX_STATUS_NONE             39
// tiles 40 through 42 are unused
#define B_INTERFACE_GFX_KANA_MARK_NONE          43
#define B_INTERFACE_GFX_KANA_MARK_VOICED        44
#define B_INTERFACE_GFX_KANA_MARK_SEMI_VOICED   45
#define B_INTERFACE_GFX_100_LV                  46
#define B_INTERFACE_GFX_HP_BAR_YELLOW           47
#define B_INTERFACE_GFX_HP_BAR_RED              56
#define B_INTERFACE_GFX_HP_BAR_LEFT_BORDER      65 // Used in place of the HP text graphic if the pokemon is statused
#define B_INTERFACE_GFX_BALL_PARTY_SUMMARY      66
#define B_INTERFACE_GFX_BALL_CAUGHT             70
#define B_INTERFACE_GFX_STATUS_PSN_BATTLER1     71 // BATTLER1: B_POSITION_OPPONENT_LEFT
#define B_INTERFACE_GFX_STATUS_PAR_BATTLER1     74
#define B_INTERFACE_GFX_STATUS_SLP_BATTLER1     77
#define B_INTERFACE_GFX_STATUS_FRZ_BATTLER1     80
#define B_INTERFACE_GFX_STATUS_BRN_BATTLER1     83
#define B_INTERFACE_GFX_STATUS_PSN_BATTLER2     86 // BATTLER2: B_POSITION_PLAYER_RIGHT
#define B_INTERFACE_GFX_STATUS_PAR_BATTLER2     89
#define B_INTERFACE_GFX_STATUS_SLP_BATTLER2     92
#define B_INTERFACE_GFX_STATUS_FRZ_BATTLER2     95
#define B_INTERFACE_GFX_STATUS_BRN_BATTLER2     98
#define B_INTERFACE_GFX_STATUS_PSN_BATTLER3     101 // BATTLER3: B_POSITION_OPPONENT_RIGHT
#define B_INTERFACE_GFX_STATUS_PAR_BATTLER3     104
#define B_INTERFACE_GFX_STATUS_SLP_BATTLER3     107
#define B_INTERFACE_GFX_STATUS_FRZ_BATTLER3     110
#define B_INTERFACE_GFX_STATUS_BRN_BATTLER3     113
#define B_INTERFACE_GFX_BOTTOM_RIGHT_CORNER_HP_AS_TEXT 116 // Used in the player's
#define B_INTERFACE_GFX_BOTTOM_RIGHT_CORNER_HP_AS_BAR  117 // healthbox in double battles

#define B_INTERFACE_GFX_LV_L 118
#define B_INTERFACE_GFX_LV_R 119

#define B_HEALTHBAR_NUM_PIXELS 48
#define B_HEALTHBAR_NUM_TILES  (B_HEALTHBAR_NUM_PIXELS / 8)
#define B_EXPBAR_NUM_PIXELS    64
#define B_EXPBAR_NUM_TILES     (B_EXPBAR_NUM_PIXELS / 8)

static void SpriteCB_HealthBoxOther(struct Sprite *sprite);
static void SpriteCB_HealthBar(struct Sprite *sprite);
static const u8 *GetBattleInterfaceGfxPtr(u8 which);
static void UpdateHpTextInHealthboxInDoubles(u8 healthboxSpriteId, s16 value, u8 maxOrCurrent);
static void Task_HidePartyStatusSummary_BattleStart_1(u8 taskId);
static void Task_HidePartyStatusSummary_BattleStart_2(u8 taskId);
static void SpriteCB_PartySummaryBar_Exit(struct Sprite *sprite);
static void SpriteCB_PartySummaryBall_Exit(struct Sprite *sprite);
static void Task_HidePartyStatusSummary_DuringBattle(u8 taskId);
static void SpriteCB_PartySummaryBall_OnSwitchout(struct Sprite *sprite);
static void UpdateStatusIconInHealthbox(u8 spriteId);
static void SpriteCB_PartySummaryBar(struct Sprite *sprite);
static void SpriteCB_PartySummaryBall_OnBattleStart(struct Sprite *sprite);
static u8 GetStatusIconForBattlerId(u8 statusElementId, u8 battlerId);
static void MoveBattleBarGraphically(u8 battlerId, u8 whichBar);
static u8 GetReceivedValueInPixels(s32 oldValue, s32 receivedValue, s32 maxValue, u8 scale);
static u8 CalcBarFilledPixels(s32 maxValue, s32 oldValue, s32 receivedValue, s32 *currValue, u8 *arg4, u8 scale);
static s32 CalcNewBarValue(s32 maxValue, s32 currValue, s32 receivedValue, s32 *arg3, u8 arg4, u16 arg5);
static void DrawHealthbarOntoScreen(struct TestingBar *barInfo, s32 *currValue, u8 bg, u8 x, u8 y);

static const struct OamData sOamData_Healthbox = {
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 1
};

static const struct SpriteTemplate sHealthboxPlayerSpriteTemplates[] = {
    [B_POSITION_PLAYER_LEFT / 2] = {
        .tileTag = TAG_HEALTHBOX_PLAYER1_TILE,
        .paletteTag = TAG_HEALTHBOX_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy
    },
    [B_POSITION_PLAYER_RIGHT / 2] = {
        .tileTag = TAG_HEALTHBOX_PLAYER2_TILE,
        .paletteTag = TAG_HEALTHBOX_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy
    }
};

static const struct SpriteTemplate sHealthboxOpponentSpriteTemplates[] = {
    [B_POSITION_OPPONENT_LEFT / 2] = {
        .tileTag = TAG_HEALTHBOX_OPPONENT1_TILE,
        .paletteTag = TAG_HEALTHBOX_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy
    },
    [B_POSITION_OPPONENT_RIGHT / 2] = {
        .tileTag = TAG_HEALTHBOX_OPPONENT2_TILE,
        .paletteTag = TAG_HEALTHBOX_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCallbackDummy
    }
};

static const struct SpriteTemplate sHealthboxSafariSpriteTemplate =
{
    .tileTag = TAG_HEALTHBOX_SAFARI_TILE,
    .paletteTag = TAG_HEALTHBOX_PAL,
    .oam = &sOamData_Healthbox,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};

static const struct OamData sOamData_Healthbar = {
    .shape = SPRITE_SHAPE(32x8),
    .size = SPRITE_SIZE(32x8),
    .priority = 1
};

static const struct SpriteTemplate sHealthbarSpriteTemplates[] = {
    [B_POSITION_PLAYER_LEFT] = {
        .tileTag = TAG_HEALTHBAR_PLAYER1_TILE,
        .paletteTag = TAG_HEALTHBAR_PAL,
        .oam = &sOamData_Healthbar,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_HealthBar
    },
    [B_POSITION_OPPONENT_LEFT] = {
        .tileTag = TAG_HEALTHBAR_OPPONENT1_TILE,
        .paletteTag = TAG_HEALTHBAR_PAL,
        .oam = &sOamData_Healthbar,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_HealthBar
    },
    [B_POSITION_PLAYER_RIGHT] = {
        .tileTag = TAG_HEALTHBAR_PLAYER2_TILE,
        .paletteTag = TAG_HEALTHBAR_PAL,
        .oam = &sOamData_Healthbar,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_HealthBar
    },
    [B_POSITION_OPPONENT_RIGHT] = {
        .tileTag = TAG_HEALTHBAR_OPPONENT2_TILE,
        .paletteTag = TAG_HEALTHBAR_PAL,
        .oam = &sOamData_Healthbar,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_HealthBar
    }
};

static const struct Subsprite sUnused_Subsprites_0[] = {
    { -16, 0, SPRITE_SHAPE(64x32), SPRITE_SIZE(64x32), 0, 1 },
    { 48, 0, SPRITE_SHAPE(32x32), SPRITE_SIZE(32x32), 32, 1 },
    { -16, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 48, 1 },
    { 16, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 52, 1 },
    { 48, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 56, 1 }
};

static const struct Subsprite sUnused_Subsprites_2[] = {
    { -16, 0, SPRITE_SHAPE(64x32), SPRITE_SIZE(64x32), 64, 1 },
    { 48, 0, SPRITE_SHAPE(32x32), SPRITE_SIZE(32x32), 96, 1 },
    { -16, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 112, 1 },
    { 16, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 116, 1 },
    { 48, 32, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 120, 1 }
};

static const struct Subsprite sUnused_Subsprites_1[] = {
    { -16, 0, SPRITE_SHAPE(64x32), SPRITE_SIZE(64x32), 0, 1 },
    { 48, 0, SPRITE_SHAPE(32x32), SPRITE_SIZE(32x32), 32, 1 }
};

static const struct Subsprite sUnused_Subsprites_3[] = {
    { -16, 0, SPRITE_SHAPE(64x32), SPRITE_SIZE(64x32), 0, 1 },
    { 48, 0, SPRITE_SHAPE(32x32), SPRITE_SIZE(32x32), 32, 1 }
};

static const struct Subsprite sHealthBar_Subsprites_Player[] = {
    { -16, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 0, 1 },
    { 16, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 4, 1 }
};

static const struct Subsprite sHealthBar_Subsprites_Opponent[] = {
    { -16, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 0, 1 },
    { 16, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 4, 1 },
    { -32, 0, SPRITE_SHAPE(8x8), SPRITE_SIZE(8x8), 8, 1 },
};

static const struct SubspriteTable sUnused_SubspriteTable[] = {
    {ARRAY_COUNT(sUnused_Subsprites_0), sUnused_Subsprites_0},
    {ARRAY_COUNT(sUnused_Subsprites_1), sUnused_Subsprites_1},
    {ARRAY_COUNT(sUnused_Subsprites_2), sUnused_Subsprites_2},
    {ARRAY_COUNT(sUnused_Subsprites_3), sUnused_Subsprites_3}
};

static const struct SubspriteTable sHealthBar_SubspriteTable[] = {
    [B_SIDE_PLAYER]   = {ARRAY_COUNT(sHealthBar_Subsprites_Player), sHealthBar_Subsprites_Player},
    [B_SIDE_OPPONENT] = {ARRAY_COUNT(sHealthBar_Subsprites_Opponent), sHealthBar_Subsprites_Opponent},
};

static const struct Subsprite sStatusSummaryBar_Subsprites_Enter[] = {
    { -96, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 0, 1 },
    { -64, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 4, 1 },
    { -32, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 8, 1 },
    { 0, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 12, 1 }
};

static const struct Subsprite sStatusSummaryBar_Subsprites_Exit[] = {
    { -96, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 0, 1 },
    { -64, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 4, 1 },
    { -32, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 8, 1 },
    { 0, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 8, 1 },
    { 32, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 8, 1 },
    { 64, 0, SPRITE_SHAPE(32x8), SPRITE_SIZE(32x8), 12, 1 }
};

static const struct SubspriteTable sStatusSummaryBar_SubspriteTable_Enter[] = {
    {ARRAY_COUNT(sStatusSummaryBar_Subsprites_Enter), sStatusSummaryBar_Subsprites_Enter}
};

static const struct SubspriteTable sStatusSummaryBar_SubspriteTable_Exit[] = {
    {ARRAY_COUNT(sStatusSummaryBar_Subsprites_Exit), sStatusSummaryBar_Subsprites_Exit}
};

static const u16 sBattleInterface_Unused[] = INCBIN_U16("graphics/battle_interface/unused.4bpp");

static const struct CompressedSpriteSheet sPartySummaryBarSpriteSheets[] = {
    {gBattleInterface_PartySummaryBar_Gfx, 16 * TILE_SIZE_4BPP, TAG_PARTY_SUMMARY_BAR_PLAYER_TILE},
    {gBattleInterface_PartySummaryBar_Gfx, 16 * TILE_SIZE_4BPP, TAG_PARTY_SUMMARY_BAR_OPPONENT_TILE}
};

static const struct SpritePalette sPartySummaryBarSpritePals[] = {
    {gBattleInterface_Healthbox_Pal, TAG_PARTY_SUMMARY_BAR_PLAYER_PAL},
    {gBattleInterface_Healthbox_Pal, TAG_PARTY_SUMMARY_BAR_OPPONENT_PAL}
};

static const struct SpritePalette sPartySummaryBallSpritePals[] = {
    {gBattleInterface_Healthbar_Pal, TAG_PARTY_SUMMARY_BALL_PLAYER_PAL},
    {gBattleInterface_Healthbar_Pal, TAG_PARTY_SUMMARY_BALL_OPPONENT_PAL}
};

static const struct SpriteSheet sPartySummaryBallSpriteSheets[] = {
    {gBattleInterface_Gfx + B_INTERFACE_GFX_BALL_PARTY_SUMMARY, 4 * TILE_SIZE_4BPP, TAG_PARTY_SUMMARY_BALL_PLAYER_TILE},
    {gBattleInterface_Gfx + B_INTERFACE_GFX_BALL_PARTY_SUMMARY, 4 * TILE_SIZE_4BPP, TAG_PARTY_SUMMARY_BALL_OPPONENT_TILE}
};

static const struct OamData sOamData_Healthbox2 = {
    .shape = SPRITE_SHAPE(64x32),
    .size = SPRITE_SIZE(64x32),
    .priority = 1
};

static const struct OamData sOamData_PartySummaryBall = {
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8),
    .priority = 1
};

static const struct SpriteTemplate sPartySummaryBarSpriteTemplates[] = {
    {
        .tileTag = TAG_PARTY_SUMMARY_BAR_PLAYER_TILE,
        .paletteTag = TAG_PARTY_SUMMARY_BAR_PLAYER_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_PartySummaryBar
    }, {
        .tileTag = TAG_PARTY_SUMMARY_BAR_OPPONENT_TILE,
        .paletteTag = TAG_PARTY_SUMMARY_BAR_OPPONENT_PAL,
        .oam = &sOamData_Healthbox,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_PartySummaryBar
    }
};

static const struct SpriteTemplate sPartySummaryBallSpriteTemplates[] = {
    {
        .tileTag = TAG_PARTY_SUMMARY_BALL_PLAYER_TILE,
        .paletteTag = TAG_PARTY_SUMMARY_BALL_PLAYER_PAL,
        .oam = &sOamData_PartySummaryBall,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_PartySummaryBall_OnBattleStart
    }, {
        .tileTag = TAG_PARTY_SUMMARY_BALL_OPPONENT_TILE,
        .paletteTag = TAG_PARTY_SUMMARY_BALL_OPPONENT_PAL,
        .oam = &sOamData_PartySummaryBall,
        .anims = gDummySpriteAnimTable,
        .affineAnims = gDummySpriteAffineAnimTable,
        .callback = SpriteCB_PartySummaryBall_OnBattleStart
    }
};

#define HEALTHBOX_DIGIT_TILE 20
#define HEALTHBOX_SPACE_TILE  30
#define HEALTHBOX_TILEMAP_STRIDE     32

static void Debug_DrawNumber(s16 number, u16 *dest, u8 singleRow)
{
    s8 i, j;
    u8 buff[4];

    for (i = 0; i < 4; i++)
        buff[i] = 0;

    for (i = 3; ; i--)
    {
        if (number > 0)
        {
            buff[i] = number % 10;
            number /= 10;
        }
        else
        {
            while (i > -1)
            {
                buff[i] = 0xFF;
                i--;
            }

            if (buff[3] == 0xFF)
                buff[3] = 0;
            break;
        }
    }

    if (!singleRow)
    { // right aligned
        for (i = 0, j = 0; i < 4; i++)
        {
            if (buff[j] == 0xFF)
            {
                dest[j] &= 0xFC00;
                dest[j] |= HEALTHBOX_SPACE_TILE;

                dest[i + HEALTHBOX_TILEMAP_STRIDE] &= 0xFC00;
                dest[i + HEALTHBOX_TILEMAP_STRIDE] |= HEALTHBOX_SPACE_TILE;
            }
            else
            {
                dest[j] &= 0xFC00;
                dest[j] |= (HEALTHBOX_DIGIT_TILE + buff[j]);

                dest[i + HEALTHBOX_TILEMAP_STRIDE] &= 0xFC00;
                dest[i + HEALTHBOX_TILEMAP_STRIDE] |= (HEALTHBOX_DIGIT_TILE + buff[i] + 0x20);
            }
            j++;
        }
    }
    else
    { // left aligned
        for (i = 0; i < 4; i++)
        {
            if (buff[i] == 0xFF)
            {
                dest[i] &= 0xFC00;
                dest[i] |= HEALTHBOX_SPACE_TILE;

                dest[i + HEALTHBOX_TILEMAP_STRIDE] &= 0xFC00;
                dest[i + HEALTHBOX_TILEMAP_STRIDE] |= HEALTHBOX_SPACE_TILE;
            }
            else
            {
                dest[i] &= 0xFC00;
                dest[i] |= (HEALTHBOX_DIGIT_TILE + buff[i]);

                dest[i + HEALTHBOX_TILEMAP_STRIDE] &= 0xFC00;
                dest[i + HEALTHBOX_TILEMAP_STRIDE] |= (HEALTHBOX_DIGIT_TILE + buff[i] + 0x20);
            }
        }
    }
}

static void Debug_DrawNumberPair(s16 num1, s16 num2, u16 *dest)
{
    dest[4] = HEALTHBOX_SPACE_TILE;
    Debug_DrawNumber(num2, dest, 0);
    Debug_DrawNumber(num1, dest + 5, 1);
}

#define sHealthboxOtherSpriteId oam.affineParam
#define sHealthBarSpriteId      data[5]
#define sBattlerId              data[6]
#define sHealthboxSpriteId      data[5]
#define sHealthbarType          data[6]

enum
{
    HEALTHBAR_TYPE_PLAYER_SINGLE,
    HEALTHBAR_TYPE_PLAYER_DOUBLE,
    HEALTHBAR_TYPE_OPPONENT,
};

u8 CreateBattlerHealthboxSprites(u8 battlerId)
{
    u8 healthboxSpriteId, healthboxOtherSpriteId, healthbarSpriteId;
    u8 healthbarType = 0;

    if (IsDoubleBattle() == 0)
    {
        if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
        {
            healthboxSpriteId = CreateSprite(&sHealthboxPlayerSpriteTemplates[B_POSITION_PLAYER_LEFT / 2], 240, 160, 1);
            healthboxOtherSpriteId = CreateSpriteAtEnd(&sHealthboxPlayerSpriteTemplates[B_POSITION_PLAYER_LEFT / 2], 240, 160, 1);
            gSprites[healthboxSpriteId].oam.shape = 0;
            gSprites[healthboxOtherSpriteId].oam.shape = 0;
            gSprites[healthboxOtherSpriteId].oam.tileNum += 64;
            healthbarType = HEALTHBAR_TYPE_PLAYER_SINGLE;
        }
        else
        {
            healthboxSpriteId = CreateSprite(&sHealthboxOpponentSpriteTemplates[B_POSITION_OPPONENT_LEFT / 2], 240, 160, 1);
            healthboxOtherSpriteId = CreateSpriteAtEnd(&sHealthboxOpponentSpriteTemplates[B_POSITION_OPPONENT_LEFT / 2], 240, 160, 1);
            gSprites[healthboxOtherSpriteId].oam.tileNum += 32;
            healthbarType = HEALTHBAR_TYPE_OPPONENT;
        }
        gSprites[healthboxSpriteId].sHealthboxOtherSpriteId = healthboxOtherSpriteId;
        gSprites[healthboxOtherSpriteId].sHealthboxSpriteId = healthboxSpriteId;
        gSprites[healthboxOtherSpriteId].callback = SpriteCB_HealthBoxOther;
    }
    else
    {
        if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
        {
            healthboxSpriteId = CreateSprite(&sHealthboxPlayerSpriteTemplates[GetBattlerPosition(battlerId) >> 1], 240, 160, 1);
            healthboxOtherSpriteId = CreateSpriteAtEnd(&sHealthboxPlayerSpriteTemplates[GetBattlerPosition(battlerId) >> 1], 240, 160, 1);
            gSprites[healthboxSpriteId].sHealthboxOtherSpriteId = healthboxOtherSpriteId;
            gSprites[healthboxOtherSpriteId].sHealthboxSpriteId = healthboxSpriteId;
            gSprites[healthboxOtherSpriteId].oam.tileNum += 32;
            gSprites[healthboxOtherSpriteId].callback = SpriteCB_HealthBoxOther;
            healthbarType = HEALTHBAR_TYPE_PLAYER_DOUBLE;
        }
        else
        {
            healthboxSpriteId = CreateSprite(&sHealthboxOpponentSpriteTemplates[GetBattlerPosition(battlerId) >> 1], 240, 160, 1);
            healthboxOtherSpriteId = CreateSpriteAtEnd(&sHealthboxOpponentSpriteTemplates[GetBattlerPosition(battlerId) >> 1], 240, 160, 1);
            gSprites[healthboxSpriteId].sHealthboxOtherSpriteId = healthboxOtherSpriteId;
            gSprites[healthboxOtherSpriteId].sHealthboxSpriteId = healthboxSpriteId;
            gSprites[healthboxOtherSpriteId].oam.tileNum += 32;
            gSprites[healthboxOtherSpriteId].callback = SpriteCB_HealthBoxOther;
            healthbarType = HEALTHBAR_TYPE_OPPONENT;
        }
    }

    healthbarSpriteId = CreateSpriteAtEnd(&sHealthbarSpriteTemplates[gBattlerPositions[battlerId]], 140, 60, 0);
    SetSubspriteTables(&gSprites[healthbarSpriteId], &sHealthBar_SubspriteTable[GetBattlerSide(battlerId)]);
    gSprites[healthbarSpriteId].subspriteMode = SUBSPRITES_IGNORE_PRIORITY;
    gSprites[healthbarSpriteId].oam.priority = 1;

    CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_HP_BAR_HP_TEXT),
              (void *)(OBJ_VRAM0 + (gSprites[healthbarSpriteId].oam.tileNum << 5)),
              0x40);

    gSprites[healthboxSpriteId].sHealthBarSpriteId = healthbarSpriteId;
    gSprites[healthboxSpriteId].sBattlerId = battlerId;
    gSprites[healthboxSpriteId].invisible = 1;
    gSprites[healthboxOtherSpriteId].invisible = 1;

    gSprites[healthbarSpriteId].sHealthboxSpriteId = healthboxSpriteId;
    gSprites[healthbarSpriteId].sHealthbarType = healthbarType;
    gSprites[healthbarSpriteId].invisible = 1;

    return healthboxSpriteId;
}

u8 CreateSafariPlayerHealthboxSprites(void)
{
    u8 healthboxSpriteId = CreateSprite(&sHealthboxSafariSpriteTemplate, 240, 160, 1);
    u8 healthboxOtherSpriteId = CreateSpriteAtEnd(&sHealthboxSafariSpriteTemplate, 240, 160, 1);

    gSprites[healthboxSpriteId].oam.shape = SPRITE_SHAPE(64x64);
    gSprites[healthboxOtherSpriteId].oam.shape = SPRITE_SHAPE(64x64);
    gSprites[healthboxOtherSpriteId].oam.tileNum += 2 * TILE_SIZE_4BPP;
    gSprites[healthboxSpriteId].sHealthboxOtherSpriteId = healthboxOtherSpriteId;
    gSprites[healthboxOtherSpriteId].sHealthboxSpriteId = healthboxSpriteId;
    gSprites[healthboxOtherSpriteId].callback = SpriteCB_HealthBoxOther;
    return healthboxSpriteId;
}

static const u8 *GetBattleInterfaceGfxPtr(u8 elementId)
{
    return gBattleInterface_Gfx[elementId];
}

static void SpriteCB_HealthBar(struct Sprite *sprite)
{
    u8 healthboxSpriteId = sprite->sHealthboxSpriteId;

    switch (sprite->sHealthbarType)
    {
    case HEALTHBAR_TYPE_PLAYER_SINGLE:
        sprite->x = gSprites[healthboxSpriteId].x + 16;
        sprite->y = gSprites[healthboxSpriteId].y;
        break;
    case HEALTHBAR_TYPE_PLAYER_DOUBLE:
        sprite->x = gSprites[healthboxSpriteId].x + 16;
        sprite->y = gSprites[healthboxSpriteId].y;
        break;
    case HEALTHBAR_TYPE_OPPONENT:
    default:
        sprite->x = gSprites[healthboxSpriteId].x + 8;
        sprite->y = gSprites[healthboxSpriteId].y;
        break;
    }
    sprite->x2 = gSprites[healthboxSpriteId].x2;
    sprite->y2 = gSprites[healthboxSpriteId].y2;
}

static void SpriteCB_HealthBoxOther(struct Sprite *sprite)
{
    u8 healthboxSpriteId = sprite->sHealthboxSpriteId;

    sprite->x = gSprites[healthboxSpriteId].x + 64;
    sprite->y = gSprites[healthboxSpriteId].y;
    sprite->x2 = gSprites[healthboxSpriteId].x2;
    sprite->y2 = gSprites[healthboxSpriteId].y2;
}

void SetBattleBarStruct(u8 battlerId, u8 healthboxSpriteId, s32 maxVal, s32 oldVal, s32 receivedValue)
{
    gBattleSpritesDataPtr->battleBars[battlerId].healthboxSpriteId = healthboxSpriteId;
    gBattleSpritesDataPtr->battleBars[battlerId].maxValue = maxVal;
    gBattleSpritesDataPtr->battleBars[battlerId].oldValue = oldVal;
    gBattleSpritesDataPtr->battleBars[battlerId].receivedValue = receivedValue;
    gBattleSpritesDataPtr->battleBars[battlerId].currValue = -32768;
}

void SetHealthboxSpriteInvisible(u8 healthboxSpriteId)
{
    gSprites[healthboxSpriteId].invisible = 1;
    gSprites[gSprites[healthboxSpriteId].sHealthBarSpriteId].invisible = 1;
    gSprites[gSprites[healthboxSpriteId].sHealthboxOtherSpriteId].invisible = 1;
}

void SetHealthboxSpriteVisible(u8 healthboxSpriteId)
{
    gSprites[healthboxSpriteId].invisible = 0;
    gSprites[gSprites[healthboxSpriteId].sHealthBarSpriteId].invisible = 0;
    gSprites[gSprites[healthboxSpriteId].sHealthboxOtherSpriteId].invisible = 0;
}

static void UpdateSpritePos(u8 spriteId, s16 x, s16 y)
{
    gSprites[spriteId].x = x;
    gSprites[spriteId].y = y;
}

void DestoryHealthboxSprite(u8 healthboxSpriteId)
{
    DestroySprite(&gSprites[gSprites[healthboxSpriteId].sHealthboxOtherSpriteId]);
    DestroySprite(&gSprites[gSprites[healthboxSpriteId].sHealthBarSpriteId]);
    DestroySprite(&gSprites[healthboxSpriteId]);
}

void DummyBattleInterfaceFunc(u8 healthboxSpriteId, bool8 isDoubleBattleBattlerOnly)
{
}

void UpdateOamPriorityInAllHealthboxes(u8 priority)
{
    s32 i;

    for (i = 0; i < gBattlersCount; i++)
    {
        u8 healthboxSpriteId = gHealthboxSpriteIds[i];
        u8 healthboxOtherSpriteId = gSprites[gHealthboxSpriteIds[i]].sHealthboxOtherSpriteId;
        u8 healthbarSpriteId = gSprites[gHealthboxSpriteIds[i]].sHealthBarSpriteId;

        gSprites[healthboxSpriteId].oam.priority = priority;
        gSprites[healthboxOtherSpriteId].oam.priority = priority;
        gSprites[healthbarSpriteId].oam.priority = priority;
    }
}

void InitBattlerHealthboxCoords(u8 battler)
{
    s16 x = 0, y = 0;

    if (!IsDoubleBattle())
    {
        if (GetBattlerSide(battler) != B_SIDE_PLAYER)
            x = 44, y = 30;
        else
            x = 158, y = 88;
    }
    else
    {
        switch (GetBattlerPosition(battler))
        {
        case B_POSITION_PLAYER_LEFT:
            x = 159, y = 77;
            break;
        case B_POSITION_PLAYER_RIGHT:
            x = 171, y = 102;
            break;
        case B_POSITION_OPPONENT_LEFT:
            x = 44, y = 19;
            break;
        case B_POSITION_OPPONENT_RIGHT:
            x = 32, y = 44;
            break;
        }
    }

    UpdateSpritePos(gHealthboxSpriteIds[battler], x, y);
}

static void UpdateLvlInHealthbox(u8 healthboxSpriteId, u8 lvl)
{
    u8 text[30] = {0xfc, 0x1, 0x1, 0xfc, 0x2, 0x2};
    u8 i;
    u8 digitsTileOffset = 0;
    u8 levelLabelTileOffset, leftLabelTileOffset;
    u8 numTiles;

    if (IsDoubleBattle() == 0)
    {
        if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER)
        {
            digitsTileOffset = 0x49;
            leftLabelTileOffset = 0x48;
            if (lvl == 100)
                levelLabelTileOffset = 0x48;
            else
                levelLabelTileOffset = 0x49;
        }
        else
        {
            digitsTileOffset = 0x28;
            leftLabelTileOffset = 0x0F;
            if (lvl == 100)
                levelLabelTileOffset = 0x0F;
            else
                levelLabelTileOffset = 0x28;
        }
    }
    else
    {
        if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER)
        {
            digitsTileOffset = 0x29;
            leftLabelTileOffset = 0x28;
            if (lvl == 100)
                levelLabelTileOffset = 0x28;
            else
                levelLabelTileOffset = 0x29;
        }
        else
        {
            digitsTileOffset = 0x28;
            leftLabelTileOffset = 0x0F;
            if (lvl == 100)
                levelLabelTileOffset = 0x0F;
            else
                levelLabelTileOffset = 0x28;
        }
    }

    if (lvl == 100)
    {
        CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_100_LV), // "lv"
            (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + levelLabelTileOffset) << 5)), 32);
        
        ConvertIntToDecimalStringN(&text[6], lvl, STR_CONV_MODE_LEFT_ALIGN, 3);
        numTiles = 3;
    }
    else
    {
        CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_LV_L), // "L"
            (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + leftLabelTileOffset) << 5)), 32);
        CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_LV_R), // "V"
            (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + levelLabelTileOffset) << 5)), 32);
        
        ConvertIntToDecimalStringN(&text[6], lvl, STR_CONV_MODE_LEFT_ALIGN, 2);
        if (lvl < 10)
        {
            text[7] = CHAR_SPACE;
            text[8] = EOS;
        }
        numTiles = 2;
        digitsTileOffset++;
    }

    RenderTextHandleBold(gMonSpritesGfxPtr->barFontGfx, 0, text, 0, 0, 0, 0, 0);
    for (i = 0; i < numTiles; i++)
    {
        CpuCopy32(gMonSpritesGfxPtr->barFontGfx + i * 0x40 + 0x20,
            (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + digitsTileOffset + i) << 5)), 32);
    }
}

#define HEALTHBOX_HP_DIGITS 3

void UpdateHpTextInHealthbox(u8 healthboxSpriteId, s16 value, u8 maxOrCurrent)
{
    u8 text[20] = {0xfc, 0x1, 0x1, 0xfc, 0x2, 0x2};
    u8 i;
    u8 textTileOffset;
    u8 battler = gSprites[healthboxSpriteId].sBattlerId;

    if (IsDoubleBattle() == 1 || GetBattlerSide(battler) == B_SIDE_OPPONENT)
    {
        UpdateHpTextInHealthboxInDoubles(healthboxSpriteId, value, maxOrCurrent);
        return;
    }

    if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER)
    {
        if (maxOrCurrent == 0)
            textTileOffset = 29;
        else
            textTileOffset = 89;
    }
    else
    {
        if (maxOrCurrent == 0)
            textTileOffset = 20;
        else
            textTileOffset = 48;
    }

    ConvertIntToDecimalStringN(&text[6], value, STR_CONV_MODE_RIGHT_ALIGN, 3);
    RenderTextHandleBold(gMonSpritesGfxPtr->barFontGfx, 0, text, 0, 0, 0, 0, 0);

    for (i = 0; i < HEALTHBOX_HP_DIGITS; i++)
    {
        CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + i * 0x40], 
            (void *)((u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + textTileOffset + i) << 5)), 32);
    }
}

static const u8 sText_Slash[] = _("/");

static void UpdateHpTextInHealthboxInDoubles(u8 healthboxSpriteId, s16 value, u8 maxOrCurrent)
{
    u8 text[20] = {0xfc, 0x1, 0x1, 0xfc, 0x2, 0};
    u8 i;
    u8 textTileOffset;
    u8 healthBarSpriteId;
    u8 *txtPtr;
    u8 battlerId = gSprites[healthboxSpriteId].sBattlerId;

    if (gBattleSpritesDataPtr->battlerData[battlerId].hpNumbersNoBars == 0)
        return;

    if (maxOrCurrent == 0)
        textTileOffset = 0;
    else
        textTileOffset = 4;

    healthBarSpriteId = gSprites[healthboxSpriteId].sHealthBarSpriteId;
    txtPtr = ConvertIntToDecimalStringN(&text[6], value, STR_CONV_MODE_RIGHT_ALIGN, 3);
    if (maxOrCurrent == 0)
    {
        StringCopy(txtPtr, sText_Slash);
    }
    RenderTextHandleBold(gMonSpritesGfxPtr->barFontGfx, 0, text, 0, 0, 0, 0, 0);

    for (i = textTileOffset; i < textTileOffset + HEALTHBOX_HP_DIGITS; i++)
    {
        if (i < 3)
            CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + (i - textTileOffset) * 0x40],
                (void *)(OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 1 + i) << 5)), 32);
        else
            CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + (i - textTileOffset) * 0x40],
                (void *)(OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 4 + i - 3) << 5)), 32);
    }

    if (maxOrCurrent == 0)
    {
        CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + HEALTHBOX_HP_DIGITS * 0x40],
            (void *)(OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 4) << 5)), 32);

        CpuFill32(0, (void *)(OBJ_VRAM0 + (gSprites[healthBarSpriteId].oam.tileNum << 5)), 32);
    }
    else if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
    {
        CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_BOTTOM_RIGHT_CORNER_HP_AS_TEXT),
            (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 52) << 5)), 32);
    }
}

static void PrintSafariMonInfo(u8 healthboxSpriteId, struct Pokemon *mon)
{
    int i;
    u8 glyphIndex;
    u16 glyphCount;
    u8 *barFontGfx;
    u8 *objVram;
    u8 kanaMarkElementId;
    u8 nature;
    u8 text[20] = {EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_COLOR, 1, EXT_CTRL_CODE_BEGIN, EXT_CTRL_CODE_HIGHLIGHT, 0x02};
    u8 healthBarSpriteId;

    barFontGfx = gMonSpritesGfxPtr->barFontGfx + 0x520 + (GetBattlerPosition(gSprites[healthboxSpriteId].sBattlerId) * 384);

    glyphCount = 5;
    nature = GetNature(mon);

    StringCopy(&text[6], gNatureNamePointers[nature]);
    RenderTextHandleBold(barFontGfx, 0, text, 0, 0, 0, 0, 0);

    for (i = 6, glyphIndex = 0; glyphIndex < glyphCount; i++)
    {
        if ((text[i] >= 55 && text[i] <= 74) || (text[i] >= 135 && text[i] <= 154))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_VOICED;
        }
        else if ((text[i] >= 75 && text[i] <= 79) || (text[i] >= 155 && text[i] <= 159))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_SEMI_VOICED;
        }
        else
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_NONE;
        }
        CpuCopy32(GetBattleInterfaceGfxPtr(kanaMarkElementId), &barFontGfx[glyphIndex * 0x40], 32);
        glyphIndex++;
    }

    for (i = 1; i < glyphCount + 1; i++)
    {
        objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + (i % 8) + (0x40 * (i / 8))) << 5);
        CpuCopy32(barFontGfx, objVram, 32);
        barFontGfx += 0x20;

        objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 8 + (i % 8) + (0x40 * (i / 8))) << 5);
        CpuCopy32(barFontGfx, objVram, 32);
        barFontGfx += 0x20;
    }

    healthBarSpriteId = gSprites[healthboxSpriteId].sHealthBarSpriteId;
    
    ConvertIntToDecimalStringN(&text[6], gBattleStruct->safariCatchFactor, STR_CONV_MODE_RIGHT_ALIGN, 2);
    ConvertIntToDecimalStringN(&text[9], gBattleStruct->safariEscapeFactor, STR_CONV_MODE_RIGHT_ALIGN, 2);
    
    text[5] = CHAR_SPACE;
    text[8] = CHAR_SLASH;

    RenderTextHandleBold(gMonSpritesGfxPtr->barFontGfx, 0, text, 0, 0, 0, 0, 0);

    for (i = 0; i < 5; i++)
    {
        if (i < 2)
            CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + i * 0x40], 
                (void *)((u8 *)OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 2 + i) << 5)), 32);
        else
            CpuCopy32(&gMonSpritesGfxPtr->barFontGfx[0x20 + i * 0x40], 
                (void *)((u8 *)OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 8 + i - 2) << 5)), 32);
    }
}

void SwapHpBarsWithHpText(void)
{
    s32 i;
    u8 healthBarSpriteId;

    for (i = 0; i < gBattlersCount; i++)
    {
        if (gSprites[gHealthboxSpriteIds[i]].callback == SpriteCallbackDummy
#if DEBUG
            && (gIsDebugMode != 0 || GetBattlerSide(i) != B_SIDE_OPPONENT)
#else
            && GetBattlerSide(i) != B_SIDE_OPPONENT
#endif
            && (IsDoubleBattle() || GetBattlerSide(i) != B_SIDE_PLAYER))
        {
            bool8 noBars;

            gBattleSpritesDataPtr->battlerData[i].hpNumbersNoBars ^= 1;
            noBars = gBattleSpritesDataPtr->battlerData[i].hpNumbersNoBars;
            if (GetBattlerSide(i) == B_SIDE_PLAYER)
            {
                if (!IsDoubleBattle())
                    continue;
                if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
                    continue;

                if (noBars == TRUE)
                {
                    healthBarSpriteId = gSprites[gHealthboxSpriteIds[i]].sHealthBarSpriteId;

                    CpuFill32(0, (void *)(OBJ_VRAM0 + gSprites[healthBarSpriteId].oam.tileNum * TILE_SIZE_4BPP), 8 * TILE_SIZE_4BPP);
                    UpdateHpTextInHealthboxInDoubles(gHealthboxSpriteIds[i], GetMonData(&gPlayerParty[gBattlerPartyIndexes[i]], MON_DATA_HP), HP_CURRENT);
                    UpdateHpTextInHealthboxInDoubles(gHealthboxSpriteIds[i], GetMonData(&gPlayerParty[gBattlerPartyIndexes[i]], MON_DATA_MAX_HP), HP_MAX);
                }
                else
                {
                    UpdateStatusIconInHealthbox(gHealthboxSpriteIds[i]);
                    UpdateHealthboxAttribute(gHealthboxSpriteIds[i], &gPlayerParty[gBattlerPartyIndexes[i]], HEALTHBOX_HEALTH_BAR);
                    CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_BOTTOM_RIGHT_CORNER_HP_AS_BAR),
                             (void *)(OBJ_VRAM0 + 0x680 + gSprites[gHealthboxSpriteIds[i]].oam.tileNum * TILE_SIZE_4BPP),
                             1 * TILE_SIZE_4BPP);
                }
            }
            else
            {
                if (noBars == TRUE)
                {
                    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
                    {
                        PrintSafariMonInfo(gHealthboxSpriteIds[i], &gEnemyParty[gBattlerPartyIndexes[i]]);
                    }
                    else
                    {
                        healthBarSpriteId = gSprites[gHealthboxSpriteIds[i]].sHealthBarSpriteId;

                        CpuFill32(0, (void *)(OBJ_VRAM0 + gSprites[healthBarSpriteId].oam.tileNum * 32), 8 * TILE_SIZE_4BPP);
                        UpdateHpTextInHealthboxInDoubles(gHealthboxSpriteIds[i], GetMonData(&gEnemyParty[gBattlerPartyIndexes[i]], MON_DATA_HP), HP_CURRENT);
                        UpdateHpTextInHealthboxInDoubles(gHealthboxSpriteIds[i], GetMonData(&gEnemyParty[gBattlerPartyIndexes[i]], MON_DATA_MAX_HP), HP_MAX);
                    }
                }
                else
                {
                    UpdateStatusIconInHealthbox(gHealthboxSpriteIds[i]);
                    UpdateHealthboxAttribute(gHealthboxSpriteIds[i], &gEnemyParty[gBattlerPartyIndexes[i]], HEALTHBOX_HEALTH_BAR);
                    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
                        UpdateHealthboxAttribute(gHealthboxSpriteIds[i], &gEnemyParty[gBattlerPartyIndexes[i]], HEALTHBOX_NICK);
                }
            }
            gSprites[gHealthboxSpriteIds[i]].data[7] ^= 1;
        }
    }
}

#define PARTY_SUMMARY_BALL_TIMER_INTERVAL 7

u8 CreatePartyStatusSummarySprites(u8 battlerId, struct HpAndStatus *partyInfo, u8 isSwitchingMons, u8 isBattleStart)
{
    s8 nValidMons;
    int i, reverseIndex;
    u8 isOpponent;
    u8 taskId, summaryBarSpriteId, ballIconSpriteIds[PARTY_SIZE];
    s16 x, y;
    s16 x2, speed;

    if (isSwitchingMons == 0 || GetBattlerPosition(battlerId) != B_POSITION_OPPONENT_RIGHT)
    {
        if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
        {
            isOpponent = 0;
            x = 136;
            y = 96;
            x2 = 5 * 20;
            speed = -5;
        }
        else
        {
            isOpponent = 1;
            if (isSwitchingMons == 0 || IsDoubleBattle() == 0)
            {
                x = 104;
                y = 40;
            }
            else
            {
                x = 104;
                y = 16;
            }
            x2 = -5 * 20;
            speed = 5;
        }
    }
    else
    {
        isOpponent = 1;
        x = 104;
        y = 40;
        x2 = -5 * 20;
        speed = 5;
    }

    for (i = 0, nValidMons = 0; i < PARTY_SIZE; i++)
    {
        if (partyInfo[i].hp == HP_EMPTY_SLOT)
            continue;
        nValidMons++;
    }

    LoadCompressedSpriteSheetUsingHeap(&sPartySummaryBarSpriteSheets[isOpponent]);
    LoadSpriteSheet(&sPartySummaryBallSpriteSheets[isOpponent]);
    LoadSpritePalette(&sPartySummaryBarSpritePals[isOpponent]);
    LoadSpritePalette(&sPartySummaryBallSpritePals[isOpponent]);

    summaryBarSpriteId = CreateSprite(&sPartySummaryBarSpriteTemplates[isOpponent], x, y, 10);
    SetSubspriteTables(&gSprites[summaryBarSpriteId], sStatusSummaryBar_SubspriteTable_Enter);
    gSprites[summaryBarSpriteId].x2 = x2;
    gSprites[summaryBarSpriteId].data[0] = speed;

    if (isOpponent)
    {
        gSprites[summaryBarSpriteId].x -= 96;
        gSprites[summaryBarSpriteId].oam.matrixNum = ST_OAM_HFLIP;
    }
    else
    {
        gSprites[summaryBarSpriteId].x += 96;
    }

    for (i = 0; i < PARTY_SIZE; i++)
    {
        ballIconSpriteIds[i] = CreateSpriteAtEnd(&sPartySummaryBallSpriteTemplates[isOpponent], x, y - 4, 9);
        if (isBattleStart == 0)
            gSprites[ballIconSpriteIds[i]].callback = SpriteCB_PartySummaryBall_OnSwitchout;

        if (isOpponent == 0)
        {
            gSprites[ballIconSpriteIds[i]].x2 = 0;
            gSprites[ballIconSpriteIds[i]].y2 = 0;
        }
        gSprites[ballIconSpriteIds[i]].data[0] = summaryBarSpriteId;

        if (isOpponent == 0)
        {
            gSprites[ballIconSpriteIds[i]].x += 10 * i + 24;
            gSprites[ballIconSpriteIds[i]].data[1] = PARTY_SUMMARY_BALL_TIMER_INTERVAL * i + 10;
            gSprites[ballIconSpriteIds[i]].x2 = 120;
        }
        else
        {
            gSprites[ballIconSpriteIds[i]].x -= 10 * (PARTY_SIZE - 1 - i) + 24;
            gSprites[ballIconSpriteIds[i]].data[1] = PARTY_SUMMARY_BALL_TIMER_INTERVAL * (PARTY_SIZE - i) + 10;
            gSprites[ballIconSpriteIds[i]].x2 = -120;
        }
        gSprites[ballIconSpriteIds[i]].data[2] = isOpponent;
    }

    if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
            {
                if (partyInfo[i].hp == HP_EMPTY_SLOT)
                {
                    gSprites[ballIconSpriteIds[i]].oam.tileNum++;
                    gSprites[ballIconSpriteIds[i]].data[7] = 1;
                }
                else if (partyInfo[i].hp == 0)
                    gSprites[ballIconSpriteIds[i]].oam.tileNum += 3;
                else if (partyInfo[i].status != STATUS1_NONE)
                    gSprites[ballIconSpriteIds[i]].oam.tileNum += 2;
            }
            else
            {
                if (i >= nValidMons)
                {
                    gSprites[ballIconSpriteIds[i]].oam.tileNum++;
                    gSprites[ballIconSpriteIds[i]].data[7] = 1;
                }
                else if (partyInfo[i].hp == 0)
                    gSprites[ballIconSpriteIds[i]].oam.tileNum += 3;
                else if (partyInfo[i].status != STATUS1_NONE)
                    gSprites[ballIconSpriteIds[i]].oam.tileNum += 2;
            }
        }
    }
    else
    {
        reverseIndex = PARTY_SIZE - 1;
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
            {
                if (partyInfo[i].hp == HP_EMPTY_SLOT)
                {
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum++;
                    gSprites[ballIconSpriteIds[reverseIndex]].data[7] = 1;
                }
                else if (partyInfo[i].hp == 0)
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum += 3;
                else if (partyInfo[i].status != STATUS1_NONE)
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum += 2;
                reverseIndex--;
            }
            else
            {
                if (i >= nValidMons)
                {
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum++;
                    gSprites[ballIconSpriteIds[reverseIndex]].data[7] = 1;
                }
                else if (partyInfo[i].hp == 0)
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum += 3;
                else if (partyInfo[i].status != STATUS1_NONE)
                    gSprites[ballIconSpriteIds[reverseIndex]].oam.tileNum += 2;
                reverseIndex--;
            }
        }
    }

    taskId = CreateTask(TaskDummy, 5);
    gTasks[taskId].data[0] = battlerId;
    gTasks[taskId].data[1] = summaryBarSpriteId;
    for (i = 0; i < PARTY_SIZE; i++)
        gTasks[taskId].data[3 + i] = ballIconSpriteIds[i];
    gTasks[taskId].data[10] = isBattleStart;

    PlaySE12WithPanning(SE_BALL_TRAY_ENTER, 0);
    return taskId;
}

void Task_HidePartyStatusSummary(u8 taskId)
{
    u8 ballIconSpriteIds[PARTY_SIZE];
    int i;
    u8 summaryBarSpriteId;
    u8 isBattleStart;
    u8 battlerId;

    isBattleStart = gTasks[taskId].data[10];
    summaryBarSpriteId = gTasks[taskId].data[1];
    battlerId = gTasks[taskId].data[0];

    for (i = 0; i < PARTY_SIZE; i++)
        ballIconSpriteIds[i] = gTasks[taskId].data[3 + i];

    SetGpuReg(REG_OFFSET_BLDCNT, BLDCNT_TGT2_ALL | BLDCNT_EFFECT_BLEND);
    SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(16, 0));
    gTasks[taskId].data[15] = 16;

    for (i = 0; i < PARTY_SIZE; i++)
        gSprites[ballIconSpriteIds[i]].oam.objMode = ST_OAM_OBJ_BLEND;
    gSprites[summaryBarSpriteId].oam.objMode = ST_OAM_OBJ_BLEND;

    if (isBattleStart)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetBattlerSide(battlerId) != B_SIDE_PLAYER)
            {
                gSprites[ballIconSpriteIds[PARTY_SIZE - 1 - i]].data[1] = PARTY_SUMMARY_BALL_TIMER_INTERVAL * i;
                gSprites[ballIconSpriteIds[PARTY_SIZE - 1 - i]].data[3] = 0;
                gSprites[ballIconSpriteIds[PARTY_SIZE - 1 - i]].data[4] = 0;
                gSprites[ballIconSpriteIds[PARTY_SIZE - 1 - i]].callback = SpriteCB_PartySummaryBall_Exit;
            }
            else
            {
                gSprites[ballIconSpriteIds[i]].data[1] = PARTY_SUMMARY_BALL_TIMER_INTERVAL * i;
                gSprites[ballIconSpriteIds[i]].data[3] = 0;
                gSprites[ballIconSpriteIds[i]].data[4] = 0;
                gSprites[ballIconSpriteIds[i]].callback = SpriteCB_PartySummaryBall_Exit;
            }
        }
        gSprites[summaryBarSpriteId].data[0] /= 2;
        gSprites[summaryBarSpriteId].data[1] = 0;
        gSprites[summaryBarSpriteId].callback = SpriteCB_PartySummaryBar_Exit;
        SetSubspriteTables(&gSprites[summaryBarSpriteId], sStatusSummaryBar_SubspriteTable_Exit);
        gTasks[taskId].func = Task_HidePartyStatusSummary_BattleStart_1;
    }
    else
    {
        gTasks[taskId].func = Task_HidePartyStatusSummary_DuringBattle;
    }
}

static void Task_HidePartyStatusSummary_BattleStart_1(u8 taskId)
{
    if ((gTasks[taskId].data[11]++ % 2) == 0)
    {
        if (--gTasks[taskId].data[15] < 0)
            return;

        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].data[15], 16 - gTasks[taskId].data[15]));
    }
    if (gTasks[taskId].data[15] == 0)
        gTasks[taskId].func = Task_HidePartyStatusSummary_BattleStart_2;
}

static void Task_HidePartyStatusSummary_BattleStart_2(u8 taskId)
{
    u8 ballIconSpriteIds[PARTY_SIZE];
    s32 i;

    if (--gTasks[taskId].data[15] == -1)
    {
        u8 summaryBarSpriteId = gTasks[taskId].data[1];

        for (i = 0; i < PARTY_SIZE; i++)
            ballIconSpriteIds[i] = gTasks[taskId].data[3 + i];

        DestroySpriteAndFreeResources(&gSprites[summaryBarSpriteId]);
        DestroySpriteAndFreeResources(&gSprites[ballIconSpriteIds[0]]);

        for (i = 1; i < PARTY_SIZE; i++)
            DestroySprite(&gSprites[ballIconSpriteIds[i]]);
    }
    else if (gTasks[taskId].data[15] == -3)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyTask(taskId);
    }
}

static void Task_HidePartyStatusSummary_DuringBattle(u8 taskId)
{
    u8 ballIconSpriteIds[PARTY_SIZE];
    s32 i;

    if (--gTasks[taskId].data[15] >= 0)
        SetGpuReg(REG_OFFSET_BLDALPHA, BLDALPHA_BLEND(gTasks[taskId].data[15], 16 - gTasks[taskId].data[15]));
    else if (gTasks[taskId].data[15] == -1)
    {
        u8 summaryBarSpriteId = gTasks[taskId].data[1];

        for (i = 0; i < PARTY_SIZE; i++)
            ballIconSpriteIds[i] = gTasks[taskId].data[3 + i];

        DestroySpriteAndFreeResources(&gSprites[summaryBarSpriteId]);
        DestroySpriteAndFreeResources(&gSprites[ballIconSpriteIds[0]]);

        for (i = 1; i < PARTY_SIZE; i++)
            DestroySprite(&gSprites[ballIconSpriteIds[i]]);
    }
    else if (gTasks[taskId].data[15] == -3)
    {
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        DestroyTask(taskId);
    }
}

static void SpriteCB_PartySummaryBar(struct Sprite *sprite)
{
    if (sprite->x2 != 0)
        sprite->x2 += sprite->data[0];
}

static void SpriteCB_PartySummaryBar_Exit(struct Sprite *sprite)
{
    sprite->data[1] += 32;
    if (sprite->data[0] > 0)
        sprite->x2 += sprite->data[1] >> 4;
    else
        sprite->x2 -= sprite->data[1] >> 4;
    sprite->data[1] &= 0xF;
}

static void SpriteCB_PartySummaryBall_OnBattleStart(struct Sprite *sprite)
{
    bool8 isOpponent;
    u16 speed;

    if (sprite->data[1] > 0)
    {
        sprite->data[1]--;
        return;
    }

    isOpponent = sprite->data[2];
    speed = sprite->data[3];
    speed += 56;
    sprite->data[3] = speed & 0xFFF0;
    if (isOpponent)
    {
        sprite->x2 += speed >> 4;
        if (sprite->x2 > 0)
            sprite->x2 = 0;
    }
    else
    {
        sprite->x2 -= speed >> 4;
        if (sprite->x2 < 0)
            sprite->x2 = 0;
    }

    if (sprite->x2 == 0)
    {
        s8 pan = isOpponent ? SOUND_PAN_ATTACKER : SOUND_PAN_TARGET;

        if (sprite->data[7] != FALSE)
            PlaySE2WithPanning(SE_BALL_TRAY_EXIT, pan);
        else
            PlaySE1WithPanning(SE_BALL_TRAY_BALL, pan);

        sprite->callback = SpriteCallbackDummy;
    }
}

static void SpriteCB_PartySummaryBall_Exit(struct Sprite *sprite)
{
    u8 isOpponent;
    u16 speed;

    if (sprite->data[1] > 0)
    {
        sprite->data[1]--;
        return;
    }

    isOpponent = sprite->data[2];
    speed = sprite->data[3];
    speed += 56;
    sprite->data[3] = speed & 0xFFF0;
    if (isOpponent)
    {
        sprite->x2 += speed >> 4;
    }
    else
    {
        sprite->x2 -= speed >> 4;
    }

    if (sprite->x2 + sprite->x > 248 || sprite->x2 + sprite->x < -8)
    {
        sprite->invisible = 1;
        sprite->callback = SpriteCallbackDummy;
    }
}

static void SpriteCB_PartySummaryBall_OnSwitchout(struct Sprite *sprite)
{
    u8 summaryBarSpriteId = sprite->data[0];
    sprite->x2 = gSprites[summaryBarSpriteId].x2;
    sprite->y2 = gSprites[summaryBarSpriteId].y2;
}

#define HEALTHBOX_TEXT_PREFIX_LENGTH 3

static const u8 sText_HealthboxNickname[] = {EXT_CTRL_CODE_BEGIN, 0x2, 0x2, EOS};

void UpdateNickInHealthbox(u8 healthboxSpriteId, struct Pokemon *mon)
{
    int i;
    u8 glyphIndex;
    u16 glyphCount;
    u8 *ptr;
    u8 *objVram;
    u8 kanaMarkElementId;
    u8 tileOffset = 0;
    u8 gender;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u16 species;

    StringCopy(gDisplayedStringBattle, sText_HealthboxNickname);
    GetMonData(mon, MON_DATA_NICKNAME, nickname);
    StringGet_Nickname(nickname);
    ptr = StringCopy(&gDisplayedStringBattle[3], nickname);

    *ptr++ = EXT_CTRL_CODE_BEGIN;
    *ptr++ = EXT_CTRL_CODE_COLOR;
    gender = GetMonGender(mon);
    species = GetMonData(mon, MON_DATA_SPECIES);

    if (species == SPECIES_NIDORAN_F || species == SPECIES_NIDORAN_M)
    {
        if (StringCompare(nickname, gSpeciesNames[species]) == 0)
            gender = 100;
    }

    if (CheckBattleTypeGhost(mon, gSprites[healthboxSpriteId].sBattlerId)) 
        gender = 100;

    switch (gender)
    {
    case MON_MALE:
        *ptr++ = TEXT_DYNAMIC_COLOR_2;
        *ptr = CHAR_MALE;
        ptr++;
        *ptr = EOS;
        break;
    case MON_FEMALE:
        *ptr++ = TEXT_DYNAMIC_COLOR_1;
        *ptr = CHAR_FEMALE;
        ptr++;
        *ptr = EOS;
        break;
    default:
        *ptr++ = TEXT_DYNAMIC_COLOR_2;
        *ptr = EOS;
        break;
    }

    ptr = gMonSpritesGfxPtr->barFontGfx + 0x520 + (GetBattlerPosition(gSprites[healthboxSpriteId].sBattlerId) * 384);

    glyphCount = StringLength(gDisplayedStringBattle);
    i = glyphCount - 6;
    glyphIndex = 0;
    for (; i < 6; i++, glyphIndex++)
    {
        gDisplayedStringBattle[glyphCount + glyphIndex] = CHAR_SPACE;
        gDisplayedStringBattle[glyphCount + glyphIndex + 1] = EOS;
    }
    glyphCount = StringLength(gDisplayedStringBattle);
    glyphCount -= 6;

    RenderTextHandleBold(ptr, 0, gDisplayedStringBattle, 0, 0, 0, 0, 0);

    for (i = HEALTHBOX_TEXT_PREFIX_LENGTH, glyphIndex = 0; glyphIndex < glyphCount; i++)
    {
        if ((gDisplayedStringBattle[i] >= 55 && gDisplayedStringBattle[i] <= 74) || (gDisplayedStringBattle[i] >= 135 && gDisplayedStringBattle[i] <= 154))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_VOICED;
        }
        else if ((gDisplayedStringBattle[i] >= 75 && gDisplayedStringBattle[i] <= 79) || (gDisplayedStringBattle[i] >= 155 && gDisplayedStringBattle[i] <= 159))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_SEMI_VOICED;
        }
        else
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_NONE;
        }
        CpuCopy32(GetBattleInterfaceGfxPtr(kanaMarkElementId), &ptr[glyphIndex * 0x40], 32);
        glyphIndex++;
    }

    if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER && IsDoubleBattle() == 0)
    {
        for (i = 0; i < glyphCount; i++)
        {
            objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 2 + i + tileOffset) << 5);
            CpuCopy32(ptr, objVram, 32);
            ptr += 0x20;

            objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 10 + i + tileOffset) << 5);
            CpuCopy32(ptr, objVram, 32);
            ptr += 0x20;
        }
    }
    else
    {
        if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER)
            tileOffset = 1;

        for (i = 0; i < glyphCount; i++)
        {
            objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 1 + i + tileOffset) << 5);
            CpuCopy32(ptr, objVram, 32);
            ptr += 0x20;

            objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 9 + i + tileOffset) << 5);
            CpuCopy32(ptr, objVram, 32);
            ptr += 0x20;
        }
    }
}

void TryAddPokeballIconToHealthbox(u8 healthboxSpriteId, bool8 noStatus)
{
    u8 battlerId;
    u16 nationalDexNum;
    u8 healthBarSpriteId;

    if (gBattleTypeFlags & (BATTLE_TYPE_FIRST_BATTLE | BATTLE_TYPE_OLD_MAN_TUTORIAL | BATTLE_TYPE_POKEDUDE))
        return;
    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        return;

    battlerId = gSprites[healthboxSpriteId].sBattlerId;
    if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
        return;

    if (CheckBattleTypeGhost(&(gEnemyParty[gBattlerPartyIndexes[battlerId]]), battlerId))
    {
        return;
    }

    nationalDexNum = SpeciesToNationalPokedexNum(GetMonData(&gEnemyParty[gBattlerPartyIndexes[battlerId]], MON_DATA_SPECIES));
    if (GetSetPokedexFlag(nationalDexNum, FLAG_GET_CAUGHT) == 0)
        return;

    healthBarSpriteId = gSprites[healthboxSpriteId].sHealthBarSpriteId;
    if (noStatus)
    {
        CpuCopy32((void *)GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_BALL_CAUGHT),
                  (void *)(OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 8) << 5)), 32);
    }
    else
    {
        CpuFill32(0, (void *)(OBJ_VRAM0 + ((gSprites[healthBarSpriteId].oam.tileNum + 8) << 5)), 32);
    }
}

static const u16 sPaletteData[] = {RGB(24, 12, 24), RGB(23, 23, 3), RGB(20, 20, 17), RGB(17, 22, 28), RGB(28, 14, 10)};

void UpdateStatusIconInHealthbox(u8 healthboxSpriteId)
{
    u8 battlerId;
    u32 status;
    const u8 *statusGfxPtr;
    s16 tileNumAdder;
    u8 healthBarSpriteId;
    int i;
    u16 pltAdder;
    u8 statusPalId = 0;

    battlerId = gSprites[healthboxSpriteId].sBattlerId;
    healthBarSpriteId = gSprites[healthboxSpriteId].sHealthBarSpriteId;

    if (GetBattlerSide(battlerId) == B_SIDE_PLAYER)
    {
        status = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battlerId]], MON_DATA_STATUS);
        if (IsDoubleBattle() == 0)
            tileNumAdder = 0x1A;
        else
            tileNumAdder = 0x12;
    }
    else
    {
        status = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battlerId]], MON_DATA_STATUS);
        tileNumAdder = 0x11;
    }

    if (status & STATUS1_SLEEP)
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(GetStatusIconForBattlerId(B_INTERFACE_GFX_STATUS_SLP_BATTLER0, battlerId));
        statusPalId = 2;
    }
    else if (status & STATUS1_POISON || status & STATUS1_TOXIC_POISON)
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(GetStatusIconForBattlerId(B_INTERFACE_GFX_STATUS_PSN_BATTLER0, battlerId));
        statusPalId = 0;
    }
    else if (status & STATUS1_BURN)
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(GetStatusIconForBattlerId(B_INTERFACE_GFX_STATUS_BRN_BATTLER0, battlerId));
        statusPalId = 4;
    }
    else if (status & STATUS1_FREEZE)
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(GetStatusIconForBattlerId(B_INTERFACE_GFX_STATUS_FRZ_BATTLER0, battlerId));
        statusPalId = 3;
    }
    else if (status & STATUS1_PARALYSIS)
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(GetStatusIconForBattlerId(B_INTERFACE_GFX_STATUS_PAR_BATTLER0, battlerId));
        statusPalId = 1;
    }
    else
    {
        statusGfxPtr = GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_STATUS_NONE);
        for (i = 0; i < 3; i++)
        {
            CpuCopy32((void *)statusGfxPtr, 
                (void *)((u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + tileNumAdder + i) << 5)), 32);
        }
        if (gBattleSpritesDataPtr->battlerData[battlerId].hpNumbersNoBars == 0)
        {
            CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_HP_BAR_HP_TEXT), 
                (void *)((u8 *)OBJ_VRAM0 + (gSprites[healthBarSpriteId].oam.tileNum << 5)), 64);
        }

        TryAddPokeballIconToHealthbox(healthboxSpriteId, 1);
        return;
    }

    pltAdder = PLTT_ID(gSprites[healthboxSpriteId].oam.paletteNum) + 12 + battlerId;
    FillPalette(sPaletteData[statusPalId], pltAdder + OBJ_PLTT_OFFSET, PLTT_SIZEOF(1));
    CpuCopy16(&gPlttBufferUnfaded[pltAdder + OBJ_PLTT_OFFSET], (void *)(OBJ_PLTT + pltAdder * 2), PLTT_SIZEOF(1));
    CpuCopy32((void *)statusGfxPtr, 
        (void *)(OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + tileNumAdder) << 5)), 96);

    if (IsDoubleBattle() == 1 || GetBattlerSide(battlerId) == B_SIDE_OPPONENT)
    {
        if (gBattleSpritesDataPtr->battlerData[battlerId].hpNumbersNoBars == 0)
        {
            CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_TRANSPARENT), 
                (void *)(0x06010000 + (gSprites[healthBarSpriteId].oam.tileNum << 5)), 32);
            CpuCopy32(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_HP_BAR_LEFT_BORDER), 
                (void *)(0x06010000 + ((gSprites[healthBarSpriteId].oam.tileNum + 1) << 5)), 32);
        }
    }
    TryAddPokeballIconToHealthbox(healthboxSpriteId, 0);
}

static u8 GetStatusIconForBattlerId(u8 statusElementId, u8 battlerId)
{
    u8 ret = statusElementId;

    switch (statusElementId)
    {
    case B_INTERFACE_GFX_STATUS_PSN_BATTLER0:
        if (battlerId == 0)
            ret = B_INTERFACE_GFX_STATUS_PSN_BATTLER0;
        else if (battlerId == 1)
            ret = B_INTERFACE_GFX_STATUS_PSN_BATTLER1;
        else if (battlerId == 2)
            ret = B_INTERFACE_GFX_STATUS_PSN_BATTLER2;
        else
            ret = B_INTERFACE_GFX_STATUS_PSN_BATTLER3;
        break;
    case B_INTERFACE_GFX_STATUS_PAR_BATTLER0:
        if (battlerId == 0)
            ret = B_INTERFACE_GFX_STATUS_PAR_BATTLER0;
        else if (battlerId == 1)
            ret = B_INTERFACE_GFX_STATUS_PAR_BATTLER1;
        else if (battlerId == 2)
            ret = B_INTERFACE_GFX_STATUS_PAR_BATTLER2;
        else
            ret = B_INTERFACE_GFX_STATUS_PAR_BATTLER3;
        break;
    case B_INTERFACE_GFX_STATUS_SLP_BATTLER0:
        if (battlerId == 0)
            ret = B_INTERFACE_GFX_STATUS_SLP_BATTLER0;
        else if (battlerId == 1)
            ret = B_INTERFACE_GFX_STATUS_SLP_BATTLER1;
        else if (battlerId == 2)
            ret = B_INTERFACE_GFX_STATUS_SLP_BATTLER2;
        else
            ret = B_INTERFACE_GFX_STATUS_SLP_BATTLER3;
        break;
    case B_INTERFACE_GFX_STATUS_FRZ_BATTLER0:
        if (battlerId == 0)
            ret = B_INTERFACE_GFX_STATUS_FRZ_BATTLER0;
        else if (battlerId == 1)
            ret = B_INTERFACE_GFX_STATUS_FRZ_BATTLER1;
        else if (battlerId == 2)
            ret = B_INTERFACE_GFX_STATUS_FRZ_BATTLER2;
        else
            ret = B_INTERFACE_GFX_STATUS_FRZ_BATTLER3;
        break;
    case B_INTERFACE_GFX_STATUS_BRN_BATTLER0:
        if (battlerId == 0)
            ret = B_INTERFACE_GFX_STATUS_BRN_BATTLER0;
        else if (battlerId == 1)
            ret = B_INTERFACE_GFX_STATUS_BRN_BATTLER1;
        else if (battlerId == 2)
            ret = B_INTERFACE_GFX_STATUS_BRN_BATTLER2;
        else
            ret = B_INTERFACE_GFX_STATUS_BRN_BATTLER3;
        break;
    }
    return ret;
}

static void UpdateSafariBallsTextOnHealthbox(u8 healthboxSpriteId)
{
    int i;
    u8 glyphIndex;
    u16 glyphCount;
    u8 *barFontGfx;
    u8 *objVram;
    u8 kanaMarkElementId;

    barFontGfx = gMonSpritesGfxPtr->barFontGfx + 0x520 + (GetBattlerPosition(gSprites[healthboxSpriteId].sBattlerId) * 384);
    glyphCount = 7;  // length roughly matches Japanese

    RenderTextHandleBold(barFontGfx, 0, (u8 *)gText_SafariBalls, 0, 0, 0, 0, 0);
    
    for (i = HEALTHBOX_TEXT_PREFIX_LENGTH, glyphIndex = 0; glyphIndex < glyphCount; i++)
    {
        if ((gText_SafariBalls[i] >= 55 && gText_SafariBalls[i] <= 74) || (gText_SafariBalls[i] >= 135 && gText_SafariBalls[i] <= 154))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_VOICED;
        }
        else if ((gText_SafariBalls[i] >= 75 && gText_SafariBalls[i] <= 79) || (gText_SafariBalls[i] >= 155 && gText_SafariBalls[i] <= 159))
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_SEMI_VOICED;
        }
        else
        {
            kanaMarkElementId = B_INTERFACE_GFX_KANA_MARK_NONE;
        }
        
        CpuCopy32(GetBattleInterfaceGfxPtr(kanaMarkElementId), &barFontGfx[glyphIndex * 0x40], 32);
        glyphIndex++;
    }

    for (i = 3; i < glyphCount + 3; i++)
    {
        objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + (i % 8) + (0x40 * (i / 8))) << 5);
        CpuCopy32(barFontGfx, objVram, 32);
        barFontGfx += 0x20;

        objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 8 + (i % 8) + (0x40 * (i / 8))) << 5);
        CpuCopy32(barFontGfx, objVram, 32);
        barFontGfx += 0x20;
    }
}
static void UpdateLeftNoOfBallsTextOnHealthbox(u8 healthboxSpriteId)
{
    int i;
    u16 glyphCount;
    u8 *buffer;
    u8 *objVram;

    buffer = StringCopy(gDisplayedStringBattle, gText_HighlightRed_Left);
    buffer = ConvertIntToDecimalStringN(buffer, gNumSafariBalls, STR_CONV_MODE_RIGHT_ALIGN, 2);
    StringAppend(buffer, gText_HighlightRed);

    buffer = gMonSpritesGfxPtr->barFontGfx + 0x520 + (GetBattlerPosition(gSprites[healthboxSpriteId].sBattlerId) * 384);
    glyphCount = 7;

    RenderTextHandleBold(buffer, 0, gDisplayedStringBattle, 0, 0, 0, 0, 0);
    buffer += 0x20;
    for (i = 4; i < glyphCount + 4; i++)
    {
        objVram = (u8 *)OBJ_VRAM0 + ((gSprites[healthboxSpriteId].oam.tileNum + 0x18 + (i % 8) + (0x40 * (i / 8))) << 5);
        CpuCopy32(buffer, objVram, 32);
        buffer += 0x40;
    }
}

void UpdateHealthboxAttribute(u8 healthboxSpriteId, struct Pokemon *mon, u8 elementId)
{
    u8 battlerId = gSprites[healthboxSpriteId].sBattlerId;

    if (elementId == HEALTHBOX_ALL && !IsDoubleBattle())
        GetBattlerSide(battlerId);

    if (GetBattlerSide(gSprites[healthboxSpriteId].sBattlerId) == B_SIDE_PLAYER)
    {
        if (elementId == HEALTHBOX_LEVEL || elementId == HEALTHBOX_ALL)
            UpdateLvlInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_LEVEL));

        if (elementId == HEALTHBOX_CURRENT_HP || elementId == HEALTHBOX_ALL)
            UpdateHpTextInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_HP), 0);
        if (elementId == HEALTHBOX_MAX_HP || elementId == HEALTHBOX_ALL)
            UpdateHpTextInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_MAX_HP), 1);

        if (elementId == HEALTHBOX_HEALTH_BAR || elementId == HEALTHBOX_ALL)
        {
            LoadBattleBarGfx(0);
            SetBattleBarStruct(battlerId, healthboxSpriteId, GetMonData(mon, MON_DATA_MAX_HP), GetMonData(mon, MON_DATA_HP), 0);
            MoveBattleBar(battlerId, healthboxSpriteId, HEALTH_BAR, 0);
        }
        if (!IsDoubleBattle() && (elementId == HEALTHBOX_EXP_BAR || elementId == HEALTHBOX_ALL))
        {
            u16 species;
            s32 currExpBarValue, maxExpBarValue;
            u8 level;

            LoadBattleBarGfx(3);
            species = GetMonData(mon, MON_DATA_SPECIES);
            level = GetMonData(mon, MON_DATA_LEVEL);
            currExpBarValue = GetMonData(mon, MON_DATA_EXP) - gExperienceTables[gSpeciesInfo[species].growthRate][level];
            maxExpBarValue = gExperienceTables[gSpeciesInfo[species].growthRate][level + 1] - gExperienceTables[gSpeciesInfo[species].growthRate][level];
            SetBattleBarStruct(battlerId, healthboxSpriteId, maxExpBarValue, currExpBarValue, 0);
            MoveBattleBar(battlerId, healthboxSpriteId, EXP_BAR, 0);
        }
        if (elementId == HEALTHBOX_NICK || elementId == HEALTHBOX_ALL)
            UpdateNickInHealthbox(healthboxSpriteId, mon);
        if (elementId == HEALTHBOX_STATUS_ICON || elementId == HEALTHBOX_ALL)
            UpdateStatusIconInHealthbox(healthboxSpriteId);
        if (elementId == HEALTHBOX_SAFARI_ALL_TEXT)
            UpdateSafariBallsTextOnHealthbox(healthboxSpriteId);
        if (elementId == HEALTHBOX_SAFARI_ALL_TEXT || elementId == HEALTHBOX_SAFARI_BALLS_TEXT)
            UpdateLeftNoOfBallsTextOnHealthbox(healthboxSpriteId);
    }
    else
    {
        if (elementId == HEALTHBOX_LEVEL || elementId == HEALTHBOX_ALL)
            UpdateLvlInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_LEVEL));

#if DEBUG
        if (gIsDebugMode == 1)
        {
            if (elementId == HEALTHBOX_CURRENT_HP || elementId == HEALTHBOX_ALL)
                UpdateHpTextInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_HP), HP_CURRENT);
            if (elementId == HEALTHBOX_MAX_HP || elementId == HEALTHBOX_ALL)
                UpdateHpTextInHealthbox(healthboxSpriteId, GetMonData(mon, MON_DATA_MAX_HP), HP_MAX);
        }
#endif
        if (elementId == HEALTHBOX_HEALTH_BAR || elementId == HEALTHBOX_ALL)
        {
            LoadBattleBarGfx(0);
            SetBattleBarStruct(battlerId, healthboxSpriteId, GetMonData(mon, MON_DATA_MAX_HP), GetMonData(mon, MON_DATA_HP), 0);
            MoveBattleBar(battlerId, healthboxSpriteId, HEALTH_BAR, 0);
        }
        if (elementId == HEALTHBOX_NICK || elementId == HEALTHBOX_ALL)
            UpdateNickInHealthbox(healthboxSpriteId, mon);
        if (elementId == HEALTHBOX_STATUS_ICON || elementId == HEALTHBOX_ALL)
            UpdateStatusIconInHealthbox(healthboxSpriteId);
    }
}

s32 MoveBattleBar(u8 battlerId, u8 healthboxSpriteId, u8 whichBar, u8 unused)
{
    s32 currentBarValue;
    u16 increment;

    if (whichBar == HEALTH_BAR)
    {
        currentBarValue = CalcNewBarValue(gBattleSpritesDataPtr->battleBars[battlerId].maxValue,
                               gBattleSpritesDataPtr->battleBars[battlerId].oldValue,
                               gBattleSpritesDataPtr->battleBars[battlerId].receivedValue,
                               &gBattleSpritesDataPtr->battleBars[battlerId].currValue,
                               B_HEALTHBAR_NUM_TILES, 1);
    }
    else
    {
        increment = GetReceivedValueInPixels(gBattleSpritesDataPtr->battleBars[battlerId].oldValue,
                                                gBattleSpritesDataPtr->battleBars[battlerId].receivedValue,
                                                gBattleSpritesDataPtr->battleBars[battlerId].maxValue,
                                                B_EXPBAR_NUM_TILES);
        if (increment == 0)
            increment = 1;
        increment = abs(gBattleSpritesDataPtr->battleBars[battlerId].receivedValue / increment);
        currentBarValue = CalcNewBarValue(gBattleSpritesDataPtr->battleBars[battlerId].maxValue,
                               gBattleSpritesDataPtr->battleBars[battlerId].oldValue,
                               gBattleSpritesDataPtr->battleBars[battlerId].receivedValue,
                               &gBattleSpritesDataPtr->battleBars[battlerId].currValue,
                               B_EXPBAR_NUM_TILES, increment);
    }

    if (whichBar == EXP_BAR || (whichBar == HEALTH_BAR && gBattleSpritesDataPtr->battlerData[battlerId].hpNumbersNoBars == 0))
    {
        MoveBattleBarGraphically(battlerId, whichBar);
    }

    if (currentBarValue == -1)
        gBattleSpritesDataPtr->battleBars[battlerId].currValue = 0;

    return currentBarValue;
}

static void MoveBattleBarGraphically(u8 battlerId, u8 whichBar)
{
    u8 filledPixels[B_HEALTHBAR_NUM_TILES > B_EXPBAR_NUM_TILES ? B_HEALTHBAR_NUM_TILES : B_EXPBAR_NUM_TILES];
    u8 totalFilledPixels, level;
    u8 barElementId;
    u8 i;

    switch (whichBar)
    {
    case HEALTH_BAR:
        totalFilledPixels = CalcBarFilledPixels(gBattleSpritesDataPtr->battleBars[battlerId].maxValue,
                                                gBattleSpritesDataPtr->battleBars[battlerId].oldValue,
                                                gBattleSpritesDataPtr->battleBars[battlerId].receivedValue,
                                                &gBattleSpritesDataPtr->battleBars[battlerId].currValue,
                                                filledPixels,
                                                B_HEALTHBAR_NUM_TILES);

        if (totalFilledPixels > (B_HEALTHBAR_NUM_PIXELS / 2))
            barElementId = B_INTERFACE_GFX_HP_BAR_GREEN;
        else if (totalFilledPixels > 9)
            barElementId = B_INTERFACE_GFX_HP_BAR_YELLOW;
        else
            barElementId = B_INTERFACE_GFX_HP_BAR_RED;

        for (i = 0; i < B_HEALTHBAR_NUM_TILES; i++)
        {
            u8 healthbarSpriteId = gSprites[gBattleSpritesDataPtr->battleBars[battlerId].healthboxSpriteId].sHealthBarSpriteId;
            if (i < 2)
            {
                CpuCopy32((void *)(GetBattleInterfaceGfxPtr(barElementId) + (filledPixels[i] << 5)),
                          (void *)(((gSprites[healthbarSpriteId].oam.tileNum + 2 + i) << 5) + OBJ_VRAM0), 32);
            }
            else
            {
                CpuCopy32((void *)(GetBattleInterfaceGfxPtr(barElementId) + (filledPixels[i] << 5)),
                          (void *)(((gSprites[healthbarSpriteId].oam.tileNum + 4 + i - 2) << 5) + OBJ_VRAM0), 32);
            }
        }
        break;
    case EXP_BAR:
        CalcBarFilledPixels(gBattleSpritesDataPtr->battleBars[battlerId].maxValue,
                            gBattleSpritesDataPtr->battleBars[battlerId].oldValue,
                            gBattleSpritesDataPtr->battleBars[battlerId].receivedValue,
                            &gBattleSpritesDataPtr->battleBars[battlerId].currValue,
                            filledPixels,
                            B_EXPBAR_NUM_TILES);

        level = GetMonData(&gPlayerParty[gBattlerPartyIndexes[battlerId]], MON_DATA_LEVEL);
        if (level == MAX_LEVEL)
        {
            for (i = 0; i < B_EXPBAR_NUM_TILES; i++)
                filledPixels[i] = 0;
        }
        for (i = 0; i < B_EXPBAR_NUM_TILES; i++)
        {
            if (i < 4)
            {
                CpuCopy32((void *)(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_EXP_BAR) + (filledPixels[i] << 5)),
                          (void *)(((gSprites[gBattleSpritesDataPtr->battleBars[battlerId].healthboxSpriteId].oam.tileNum + 0x24 + i) << 5) + OBJ_VRAM0), 32);
            }
            else
            {
                CpuCopy32((void *)(GetBattleInterfaceGfxPtr(B_INTERFACE_GFX_EXP_BAR) + (filledPixels[i] << 5)),
                          (void *)(((gSprites[gBattleSpritesDataPtr->battleBars[battlerId].healthboxSpriteId].oam.tileNum + 0x60 + i - 4) << 5) + OBJ_VRAM0), 32);
            }
        }
        break;
    }
}

static s32 CalcNewBarValue(s32 maxValue, s32 oldValue, s32 receivedValue, s32 *currValue, u8 totalPixels, u16 increment)
{
    s32 ret, newValue;
    totalPixels *= 8;

    if (*currValue == -32768)
    {
        if (maxValue < totalPixels)
            *currValue = Q_24_8(oldValue);
        else
            *currValue = oldValue;
    }

    newValue = oldValue - receivedValue;
    if (newValue < 0)
        newValue = 0;
    else if (newValue > maxValue)
        newValue = maxValue;

    if (maxValue < totalPixels)
    {
        if (newValue == Q_24_8_TO_INT(*currValue) && (*currValue & 0xFF) == 0)
            return -1;
    }
    else
    {
        if (newValue == *currValue)
            return -1;
    }

    if (maxValue < totalPixels)
    {
        s32 incrementInQ = Q_24_8(maxValue) / totalPixels;

        if (receivedValue < 0)
        {
            *currValue += incrementInQ;
            ret = Q_24_8_TO_INT(*currValue);
            if (ret >= newValue)
            {
                *currValue = Q_24_8(newValue);
                ret = newValue;
            }
        }
        else
        {
            *currValue -= incrementInQ;
            ret = Q_24_8_TO_INT(*currValue);

            if ((*currValue & 0xFF) > 0)
                ret++;
            if (ret <= newValue)
            {
                *currValue = Q_24_8(newValue);
                ret = newValue;
            }
        }
    }
    else
    {
        if (receivedValue < 0)
        {
            *currValue += increment;
            if (*currValue > newValue)
                *currValue = newValue;
            ret = *currValue;
        }
        else
        {
            *currValue -= increment;
            if (*currValue < newValue)
                *currValue = newValue;
            ret = *currValue;
        }
    }

    return ret;
}

static u8 CalcBarFilledPixels(s32 maxValue, s32 oldValue, s32 receivedValue, s32 *currValue, u8 *filledPixels, u8 numTiles)
{
    u8 numPixelsToFill, totalFilledPixels, totalPixels;
    u8 i;

    s32 newValue = oldValue - receivedValue;
    if (newValue < 0)
        newValue = 0;
    else if (newValue > maxValue)
        newValue = maxValue;

    totalPixels = numTiles * 8;

    for (i = 0; i < numTiles; i++)
        filledPixels[i] = 0;

    if (maxValue < totalPixels)
        numPixelsToFill = Q_24_8_TO_INT(*currValue * totalPixels / maxValue);
    else
        numPixelsToFill = *currValue * totalPixels / maxValue;

    totalFilledPixels = numPixelsToFill;

    if (numPixelsToFill == 0 && newValue > 0)
    {
        filledPixels[0] = 1;
        totalFilledPixels = 1;
    }
    else
    {
        for (i = 0; i < numTiles; i++)
        {
            if (numPixelsToFill >= 8)
                filledPixels[i] = 8;
            else
            {
                filledPixels[i] = numPixelsToFill;
                break;
            }
            numPixelsToFill -= 8;
        }
    }

    return totalFilledPixels;
}

static s16 UpdateAndDrawHealthbarOntoScreen(struct TestingBar *barInfo, s32 *currValue, u8 bg, u8 x, u8 y)
{
    s16 hpVal;
    hpVal = CalcNewBarValue(barInfo->maxValue, barInfo->oldValue, barInfo->receivedValue, currValue, B_HEALTHBAR_NUM_TILES, 1);
    DrawHealthbarOntoScreen(barInfo, currValue, bg, x, y);
    return hpVal;
}

static s16 CalcNewHealthbarValue(struct TestingBar *barInfo, s32 *currValue)
{
    return CalcNewBarValue(barInfo->maxValue, barInfo->oldValue, barInfo->receivedValue, currValue, B_HEALTHBAR_NUM_TILES, 1);
}

static void DoDrawHealthbarOntoScreen(struct TestingBar *barInfo, s32 *currValue, u8 bg, u8 x, u8 y)
{
    DrawHealthbarOntoScreen(barInfo, currValue, bg, x, y);
}

static void DrawHealthbarOntoScreen(struct TestingBar *barInfo, s32 *currValue, u8 bg, u8 x, u8 y)
{
    u8 filledPixels[B_HEALTHBAR_NUM_TILES];
    u16 tiles[B_HEALTHBAR_NUM_TILES];
    u8 i;

    CalcBarFilledPixels(barInfo->maxValue, barInfo->oldValue, barInfo->receivedValue, currValue, filledPixels, B_HEALTHBAR_NUM_TILES);
    for (i = 0; i < B_HEALTHBAR_NUM_TILES; i++)
    {
        tiles[i] = (barInfo->pal << 12) | (barInfo->tileOffset + filledPixels[i]);
    }

    CopyToBgTilemapBufferRect_ChangePalette(bg, tiles, x, y, B_HEALTHBAR_NUM_TILES, 1, 17);
}

static u8 GetReceivedValueInPixels(s32 oldValue, s32 receivedValue, s32 maxValue, u8 totalPixels)
{
    s32 newVal, result;
    s8 oldToMax, newToMax;

    totalPixels *= 8;
    newVal = oldValue - receivedValue;

    if (newVal < 0)
        newVal = 0;
    else if (newVal > maxValue)
        newVal = maxValue;

    oldToMax = oldValue * totalPixels / maxValue;
    newToMax = newVal * totalPixels / maxValue;
    result = oldToMax - newToMax;

    return abs(result);
}

u8 GetScaledHPFraction(s16 hp, s16 maxhp, u8 scale)
{
    u8 result = hp * scale / maxhp;

    if (result == 0 && hp > 0)
        return 1;

    return result;
}

u8 GetHPBarLevel(s16 hp, s16 maxhp)
{
    u8 result;

    if (hp == maxhp)
        result = HP_BAR_FULL;
    else
    {
        u8 fraction = GetScaledHPFraction(hp, maxhp, B_HEALTHBAR_NUM_PIXELS);
        if (fraction > (B_HEALTHBAR_NUM_PIXELS * 50 / 100))
            result = HP_BAR_GREEN;
        else if (fraction > (B_HEALTHBAR_NUM_PIXELS * 20 / 100))
            result = HP_BAR_YELLOW;
        else if (fraction > 0)
            result = HP_BAR_RED;
        else
            result = HP_BAR_EMPTY;
    }

    return result;
}
