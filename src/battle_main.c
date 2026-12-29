#include "global.h"
#include "gflib.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_ai_script_commands.h"
#include "battle_controllers.h"
#include "battle_interface.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_scripts.h"
#include "battle_setup.h"
#include "berry.h"
#include "data.h"
#include "decompress.h"
#include "event_data.h"
#include "evolution_scene.h"
#include "graphics.h"
#include "help_system.h"
#include "item.h"
#include "link.h"
#include "link_rfu.h"
#include "load_save.h"
#include "m4a.h"
#if DEBUG
#include "overworld.h"
#include "menu.h"
#include "gba/flash_internal.h"
#include "constants/opponents.h"
#include "new_menu_helpers.h"
#include "new_game.h"
#include "save.h"
#endif
#include "party_menu.h"
#include "pokeball.h"
#include "pokedex.h"
#include "quest_log.h"
#include "random.h"
#include "roamer.h"
#include "safari_zone.h"
#include "scanline_effect.h"
#include "task.h"
#include "trig.h"
#include "vs_seeker.h"
#include "util.h"
#include "constants/abilities.h"
#include "constants/battle_move_effects.h"
#include "constants/battle_setup.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/songs.h"
#include "constants/trainers.h"

static void SpriteCB_DebugBattleTransition(struct Sprite *sprite);
static void HandleAction_UseMove(void);
static void HandleAction_Switch(void);
void HandleAction_UseItem(void);
static void HandleAction_Run(void);
static void HandleAction_WatchesCarefully(void);
static void HandleAction_SafariZoneBallThrow(void);
static void HandleAction_ThrowBait(void);
static void HandleAction_ThrowRock(void);
static void HandleAction_SafariZoneRun(void);
static void HandleAction_OldManBallThrow(void);
static void HandleAction_TryFinish(void);
static void HandleAction_NothingIsFainted(void);
static void HandleAction_ActionFinished(void);
static void HandleEndTurn_ContinueBattle(void);
static void HandleEndTurn_BattleWon(void);
static void HandleEndTurn_BattleLost(void);
static void HandleEndTurn_RanFromBattle(void);
static void HandleEndTurn_MonFled(void);
static void HandleEndTurn_FinishBattle(void);
static void CB2_InitBattleInternal(void);
static void CB2_PreInitMultiBattle(void);
static void CB2_HandleStartMultiBattle(void);
static u8 CreateNPCTrainerParty(struct Pokemon *party, u16 trainerNum);
static void CB2_HandleStartBattle(void);
static void BattleMainCB1(void);
static void CB2_QuitPokedudeBattle(void);
static void SpriteCB_DebugBattleTransition_Main(struct Sprite *sprite);
static void CB2_EndLinkBattle(void);
static void EndLinkBattleInSteps(void);
static void SpriteCB_MoveWildMonToRight(struct Sprite *sprite);
static void SpriteCB_WildMonShowHealthbox(struct Sprite *sprite);
static void SpriteCB_Flicker(struct Sprite *sprite);
static void SpriteCB_AnimFaintOpponent(struct Sprite *sprite);
static void SpriteCB_BlinkVisible(struct Sprite *sprite);
static void oac_poke_ally_(struct Sprite *sprite);
static void SpriteCB_Idle(struct Sprite *sprite);
static void SpriteCB_BounceEffect(struct Sprite *sprite);
static void SpriteCB_PlayerThrowUpdate(struct Sprite *sprite);
static void BattleStartClearSetData(void);
static void BattleIntroGetMonsData(void);
static void TurnValuesCleanUp(bool8 var0);
static void SpecialStatusesClear(void);
static void BattleIntroPrepareBackgroundSlide(void);
static void BattleIntroDrawTrainersOrMonsSprites(void);
static void BattleIntroDrawPartySummaryScreens(void);
static void BattleIntroPrintTrainerWantsToBattle(void);
static void BattleIntroPrintWildMonAttacked(void);
static void BattleIntroPrintOpponentSendsOut(void);
static void BattleIntroPrintPlayerSendsOut(void);
static void BattleIntroRecordMonsToDex(void);
static void BattleIntroOpponentSendsOutMonAnimation(void);
static void BattleIntroPlayerSendsOutMonAnimation(void);
static void TryDoEventsBeforeFirstTurn(void);
static void HandleTurnActionSelectionState(void);
static void RunTurnActionsFunctions(void);
void SetActionsAndBattlersTurnOrder(void);
static void CheckFocusPunch_ClearVarsBeforeTurnStarts(void);
static void HandleEndTurn_FinishBattle(void);
static void FreeResetData_ReturnToOvOrDoEvolutions(void);
static void ReturnFromBattleToOverworld(void);
static void TryEvolvePokemon(void);
static void WaitForEvoSceneToFinish(void);

EWRAM_DATA u16 gBattle_BG0_X = 0;
EWRAM_DATA u16 gBattle_BG0_Y = 0;
EWRAM_DATA u16 gBattle_BG1_X = 0;
EWRAM_DATA u16 gBattle_BG1_Y = 0;
EWRAM_DATA u16 gBattle_BG2_X = 0;
EWRAM_DATA u16 gBattle_BG2_Y = 0;
EWRAM_DATA u16 gBattle_BG3_X = 0;
EWRAM_DATA u16 gBattle_BG3_Y = 0;
EWRAM_DATA u16 gBattle_WIN0H = 0;
EWRAM_DATA u16 gBattle_WIN0V = 0;
EWRAM_DATA u16 gBattle_WIN1H = 0;
EWRAM_DATA u16 gBattle_WIN1V = 0;
EWRAM_DATA u8 gDisplayedStringBattle[300] = {0};
EWRAM_DATA u8 gBattleTextBuff1[TEXT_BUFF_ARRAY_COUNT] = {0};
EWRAM_DATA u8 gBattleTextBuff2[TEXT_BUFF_ARRAY_COUNT] = {0};
EWRAM_DATA u8 gBattleTextBuff3[TEXT_BUFF_ARRAY_COUNT] = {0};
// The below array is never intentionally used. However, Brock's
// defeat text (PewterCity_Gym_Text_BrockDefeat) is too long
// for gDisplayedStringBattle and overflows into this array. If it
// is removed (and none of the buffers above are increased in size)
// it will instead overflow into useful data.
static EWRAM_DATA u32 sFlickerArray[21] = {0};
EWRAM_DATA u32 gBattleTypeFlags = 0;
EWRAM_DATA u8 gBattleTerrain = 0;
EWRAM_DATA u32 gUnusedFirstBattleVar1 = 0;
EWRAM_DATA struct MultiBattlePokemonTx gMultiPartnerParty[3] = {0};
EWRAM_DATA u8 *gBattleAnimBgTileBuffer = NULL;
EWRAM_DATA u8 *gBattleAnimBgTilemapBuffer = NULL;
static EWRAM_DATA u16 *sDebugBattleTransitionTilemap = NULL;
#if DEBUG
// The final row follows six party records with five fields each.
enum
{
    DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT = PARTY_SIZE * 5,
    DEBUG_BATTLE_FIELD_RESET,
    DEBUG_BATTLE_FIELD_LOAD,
    DEBUG_BATTLE_FIELD_SAVE,
    DEBUG_BATTLE_FIELD_MODE,
    DEBUG_BATTLE_FIELD_COUNT
};

static EWRAM_DATA u16 *sDebugBattleTilemap = NULL;
EWRAM_DATA u32 gDebugBattleTrainerAiFlags = 0;
EWRAM_DATA u32 gDebugBattleFlags = 0;
EWRAM_DATA s16 gDebugBattlePartyData[2][DEBUG_BATTLE_FIELD_COUNT] = {};
EWRAM_DATA s16 gDebugBattlePartyMoves[2][PARTY_SIZE][MAX_MON_MOVES] = {};
static EWRAM_DATA u8 sReservedDebugBattleData[0x19B] = {};
EWRAM_DATA u8 gDebugBattlePartyEditorSide = 0;
EWRAM_DATA u8 gDebugBattlePartyEditorColumn = 0;
EWRAM_DATA u8 gDebugBattlePartyEditorRow = 0;
EWRAM_DATA u8 gDebugBattlePartyEditorMoveSlot = 0;
static EWRAM_DATA u8 sReservedDebugBattleEditorData[5] = {};
#endif
EWRAM_DATA u8 gBattleBufferA[MAX_BATTLERS_COUNT][0x200] = {0};
EWRAM_DATA u8 gBattleBufferB[MAX_BATTLERS_COUNT][0x200] = {0};
EWRAM_DATA u8 gActiveBattler = 0;
EWRAM_DATA u32 gBattleControllerExecFlags = 0;
EWRAM_DATA u8 gBattlersCount = 0;
EWRAM_DATA u16 gBattlerPartyIndexes[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gBattlerPositions[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gActionsByTurnOrder[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gBattlerByTurnOrder[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gCurrentTurnActionNumber = 0;
EWRAM_DATA u8 gCurrentActionFuncId = 0;
EWRAM_DATA struct BattlePokemon gBattleMons[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gBattlerSpriteIds[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gCurrMovePos = 0;
EWRAM_DATA u8 gChosenMovePos = 0;
EWRAM_DATA u16 gCurrentMove = 0;
EWRAM_DATA u16 gChosenMove = 0;
EWRAM_DATA u16 gCalledMove = 0;
EWRAM_DATA s32 gBattleMoveDamage = 0;
EWRAM_DATA s32 gHpDealt = 0;
EWRAM_DATA s32 gTakenDmg[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLastUsedItem = 0;
EWRAM_DATA u8 gLastUsedAbility = 0;
EWRAM_DATA u8 gBattlerAttacker = 0;
EWRAM_DATA u8 gBattlerTarget = 0;
EWRAM_DATA u8 gBattlerFainted = 0;
EWRAM_DATA u8 gEffectBattler = 0;
EWRAM_DATA u8 gPotentialItemEffectBattler = 0;
EWRAM_DATA u8 gAbsentBattlerFlags = 0;
EWRAM_DATA u8 gCritMultiplier = 0;
EWRAM_DATA u8 gMultiHitCounter = 0;
EWRAM_DATA const u8 *gBattlescriptCurrInstr = NULL;
EWRAM_DATA u32 gUnusedBattleMainVar = 0;
EWRAM_DATA u8 gChosenActionByBattler[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA const u8 *gSelectionBattleScripts[MAX_BATTLERS_COUNT] = {NULL};
EWRAM_DATA u16 gLastPrintedMoves[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLastMoves[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLastLandedMoves[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLastHitByType[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLastResultingMoves[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gLockedMoves[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gLastHitBy[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gChosenMoveByBattler[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gMoveResultFlags = 0;
EWRAM_DATA u32 gHitMarker = 0;
static EWRAM_DATA u8 sUnusedBattlersArray[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gTakenDmgByBattler[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gUnusedFirstBattleVar2 = 0;
EWRAM_DATA u16 gSideStatuses[2] = {0};
EWRAM_DATA struct SideTimer gSideTimers[2] = {0};
EWRAM_DATA u32 gStatuses3[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA struct DisableStruct gDisableStructs[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gPauseCounterBattle = 0;
EWRAM_DATA u16 gPaydayMoney = 0;
EWRAM_DATA u16 gRandomTurnNumber = 0;
EWRAM_DATA u8 gBattleCommunication[BATTLE_COMMUNICATION_ENTRIES_COUNT] = {0};
EWRAM_DATA u8 gBattleOutcome = 0;
EWRAM_DATA struct ProtectStruct gProtectStructs[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA struct SpecialStatus gSpecialStatuses[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u16 gBattleWeather = 0;
EWRAM_DATA struct WishFutureKnock gWishFutureKnock = {0};
EWRAM_DATA u16 gIntroSlideFlags = 0;
EWRAM_DATA u8 gSentPokesToOpponent[2] = {0};
EWRAM_DATA u16 gDynamicBasePower = 0;
EWRAM_DATA u16 gExpShareExp = 0;
EWRAM_DATA struct BattleEnigmaBerry gEnigmaBerries[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA struct BattleScripting gBattleScripting = {0};
EWRAM_DATA struct BattleStruct *gBattleStruct = NULL;
EWRAM_DATA u8 *gLinkBattleSendBuffer = NULL;
EWRAM_DATA u8 *gLinkBattleRecvBuffer = NULL;
EWRAM_DATA struct BattleResources *gBattleResources = NULL;
EWRAM_DATA u8 gActionSelectionCursor[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gMoveSelectionCursor[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gBattlerStatusSummaryTaskId[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA u8 gBattlerInMenuId = 0;
EWRAM_DATA bool8 gDoingBattleAnim = FALSE;
EWRAM_DATA u32 gTransformedPersonalities[MAX_BATTLERS_COUNT] = {0};
EWRAM_DATA struct BattleSpriteData *gBattleSpritesDataPtr = NULL;
EWRAM_DATA struct MonSpritesGfx *gMonSpritesGfxPtr = NULL;
EWRAM_DATA u16 gBattleMovePower = 0;
EWRAM_DATA u16 gMoveToLearn = 0;
EWRAM_DATA u8 gBattleMonForms[MAX_BATTLERS_COUNT] = {0};

void (*gPreBattleCallback1)(void);
void (*gBattleMainFunc)(void);
struct BattleResults gBattleResults;
u8 gLeveledUpInBattle;
void (*gBattlerControllerFuncs[MAX_BATTLERS_COUNT])(void);
u8 gHealthboxSpriteIds[MAX_BATTLERS_COUNT];
u8 gMultiUsePlayerCursor;
u8 gNumberOfMovesToChoose;
u8 gBattleControllerData[MAX_BATTLERS_COUNT];

static const struct ScanlineEffectParams sIntroScanlineParams16Bit =
{
    &REG_BG3HOFS, SCANLINE_EFFECT_DMACNT_16BIT, 1
};

const struct SpriteTemplate gDebugBattleTransitionSprite =
{
    .tileTag = 0,
    .paletteTag = 0,
    .oam = &gDummyOamData,
    .anims = gDummySpriteAnimTable,
    .images = NULL,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_DebugBattleTransition,
};

#if DEBUG
static const u8 sDebugBattleUnused[108] = {0};

// Title battle menu window positions
// Field offset, left, top, maximum, initial value
static const u16 sDebugBattlePartyFieldData[][5] =
{
    {2, 1, 2, NUM_SPECIES - 1, SPECIES_BULBASAUR},
    {18, 10, 2, MAX_LEVEL, 1},
    {24, 14, 2, ITEMS_COUNT - 1, ITEM_NONE},
    {46, 26, 2, 5, 0},
    {48, 28, 2, 2, 0},
    {52, 1, 4, NUM_SPECIES - 1, SPECIES_NONE},
    {68, 10, 4, MAX_LEVEL, 1},
    {74, 14, 4, ITEMS_COUNT - 1, ITEM_NONE},
    {96, 26, 4, 5, 0},
    {98, 28, 4, 2, 0},
    {102, 1, 6, NUM_SPECIES - 1, SPECIES_NONE},
    {118, 10, 6, MAX_LEVEL, 1},
    {124, 14, 6, ITEMS_COUNT - 1, ITEM_NONE},
    {146, 26, 6, 5, 0},
    {148, 28, 6, 2, 0},
    {152, 1, 8, NUM_SPECIES - 1, SPECIES_NONE},
    {168, 10, 8, MAX_LEVEL, 1},
    {174, 14, 8, ITEMS_COUNT - 1, ITEM_NONE},
    {196, 26, 8, 5, 0},
    {198, 28, 8, 2, 0},
    {202, 1, 10, NUM_SPECIES - 1, SPECIES_NONE},
    {218, 10, 10, MAX_LEVEL, 1},
    {224, 14, 10, ITEMS_COUNT - 1, ITEM_NONE},
    {246, 26, 10, 5, 0},
    {248, 28, 10, 2, 0},
    {252, 1, 12, NUM_SPECIES - 1, SPECIES_NONE},
    {268, 10, 12, MAX_LEVEL, 1},
    {274, 14, 12, ITEMS_COUNT - 1, ITEM_NONE},
    {296, 26, 12, 5, 0},
    {298, 28, 12, 2, 0},
    {302, 6, 18, 9, 1},
    {308, 26, 18, 9, 1},
};

static const u16 sDebugBattleMoveFieldData[MAX_MON_MOVES][5] =
{
    {310, 1, 14, MOVES_COUNT - 1, MOVE_POUND},
    {330, 12, 14, MOVES_COUNT - 1, MOVE_NONE},
    {350, 1, 16, MOVES_COUNT - 1, MOVE_NONE},
    {370, 12, 16, MOVES_COUNT - 1, MOVE_NONE},
};

static const u16 sDebugBattleAbilityFieldData[] =
{
    390, 23, 14,
    404, 23, 16,
};

static const u32 sDebugBattleTypeFlags[] =
{
    0,
    BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE,
    BATTLE_TYPE_TRAINER,
    BATTLE_TYPE_TRAINER | BATTLE_TYPE_DOUBLE,
    BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK,
    BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE,
    BATTLE_TYPE_MULTI | BATTLE_TYPE_TRAINER | BATTLE_TYPE_LINK | BATTLE_TYPE_DOUBLE,
    BATTLE_TYPE_OLD_MAN_TUTORIAL,
    BATTLE_TYPE_POKEDUDE,
};

enum
{
    PBLOCK_CLR_NONE,
    PBLOCK_CLR_RED,
    PBLOCK_CLR_BLUE,
    PBLOCK_CLR_PINK,
    PBLOCK_CLR_GREEN,
    PBLOCK_CLR_YELLOW,
    PBLOCK_CLR_PURPLE,
    PBLOCK_CLR_INDIGO,
    PBLOCK_CLR_BROWN,
    PBLOCK_CLR_LITE_BLUE,
    PBLOCK_CLR_OLIVE,
    PBLOCK_CLR_GRAY,
    PBLOCK_CLR_BLACK,
    PBLOCK_CLR_WHITE,
    PBLOCK_CLR_GOLD,
};

static const struct Pokeblock sDebugBattlePokeblocks[] =
{
    {PBLOCK_CLR_RED, 20, 0, 0, 0, 0, 20},
    {PBLOCK_CLR_BLUE, 0, 20, 0, 0, 0, 20},
    {PBLOCK_CLR_PINK, 0, 0, 20, 0, 0, 20},
    {PBLOCK_CLR_GREEN, 0, 0, 0, 20, 0, 20},
    {PBLOCK_CLR_YELLOW, 0, 0, 0, 0, 20, 20},
    {PBLOCK_CLR_PURPLE, 20, 0, 20, 0, 0, 20},
    {PBLOCK_CLR_INDIGO, 0, 20, 0, 20, 0, 20},
    {PBLOCK_CLR_BROWN, 0, 0, 20, 0, 20, 20},
    {PBLOCK_CLR_LITE_BLUE, 20, 0, 0, 20, 0, 20},
    {PBLOCK_CLR_OLIVE, 0, 20, 0, 0, 20, 20},
    {PBLOCK_CLR_GRAY, 0, 2, 0, 2, 2, 0},
    {PBLOCK_CLR_BLACK, 3, 3, 3, 3, 3, 0},
    {PBLOCK_CLR_WHITE, 1, 1, 1, 1, 1, 1},
    {PBLOCK_CLR_GOLD, 20, 0, 0, 0, 0, 20},
    {PBLOCK_CLR_NONE, 0, 0, 0, 0, 0, 0},
};

const u8 gText_DebugBattleNoHeldItem[] = _("--------");
const u8 gDebugBattlePlayerNames[][6] =
{
    _("ジュンイチ"),
    _("ダイゴロウ"),
    _("バレンシア"),
    _("ハルコマチ"),
};
const u8 gText_DebugBattleOtName[6] = _("てつじ");
const u8 gText_DebugBattleRivalName[] = _("グリーン");
const u8 gText_DebugBattleSceneOn[] = _("オン");
const u8 gText_DebugBattleSceneOff[] = _("オフ");
const u8 gText_DebugBattleSoundMono[] = _("モノラル");
const u8 gText_DebugBattleSoundStereo[] = _("ステレオ");

static const u16 sDebugBattlePalette[] =
{
    RGB(31, 31, 31), RGB(9, 9, 9), RGB(31, 0, 0), RGB(0, 31, 0),
    RGB(0, 0, 31), RGB(31, 31, 0), RGB(0, 31, 31), RGB(31, 0, 31),
    RGB(26, 26, 25), RGB(0, 0, 0), RGB(0, 0, 0), RGB(28, 28, 29),
    RGB(31, 31, 31), RGB(19, 25, 31), RGB(15, 23, 28), RGB(31, 31, 31),
};

static const struct BgTemplate sDebugBattleBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 2,
        .mapBaseIndex = 15,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0,
    },
    {
        .bg = 1,
        .charBaseIndex = 0,
        .mapBaseIndex = 8,
        .screenSize = 1,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0,
    },
};

static const struct WindowTemplate sDebugBattleWindowTemplates[] =
{
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 30,
        .height = 20,
        .paletteNum = 15,
        .baseBlock = 8,
    },
    DUMMY_WIN_TEMPLATE
};

static const u8 sText_DebugBattleTest[] = _("テストです");
static const u8 sText_DebugBattleReceived[] = _("うけとったって");
static const u8 sText_DebugBattleLinkError[] = _("せつぞくエラー");

static const struct OamData sDebugBattleOamData =
{
    .affineMode = ST_OAM_AFFINE_DOUBLE,
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64),
};

const s32 gDebugBattlePartyCursorTilemapOffsets[2][DEBUG_BATTLE_FIELD_COUNT] =
{
    {
        0x0C0, 0x0D2, 0x0DA, 0x0F2, 0x0F6,
        0x140, 0x152, 0x15A, 0x172, 0x176,
        0x1C0, 0x1D2, 0x1DA, 0x1F2, 0x1F6,
        0x240, 0x252, 0x25A, 0x272, 0x276,
        0x2C0, 0x2D2, 0x2DA, 0x2F2, 0x2F6,
        0x340, 0x352, 0x35A, 0x372, 0x376,
        0x4C0, 0x4D4, 0x4DE, 0x4E8, 0x4F2,
    },
    {
        0x8C0, 0x8D2, 0x8DA, 0x8F2, 0x8F6,
        0x940, 0x952, 0x95A, 0x972, 0x976,
        0x9C0, 0x9D2, 0x9DA, 0x9F2, 0x9F6,
        0xA40, 0xA52, 0xA5A, 0xA72, 0xA76,
        0xAC0, 0xAD2, 0xADA, 0xAF2, 0xAF6,
        0xB40, 0xB52, 0xB5A, 0xB72, 0xB76,
        0xCC0, 0xCD4, 0xCDE, 0xCE8, 0xCF2,
    },
};

static const u8 sText_DebugBattleCursor[] = _("▶");
static const u8 sText_DebugBattleSpace[] = _(" ");

const s32 gDebugBattleMoveCursorTilemapOffsets[2][MAX_MON_MOVES] =
{
    {
        0x3C0, 0x3D6, 0x440, 0x456,
    },
    {
        0xBC0, 0xBD6, 0xC40, 0xC56,
    },
};
#endif

const struct OamData gOamData_BattlerOpponent =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_NORMAL,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64),
    .x = 0,
    .size = SPRITE_SIZE(64x64),
    .tileNum = 0,
    .priority = 2,
    .paletteNum = 0,
    .affineParam = 0,
};

const struct OamData gOamData_BattlerPlayer =
{
    .y = 0,
    .affineMode = ST_OAM_AFFINE_NORMAL,
    .objMode = ST_OAM_OBJ_NORMAL,
    .bpp = ST_OAM_4BPP,
    .shape = SPRITE_SHAPE(64x64),
    .x = 0,
    .size = SPRITE_SIZE(64x64),
    .tileNum = 0,
    .priority = 2,
    .paletteNum = 2,
    .affineParam = 0,
};

static const union AnimCmd sAnim_Unused[] =
{
    ANIMCMD_FRAME(0, 5),
    ANIMCMD_JUMP(0),
};

static const union AnimCmd *const sAnims_Unused[] =
{
    sAnim_Unused,
};

static const union AffineAnimCmd sAffineAnim_Unused[] =
{
    AFFINEANIMCMD_FRAME(-0x10, 0x0, 0, 4),
    AFFINEANIMCMD_FRAME(0x0, 0x0, 0, 0x3C),
    AFFINEANIMCMD_JUMP(1),
};

static const union AffineAnimCmd *const sAffineAnims_Unused[] =
{
    sAffineAnim_Unused,
};

static const s8 sPlayerThrowXTranslation[] = { -32, -16, -16, -32, -32, 0, 0, 0 };

// format: attacking type, defending type, damage multiplier
// the multiplier is a (decimal) fixed-point number:
// 20 is ×2.0 TYPE_MUL_SUPER_EFFECTIVE
// 10 is ×1.0 TYPE_MUL_NORMAL
// 05 is ×0.5 TYPE_MUL_NOT_EFFECTIVE
// 00 is ×0.0 TYPE_MUL_NO_EFFECT
const u8 gTypeEffectiveness[336] =
{
    TYPE_NORMAL, TYPE_ROCK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_NORMAL, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIRE, TYPE_FIRE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIRE, TYPE_WATER, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIRE, TYPE_GRASS, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIRE, TYPE_ICE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIRE, TYPE_BUG, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIRE, TYPE_ROCK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIRE, TYPE_DRAGON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIRE, TYPE_STEEL, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_WATER, TYPE_FIRE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_WATER, TYPE_WATER, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_WATER, TYPE_GRASS, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_WATER, TYPE_GROUND, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_WATER, TYPE_ROCK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_WATER, TYPE_DRAGON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ELECTRIC, TYPE_WATER, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ELECTRIC, TYPE_ELECTRIC, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ELECTRIC, TYPE_GRASS, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ELECTRIC, TYPE_GROUND, TYPE_MUL_NO_EFFECT,
    TYPE_ELECTRIC, TYPE_FLYING, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ELECTRIC, TYPE_DRAGON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_FIRE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_WATER, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GRASS, TYPE_GRASS, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_POISON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_GROUND, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GRASS, TYPE_FLYING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_BUG, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_ROCK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GRASS, TYPE_DRAGON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GRASS, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ICE, TYPE_WATER, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ICE, TYPE_GRASS, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ICE, TYPE_ICE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ICE, TYPE_GROUND, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ICE, TYPE_FLYING, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ICE, TYPE_DRAGON, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ICE, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ICE, TYPE_FIRE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIGHTING, TYPE_NORMAL, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIGHTING, TYPE_ICE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIGHTING, TYPE_POISON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIGHTING, TYPE_FLYING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIGHTING, TYPE_PSYCHIC, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIGHTING, TYPE_BUG, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FIGHTING, TYPE_ROCK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIGHTING, TYPE_DARK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FIGHTING, TYPE_STEEL, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_POISON, TYPE_GRASS, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_POISON, TYPE_POISON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_POISON, TYPE_GROUND, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_POISON, TYPE_ROCK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_POISON, TYPE_GHOST, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_POISON, TYPE_STEEL, TYPE_MUL_NO_EFFECT,
    TYPE_GROUND, TYPE_FIRE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GROUND, TYPE_ELECTRIC, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GROUND, TYPE_GRASS, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GROUND, TYPE_POISON, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GROUND, TYPE_FLYING, TYPE_MUL_NO_EFFECT,
    TYPE_GROUND, TYPE_BUG, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GROUND, TYPE_ROCK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GROUND, TYPE_STEEL, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FLYING, TYPE_ELECTRIC, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FLYING, TYPE_GRASS, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FLYING, TYPE_FIGHTING, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FLYING, TYPE_BUG, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_FLYING, TYPE_ROCK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FLYING, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_PSYCHIC, TYPE_FIGHTING, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_PSYCHIC, TYPE_POISON, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_PSYCHIC, TYPE_PSYCHIC, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_PSYCHIC, TYPE_DARK, TYPE_MUL_NO_EFFECT,
    TYPE_PSYCHIC, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_FIRE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_GRASS, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_BUG, TYPE_FIGHTING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_POISON, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_FLYING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_PSYCHIC, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_BUG, TYPE_GHOST, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_BUG, TYPE_DARK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_BUG, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ROCK, TYPE_FIRE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ROCK, TYPE_ICE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ROCK, TYPE_FIGHTING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ROCK, TYPE_GROUND, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_ROCK, TYPE_FLYING, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ROCK, TYPE_BUG, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_ROCK, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GHOST, TYPE_NORMAL, TYPE_MUL_NO_EFFECT,
    TYPE_GHOST, TYPE_PSYCHIC, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_GHOST, TYPE_DARK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GHOST, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_GHOST, TYPE_GHOST, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_DRAGON, TYPE_DRAGON, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_DRAGON, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_DARK, TYPE_FIGHTING, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_DARK, TYPE_PSYCHIC, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_DARK, TYPE_GHOST, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_DARK, TYPE_DARK, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_DARK, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_STEEL, TYPE_FIRE, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_STEEL, TYPE_WATER, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_STEEL, TYPE_ELECTRIC, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_STEEL, TYPE_ICE, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_STEEL, TYPE_ROCK, TYPE_MUL_SUPER_EFFECTIVE,
    TYPE_STEEL, TYPE_STEEL, TYPE_MUL_NOT_EFFECTIVE,
    TYPE_FORESIGHT, TYPE_FORESIGHT, TYPE_MUL_NO_EFFECT,
    TYPE_NORMAL, TYPE_GHOST, TYPE_MUL_NO_EFFECT,
    TYPE_FIGHTING, TYPE_GHOST, TYPE_MUL_NO_EFFECT,
    TYPE_ENDTABLE, TYPE_ENDTABLE, TYPE_MUL_NO_EFFECT
};

const u8 gTypeNames[NUMBER_OF_MON_TYPES][TYPE_NAME_LENGTH + 1] =
{
    [TYPE_NORMAL] = _("ノーマル"),
    [TYPE_FIGHTING] = _("かくとう"),
    [TYPE_FLYING] = _("ひこう$"),
    [TYPE_POISON] = _("どく$$"),
    [TYPE_GROUND] = _("じめん$"),
    [TYPE_ROCK] = _("いわ$$"),
    [TYPE_BUG] = _("むし$$"),
    [TYPE_GHOST] = _("ゴースト"),
    [TYPE_STEEL] = _("はがね$"),
    [TYPE_MYSTERY] = _("???$"),
    [TYPE_FIRE] = _("ほのお$"),
    [TYPE_WATER] = _("みず$$"),
    [TYPE_GRASS] = _("くさ$$"),
    [TYPE_ELECTRIC] = _("でんき$"),
    [TYPE_PSYCHIC] = _("エスパー"),
    [TYPE_ICE] = _("こおり$"),
    [TYPE_DRAGON] = _("ドラゴン"),
    [TYPE_DARK] = _("あく$$"),
};

// This is a factor in how much money you get for beating a trainer.
const struct TrainerMoney gTrainerMoneyTable[] =
{
    {TRAINER_CLASS_LEADER, 25},
    {TRAINER_CLASS_ELITE_FOUR, 25},
    {TRAINER_CLASS_PKMN_PROF, 25},
    {TRAINER_CLASS_RIVAL_EARLY, 4},
    {TRAINER_CLASS_RIVAL_LATE, 9},
    {TRAINER_CLASS_CHAMPION, 25},
    {TRAINER_CLASS_YOUNGSTER, 4},
    {TRAINER_CLASS_BUG_CATCHER, 3},
    {TRAINER_CLASS_HIKER, 9},
    {TRAINER_CLASS_BIRD_KEEPER, 6},
    {TRAINER_CLASS_PICNICKER, 5},
    {TRAINER_CLASS_SUPER_NERD, 6},
    {TRAINER_CLASS_FISHERMAN, 9},
    {TRAINER_CLASS_TEAM_ROCKET, 8},
    {TRAINER_CLASS_LASS, 4},
    {TRAINER_CLASS_BEAUTY, 18},
    {TRAINER_CLASS_BLACK_BELT, 6},
    {TRAINER_CLASS_CUE_BALL, 6},
    {TRAINER_CLASS_CHANNELER, 8},
    {TRAINER_CLASS_ROCKER, 6},
    {TRAINER_CLASS_GENTLEMAN, 18},
    {TRAINER_CLASS_BURGLAR, 22},
    {TRAINER_CLASS_SWIMMER_M, 1},
    {TRAINER_CLASS_ENGINEER, 12},
    {TRAINER_CLASS_JUGGLER, 10},
    {TRAINER_CLASS_SAILOR, 8},
    {TRAINER_CLASS_COOLTRAINER, 9},
    {TRAINER_CLASS_POKEMANIAC, 12},
    {TRAINER_CLASS_TAMER, 10},
    {TRAINER_CLASS_CAMPER, 5},
    {TRAINER_CLASS_PSYCHIC, 5},
    {TRAINER_CLASS_BIKER, 5},
    {TRAINER_CLASS_GAMER, 18},
    {TRAINER_CLASS_SCIENTIST, 12},
    {TRAINER_CLASS_CRUSH_GIRL, 6},
    {TRAINER_CLASS_TUBER, 1},
    {TRAINER_CLASS_PKMN_BREEDER, 7},
    {TRAINER_CLASS_PKMN_RANGER, 9},
    {TRAINER_CLASS_AROMA_LADY, 7},
    {TRAINER_CLASS_RUIN_MANIAC, 12},
    {TRAINER_CLASS_LADY, 50},
    {TRAINER_CLASS_PAINTER, 4},
    {TRAINER_CLASS_TWINS, 3},
    {TRAINER_CLASS_YOUNG_COUPLE, 7},
    {TRAINER_CLASS_SIS_AND_BRO, 1},
    {TRAINER_CLASS_COOL_COUPLE, 6},
    {TRAINER_CLASS_CRUSH_KIN, 6},
    {TRAINER_CLASS_SWIMMER_F, 1},
    {TRAINER_CLASS_PLAYER, 1},
    {TRAINER_CLASS_RS_LEADER, 25},
    {TRAINER_CLASS_RS_ELITE_FOUR, 25},
    {TRAINER_CLASS_RS_LASS, 4},
    {TRAINER_CLASS_RS_YOUNGSTER, 4},
    {TRAINER_CLASS_PKMN_TRAINER, 15},
    {TRAINER_CLASS_RS_HIKER, 10},
    {TRAINER_CLASS_RS_BEAUTY, 20},
    {TRAINER_CLASS_RS_FISHERMAN, 10},
    {TRAINER_CLASS_RS_LADY, 50},
    {TRAINER_CLASS_TRIATHLETE, 10},
    {TRAINER_CLASS_TEAM_AQUA, 5},
    {TRAINER_CLASS_RS_TWINS, 3},
    {TRAINER_CLASS_RS_SWIMMER_F, 2},
    {TRAINER_CLASS_RS_BUG_CATCHER, 4},
    {TRAINER_CLASS_SCHOOL_KID, 5},
    {TRAINER_CLASS_RICH_BOY, 50},
    {TRAINER_CLASS_SR_AND_JR, 4},
    {TRAINER_CLASS_RS_BLACK_BELT, 8},
    {TRAINER_CLASS_RS_TUBER_F, 1},
    {TRAINER_CLASS_HEX_MANIAC, 6},
    {TRAINER_CLASS_RS_PKMN_BREEDER, 10},
    {TRAINER_CLASS_TEAM_MAGMA, 5},
    {TRAINER_CLASS_INTERVIEWER, 12},
    {TRAINER_CLASS_RS_TUBER_M, 1},
    {TRAINER_CLASS_RS_YOUNG_COUPLE, 8},
    {TRAINER_CLASS_GUITARIST, 8},
    {TRAINER_CLASS_RS_GENTLEMAN, 20},
    {TRAINER_CLASS_RS_CHAMPION, 50},
    {TRAINER_CLASS_MAGMA_LEADER, 20},
    {TRAINER_CLASS_BATTLE_GIRL, 6},
    {TRAINER_CLASS_RS_SWIMMER_M, 2},
    {TRAINER_CLASS_POKEFAN, 20},
    {TRAINER_CLASS_EXPERT, 10},
    {TRAINER_CLASS_DRAGON_TAMER, 12},
    {TRAINER_CLASS_RS_BIRD_KEEPER, 8},
    {TRAINER_CLASS_NINJA_BOY, 3},
    {TRAINER_CLASS_PARASOL_LADY, 10},
    {TRAINER_CLASS_BUG_MANIAC, 15},
    {TRAINER_CLASS_RS_SAILOR, 8},
    {TRAINER_CLASS_COLLECTOR, 15},
    {TRAINER_CLASS_RS_PKMN_RANGER, 12},
    {TRAINER_CLASS_MAGMA_ADMIN, 10},
    {TRAINER_CLASS_RS_AROMA_LADY, 10},
    {TRAINER_CLASS_RS_RUIN_MANIAC, 15},
    {TRAINER_CLASS_RS_COOLTRAINER, 12},
    {TRAINER_CLASS_RS_POKEMANIAC, 15},
    {TRAINER_CLASS_KINDLER, 8},
    {TRAINER_CLASS_RS_CAMPER, 4},
    {TRAINER_CLASS_RS_PICNICKER, 4},
    {TRAINER_CLASS_RS_PSYCHIC, 6},
    {TRAINER_CLASS_RS_SIS_AND_BRO, 3},
    {TRAINER_CLASS_OLD_COUPLE, 10},
    {TRAINER_CLASS_AQUA_ADMIN, 10},
    {TRAINER_CLASS_AQUA_LEADER, 20},
    {TRAINER_CLASS_BOSS, 25},
    { 0xFF, 5},
};

#include "data/text/abilities.h"

static void (*const sTurnActionsFuncsTable[])(void) =
{
    [B_ACTION_USE_MOVE]               = HandleAction_UseMove,
    [B_ACTION_USE_ITEM]               = HandleAction_UseItem,
    [B_ACTION_SWITCH]                 = HandleAction_Switch,
    [B_ACTION_RUN]                    = HandleAction_Run,
    [B_ACTION_SAFARI_WATCH_CAREFULLY] = HandleAction_WatchesCarefully,
    [B_ACTION_SAFARI_BALL]            = HandleAction_SafariZoneBallThrow,
    [B_ACTION_SAFARI_BAIT]            = HandleAction_ThrowBait,
    [B_ACTION_SAFARI_GO_NEAR]         = HandleAction_ThrowRock,
    [B_ACTION_SAFARI_RUN]             = HandleAction_SafariZoneRun,
    [B_ACTION_OLDMAN_THROW]           = HandleAction_OldManBallThrow,
    [B_ACTION_EXEC_SCRIPT]            = HandleAction_RunBattleScript,
    [B_ACTION_TRY_FINISH]             = HandleAction_TryFinish,
    [B_ACTION_FINISHED]               = HandleAction_ActionFinished,
    [B_ACTION_NOTHING_FAINTED]        = HandleAction_NothingIsFainted,
};

static void (*const sEndTurnFuncsTable[])(void) =
{
    [0]                           = HandleEndTurn_ContinueBattle,
    [B_OUTCOME_WON]               = HandleEndTurn_BattleWon,
    [B_OUTCOME_LOST]              = HandleEndTurn_BattleLost,
    [B_OUTCOME_DREW]              = HandleEndTurn_BattleLost,
    [B_OUTCOME_RAN]               = HandleEndTurn_RanFromBattle,
    [B_OUTCOME_PLAYER_TELEPORTED] = HandleEndTurn_FinishBattle,
    [B_OUTCOME_MON_FLED]          = HandleEndTurn_MonFled,
    [B_OUTCOME_CAUGHT]            = HandleEndTurn_FinishBattle,
    [B_OUTCOME_NO_SAFARI_BALLS]   = HandleEndTurn_FinishBattle,
};

void CB2_InitBattle(void)
{
#if DEBUG
    if (!(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP))
#endif
    {
        MoveSaveBlocks_ResetHeap();
        AllocateBattleResources();
        AllocateBattleSpritesData();
        AllocateMonSpritesGfx();
    }
    if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
    {
        HandleLinkBattleSetup();
        SetMainCallback2(CB2_PreInitMultiBattle);
        gBattleCommunication[MULTIUSE_STATE] = 0;
    }
    else
    {
        CB2_InitBattleInternal();
        if (!(gBattleTypeFlags & BATTLE_TYPE_LINK))
        {
            if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
            {
                if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
                    SetHelpContext(HELPCONTEXT_TRAINER_BATTLE_DOUBLE);
                else
                    SetHelpContext(HELPCONTEXT_TRAINER_BATTLE_SINGLE);
            }
            else if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
            {
                SetHelpContext(HELPCONTEXT_SAFARI_BATTLE);
            }
            else
            {
                SetHelpContext(HELPCONTEXT_WILD_BATTLE);
            }
        }
    }
}

static void CB2_InitBattleInternal(void)
{
    s32 i;

    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);

    CpuFill32(0, (void *)(VRAM), VRAM_SIZE);

    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, DISPLAY_WIDTH);
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(DISPLAY_HEIGHT / 2, DISPLAY_HEIGHT / 2 + 1));
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);

    gBattle_WIN0H = DISPLAY_WIDTH;
    gBattle_WIN0V = WIN_RANGE(DISPLAY_HEIGHT / 2, DISPLAY_HEIGHT / 2 + 1);
    ScanlineEffect_Clear();

    for (i = 0; i < 80; ++i)
    {
        gScanlineEffectRegBuffers[0][i] = 0xF0;
        gScanlineEffectRegBuffers[1][i] = 0xF0;
    }
    for (; i < 160; ++i)
    {
        gScanlineEffectRegBuffers[0][i] = 0xFF10;
        gScanlineEffectRegBuffers[1][i] = 0xFF10;
    }
    ScanlineEffect_SetParams(sIntroScanlineParams16Bit);

    ResetPaletteFade();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;

#if DEBUG
    if (!(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP))
#endif
        gBattleTerrain = BattleSetup_GetTerrainId();

    InitBattleBgsVideo();
    LoadBattleTextboxAndBackground();
    ResetSpriteData();
    ResetTasks();
    DrawBattleEntryBackground();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 4;
    SetVBlankCallback(VBlankCB_Battle);
    SetUpBattleVars();

    if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
        SetMainCallback2(CB2_HandleStartMultiBattle);
    else
        SetMainCallback2(CB2_HandleStartBattle);
    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK)
#if DEBUG
     && !(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP)
#endif
       )
    {
        CreateNPCTrainerParty(&gEnemyParty[0], gTrainerBattleOpponent_A);
        SetWildMonHeldItem();
    }

    gMain.inBattle = TRUE;
    for (i = 0; i < PARTY_SIZE; i++)
        AdjustFriendship(&gPlayerParty[i], FRIENDSHIP_EVENT_LEAGUE_BATTLE);

    gBattleCommunication[MULTIUSE_STATE] = 0;
}

#define BUFFER_PARTY_VS_SCREEN_STATUS(party, flags, i)                    \
    for ((i) = 0; (i) < PARTY_SIZE; (i)++)                                \
    {                                                                     \
        u16 species = GetMonData(&(party)[(i)], MON_DATA_SPECIES_OR_EGG); \
        u16 hp = GetMonData(&(party)[(i)], MON_DATA_HP);                  \
        u32 status = GetMonData(&(party)[(i)], MON_DATA_STATUS);          \
                                                                          \
        if (species == SPECIES_NONE)                                      \
            continue;                                                     \
                                                                          \
        /* Is healthy mon? */                                             \
        if (species != SPECIES_EGG && hp != 0 && status == 0)             \
            (flags) |= 1 << (i) * 2;                                      \
                                                                          \
        if (species == SPECIES_NONE) /* Redundant */                      \
            continue;                                                     \
                                                                          \
        /* Is Egg or statused? */                                         \
        if (hp != 0 && (species == SPECIES_EGG || status != 0))           \
            (flags) |= 2 << (i) * 2;                                      \
                                                                          \
        if (species == SPECIES_NONE) /* Redundant */                      \
            continue;                                                     \
                                                                          \
        /* Is fainted? */                                                 \
        if (species != SPECIES_EGG && hp == 0)                            \
            (flags) |= 3 << (i) * 2;                                      \
    }

// For Vs Screen at link battle start
static void BufferPartyVsScreenHealth_AtStart(void)
{
    u16 flags = 0;
    s32 i;

    BUFFER_PARTY_VS_SCREEN_STATUS(gPlayerParty, flags, i);
    gBattleStruct->multiBuffer.linkBattlerHeader.vsScreenHealthFlagsLo = flags;
    *(&gBattleStruct->multiBuffer.linkBattlerHeader.vsScreenHealthFlagsHi) = flags >> 8;
}

static void SetPlayerBerryDataInBattleStruct(void)
{
    s32 i;
    struct BattleStruct *battleStruct = gBattleStruct;
    struct BattleEnigmaBerry *battleBerry = &battleStruct->multiBuffer.linkBattlerHeader.battleEnigmaBerry;

    if (IsEnigmaBerryValid() == TRUE)
    {
        for (i = 0; i < BERRY_NAME_LENGTH; i++)
            battleBerry->name[i] = gSaveBlock1Ptr->enigmaBerry.berry.name[i];
        battleBerry->name[i] = EOS;
        for (i = 0; i < BERRY_ITEM_EFFECT_COUNT; i++)
            battleBerry->itemEffect[i] = gSaveBlock1Ptr->enigmaBerry.itemEffect[i];
        battleBerry->holdEffect = gSaveBlock1Ptr->enigmaBerry.holdEffect;
        battleBerry->holdEffectParam = gSaveBlock1Ptr->enigmaBerry.holdEffectParam;
    }
    else
    {
        const struct Berry *berryData = GetBerryInfo(ItemIdToBerryType(ITEM_ENIGMA_BERRY));

        for (i = 0; i < BERRY_NAME_LENGTH; i++)
            battleBerry->name[i] = berryData->name[i];
        battleBerry->name[i] = EOS;
        for (i = 0; i < BERRY_ITEM_EFFECT_COUNT; i++)
            battleBerry->itemEffect[i] = 0;
        battleBerry->holdEffect = HOLD_EFFECT_NONE;
        battleBerry->holdEffectParam = 0;
    }
}

static void SetAllPlayersBerryData(void)
{
    s32 i, j;

    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK))
    {
        if (IsEnigmaBerryValid() == TRUE)
        {
            for (i = 0; i < BERRY_NAME_LENGTH; i++)
            {
                gEnigmaBerries[0].name[i] = gSaveBlock1Ptr->enigmaBerry.berry.name[i];
                gEnigmaBerries[2].name[i] = gSaveBlock1Ptr->enigmaBerry.berry.name[i];
            }
            gEnigmaBerries[0].name[i] = EOS;
            gEnigmaBerries[2].name[i] = EOS;

            for (i = 0; i < BERRY_ITEM_EFFECT_COUNT; i++)
            {
                gEnigmaBerries[0].itemEffect[i] = gSaveBlock1Ptr->enigmaBerry.itemEffect[i];
                gEnigmaBerries[2].itemEffect[i] = gSaveBlock1Ptr->enigmaBerry.itemEffect[i];
            }

            gEnigmaBerries[0].holdEffect = gSaveBlock1Ptr->enigmaBerry.holdEffect;
            gEnigmaBerries[2].holdEffect = gSaveBlock1Ptr->enigmaBerry.holdEffect;
            gEnigmaBerries[0].holdEffectParam = gSaveBlock1Ptr->enigmaBerry.holdEffectParam;
            gEnigmaBerries[2].holdEffectParam = gSaveBlock1Ptr->enigmaBerry.holdEffectParam;
        }
        else
        {
            const struct Berry *berryData = GetBerryInfo(ItemIdToBerryType(ITEM_ENIGMA_BERRY));

            for (i = 0; i < BERRY_NAME_LENGTH; i++)
            {
                gEnigmaBerries[0].name[i] = berryData->name[i];
                gEnigmaBerries[2].name[i] = berryData->name[i];
            }
            gEnigmaBerries[0].name[i] = EOS;
            gEnigmaBerries[2].name[i] = EOS;

            for (i = 0; i < BERRY_ITEM_EFFECT_COUNT; i++)
            {
                gEnigmaBerries[0].itemEffect[i] = 0;
                gEnigmaBerries[2].itemEffect[i] = 0;
            }

            gEnigmaBerries[0].holdEffect = HOLD_EFFECT_NONE;
            gEnigmaBerries[2].holdEffect = HOLD_EFFECT_NONE;
            gEnigmaBerries[0].holdEffectParam = 0;
            gEnigmaBerries[2].holdEffectParam = 0;
        }
    }
    else
    {
        s32 numPlayers;
        struct BattleEnigmaBerry *src;
        u8 battlerId;

        if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
        {
            for (i = 0; i < 4; i++)
            {
                src = (struct BattleEnigmaBerry *)(gBlockRecvBuffer[i] + 2);
                battlerId = gLinkPlayers[i].id;
                for (j = 0; j < BERRY_NAME_LENGTH; j++)
                    gEnigmaBerries[battlerId].name[j] = src->name[j];
                gEnigmaBerries[battlerId].name[j] = EOS;
                for (j = 0; j < BERRY_ITEM_EFFECT_COUNT; j++)
                    gEnigmaBerries[battlerId].itemEffect[j] = src->itemEffect[j];
                gEnigmaBerries[battlerId].holdEffect = src->holdEffect;
                gEnigmaBerries[battlerId].holdEffectParam = src->holdEffectParam;
            }
        }
        else
        {
            for (i = 0; i < 2; i++)
            {
                src = (struct BattleEnigmaBerry *)(gBlockRecvBuffer[i] + 2);
                for (j = 0; j < BERRY_NAME_LENGTH; j++)
                {
                    gEnigmaBerries[i].name[j] = src->name[j];
                    gEnigmaBerries[i + 2].name[j] = src->name[j];
                }
                gEnigmaBerries[i].name[j] = EOS;
                gEnigmaBerries[i + 2].name[j] = EOS;
                for (j = 0; j < BERRY_ITEM_EFFECT_COUNT; j++)
                {
                    gEnigmaBerries[i].itemEffect[j] = src->itemEffect[j];
                    gEnigmaBerries[i + 2].itemEffect[j] = src->itemEffect[j];
                }
                gEnigmaBerries[i].holdEffect = src->holdEffect;
                gEnigmaBerries[i + 2].holdEffect = src->holdEffect;
                gEnigmaBerries[i].holdEffectParam = src->holdEffectParam;
                gEnigmaBerries[i + 2].holdEffectParam = src->holdEffectParam;
            }
        }
    }
}

static void LinkBattleComputeBattleTypeFlags(u8 numPlayers, u8 multiPlayerId)
{
    u8 found = 0;

    // If player 1 is playing the minimum version, player 1 is master.
    if (gBlockRecvBuffer[0][0] == 0x100)
    {
        if (multiPlayerId == 0)
            gBattleTypeFlags |= BATTLE_TYPE_IS_MASTER | BATTLE_TYPE_TRAINER;
        else
            gBattleTypeFlags |= BATTLE_TYPE_TRAINER;
        found++;
    }
    if (found == 0)
    {
        // If multiple different versions are being used, player 1 is master.
        s32 i;

        for (i = 0; i < numPlayers; i++)
            if (gBlockRecvBuffer[0][0] != gBlockRecvBuffer[i][0])
                break;
        if (i == numPlayers)
        {
            if (multiPlayerId == 0)
                gBattleTypeFlags |= BATTLE_TYPE_IS_MASTER | BATTLE_TYPE_TRAINER;
            else
                gBattleTypeFlags |= BATTLE_TYPE_TRAINER;
            found++;
        }
        if (found == 0)
        {
            // Lowest index player with the highest game version is master.
            for (i = 0; i < numPlayers; i++)
            {
                if (gBlockRecvBuffer[i][0] == 0x200 && i != multiPlayerId)
                    if (i < multiPlayerId)
                        break;
                if (gBlockRecvBuffer[i][0] > 0x200 && i != multiPlayerId)
                    break;
            }
            if (i == numPlayers)
                gBattleTypeFlags |= BATTLE_TYPE_IS_MASTER | BATTLE_TYPE_TRAINER;
            else
                gBattleTypeFlags |= BATTLE_TYPE_TRAINER;
        }
    }
}

static void CB2_HandleStartBattle(void)
{
    u8 playerMultiplayerId;
    u8 enemyMultiplayerId;
#if DEBUG
    s32 id;
#endif

    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    playerMultiplayerId = GetMultiplayerId();
    gBattleStruct->multiplayerId = playerMultiplayerId;
    enemyMultiplayerId = playerMultiplayerId ^ BIT_SIDE;
    switch (gBattleCommunication[MULTIUSE_STATE])
    {
    case 0:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            ShowBg(0);
            ShowBg(1);
            ShowBg(2);
            ShowBg(3);
            BattleInterfaceSetWindowPals();
            gBattleCommunication[MULTIUSE_STATE] = 1;
        }
        if (gWirelessCommType)
            LoadWirelessStatusIndicatorSpriteGfx();
        break;
    case 1:
        if (gBattleTypeFlags & BATTLE_TYPE_LINK)
        {
            if (gReceivedRemoteLinkPlayers)
            {
                if (IsLinkTaskFinished())
                {
                    // 0x201
                    *(&gBattleStruct->multiBuffer.linkBattlerHeader.versionSignatureLo) = 0;
                    *(&gBattleStruct->multiBuffer.linkBattlerHeader.versionSignatureHi) = 2;
                    BufferPartyVsScreenHealth_AtStart();
                    SetPlayerBerryDataInBattleStruct();
#if DEBUG
                    if (gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP)
                    {
                        for (id = 0; id < 2; id++)
                        {
                            gLinkPlayers[id].id = id;
                            gLinkPlayers[id].linkType = LINKTYPE_BATTLE;
                        }
                    }
#endif
                    SendBlock(BitmaskAllOtherLinkPlayers(), &gBattleStruct->multiBuffer.linkBattlerHeader, sizeof(gBattleStruct->multiBuffer.linkBattlerHeader));
                    gBattleCommunication[MULTIUSE_STATE] = 2;
                }
                if (gWirelessCommType != 0)
#if DEBUG
                    CreateWirelessStatusIndicatorSprite(230, 8);
#else
                    CreateWirelessStatusIndicatorSprite(0, 0);
#endif
            }
        }
        else
        {
            gBattleTypeFlags |= BATTLE_TYPE_IS_MASTER;
            gBattleCommunication[MULTIUSE_STATE] = 15;
            SetAllPlayersBerryData();
        }
        break;
    case 2:
        if ((GetBlockReceivedStatus() & 3) == 3)
        {
            u8 taskId;

            ResetBlockReceivedFlags();
            LinkBattleComputeBattleTypeFlags(2, playerMultiplayerId);
            SetAllPlayersBerryData();
            taskId = CreateTask(InitLinkBattleVsScreen, 0);
            gTasks[taskId].data[1] = 270;
            gTasks[taskId].data[2] = 90;
            gTasks[taskId].data[5] = 0;
            gTasks[taskId].data[3] = gBattleStruct->multiBuffer.linkBattlerHeader.vsScreenHealthFlagsLo | (gBattleStruct->multiBuffer.linkBattlerHeader.vsScreenHealthFlagsHi << 8);
            gTasks[taskId].data[4] = gBlockRecvBuffer[enemyMultiplayerId][1];
            SetDeoxysStats();
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 3:
        if (IsLinkTaskFinished())
        {
            SendBlock(BitmaskAllOtherLinkPlayers(), gPlayerParty, sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 4:
        if ((GetBlockReceivedStatus() & 3) == 3)
        {
            ResetBlockReceivedFlags();
            memcpy(gEnemyParty, gBlockRecvBuffer[enemyMultiplayerId], sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 7:
        if (IsLinkTaskFinished())
        {
            SendBlock(BitmaskAllOtherLinkPlayers(), gPlayerParty + 2, sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 8:
        if ((GetBlockReceivedStatus() & 3) == 3)
        {
            ResetBlockReceivedFlags();
            memcpy(gEnemyParty + 2, gBlockRecvBuffer[enemyMultiplayerId], sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 11:
        if (IsLinkTaskFinished())
        {
            SendBlock(BitmaskAllOtherLinkPlayers(), gPlayerParty + 4, sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 12:
        if ((GetBlockReceivedStatus() & 3) == 3)
        {
            ResetBlockReceivedFlags();
            memcpy(gEnemyParty + 4, gBlockRecvBuffer[enemyMultiplayerId], sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 15:
        InitBattleControllers();
        gBattleCommunication[MULTIUSE_STATE]++;
        gBattleCommunication[SPRITES_INIT_STATE1] = 0;
        gBattleCommunication[SPRITES_INIT_STATE2] = 0;
        break;
    case 16:
        if (BattleInitAllSprites(&gBattleCommunication[SPRITES_INIT_STATE1], &gBattleCommunication[SPRITES_INIT_STATE2]))
        {
            gPreBattleCallback1 = gMain.callback1;
            gMain.callback1 = BattleMainCB1;
            SetMainCallback2(BattleMainCB2);
            if (gBattleTypeFlags & BATTLE_TYPE_LINK)
            {
                gBattleTypeFlags |= BATTLE_TYPE_LINK_IN_BATTLE;
            }
        }
        break;
    case 5:
    case 9:
    case 13:
        gBattleCommunication[MULTIUSE_STATE]++;
        gBattleCommunication[1] = 1;
    case 6:
    case 10:
    case 14:
        if (--gBattleCommunication[1] == 0)
            gBattleCommunication[MULTIUSE_STATE]++;
        break;
    }
}

static void PrepareOwnMultiPartnerBuffer(void)
{
    s32 i;
    u8 *nick;

    for (i = 0; i < 3; i++)
    {
        gMultiPartnerParty[i].species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES);
        gMultiPartnerParty[i].heldItem = GetMonData(&gPlayerParty[i], MON_DATA_HELD_ITEM);
        nick = gMultiPartnerParty[i].nickname;
        GetMonData(&gPlayerParty[i], MON_DATA_NICKNAME, nick);
        gMultiPartnerParty[i].level = GetMonData(&gPlayerParty[i], MON_DATA_LEVEL);
        gMultiPartnerParty[i].hp = GetMonData(&gPlayerParty[i], MON_DATA_HP);
        gMultiPartnerParty[i].maxhp = GetMonData(&gPlayerParty[i], MON_DATA_MAX_HP);
        gMultiPartnerParty[i].status = GetMonData(&gPlayerParty[i], MON_DATA_STATUS);
        gMultiPartnerParty[i].personality = GetMonData(&gPlayerParty[i], MON_DATA_PERSONALITY);
        gMultiPartnerParty[i].gender = GetMonGender(&gPlayerParty[i]);
    }
    memcpy(gBattleStruct->multiBuffer.multiBattleMons, gMultiPartnerParty, sizeof(gMultiPartnerParty));
}

static void CB2_PreInitMultiBattle(void)
{
    s32 i;
    u8 playerMultiplierId;
    u8 r4 = 0xF;
    u16 *savedBattleTypeFlags;
    void (**savedCallback)(void);

    playerMultiplierId = GetMultiplayerId();
    gBattleStruct->multiplayerId = playerMultiplierId;
    savedCallback = &gBattleStruct->savedCallback;
    savedBattleTypeFlags = &gBattleStruct->savedBattleTypeFlags;

    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    switch (gBattleCommunication[MULTIUSE_STATE])
    {
    case 0:
        if (gReceivedRemoteLinkPlayers)
        {
#if DEBUG
            if (gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP)
            {
                for (i = 0; i < MAX_LINK_PLAYERS; i++)
                {
                    gLinkPlayers[i].id = i;
                    gLinkPlayers[i].linkType = LINKTYPE_BATTLE;
                }
            }
#endif
            if (IsLinkTaskFinished())
            {
                PrepareOwnMultiPartnerBuffer();
                SendBlock(BitmaskAllOtherLinkPlayers(), gBattleStruct->multiBuffer.multiBattleMons, sizeof(gBattleStruct->multiBuffer.multiBattleMons));
                gBattleCommunication[MULTIUSE_STATE]++;
            }
        }
        break;
    case 1:
        if ((GetBlockReceivedStatus() & r4) == r4)
        {
            ResetBlockReceivedFlags();
            for (i = 0; i < 4; i++)
            {
                if (i == playerMultiplierId)
                    continue;
                if ((!(gLinkPlayers[i].id & 1) && !(gLinkPlayers[playerMultiplierId].id & 1))
                 || (gLinkPlayers[i].id & 1 && gLinkPlayers[playerMultiplierId].id & 1))
                    memcpy(gMultiPartnerParty, gBlockRecvBuffer[i], sizeof(gMultiPartnerParty));
            }
            gBattleCommunication[MULTIUSE_STATE]++;
            *savedCallback = gMain.savedCallback;
            *savedBattleTypeFlags = gBattleTypeFlags;
            gMain.savedCallback = CB2_PreInitMultiBattle;
            ShowPartyMenuToShowcaseMultiBattleParty();
        }
        break;
    case 2:
#if REVISION >= 0xA
        if (IsLinkTaskFinished() && !gPaletteFade.active)
#else
        if (!gPaletteFade.active)
#endif
        {
            gBattleCommunication[MULTIUSE_STATE]++;
            if (gWirelessCommType)
                SetLinkStandbyCallback();
            else
                SetCloseLinkCallback();
        }
        break;
    case 3:
        if (gWirelessCommType)
        {
            if (IsLinkRfuTaskFinished())
            {
                gBattleTypeFlags = *savedBattleTypeFlags;
                gMain.savedCallback = *savedCallback;
                SetMainCallback2(CB2_InitBattleInternal);
            }
        }
        else if (!gReceivedRemoteLinkPlayers)
        {
            gBattleTypeFlags = *savedBattleTypeFlags;
            gMain.savedCallback = *savedCallback;
            SetMainCallback2(CB2_InitBattleInternal);
        }
        break;
    }
}

static void CB2_HandleStartMultiBattle(void)
{
    u8 playerMultiplayerId;
    s32 id;
    u8 taskId;

    playerMultiplayerId = GetMultiplayerId();
    gBattleStruct->multiplayerId = playerMultiplayerId;
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    switch (gBattleCommunication[MULTIUSE_STATE])
    {
    case 0:
        if (!IsDma3ManagerBusyWithBgCopy())
        {
            ShowBg(0);
            ShowBg(1);
            ShowBg(2);
            ShowBg(3);
            BattleInterfaceSetWindowPals();
            gBattleCommunication[MULTIUSE_STATE] = 1;
        }
        if (gWirelessCommType)
            LoadWirelessStatusIndicatorSpriteGfx();
        break;
    case 1:
        if (gReceivedRemoteLinkPlayers)
        {
#if DEBUG
            if (gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP)
            {
                for (id = 0; id < MAX_LINK_PLAYERS; id++)
                {
                    gLinkPlayers[id].id = id;
                    gLinkPlayers[id].linkType = LINKTYPE_BATTLE;
                }
            }
#endif
            if (IsLinkTaskFinished())
            {
                // 0x201
                *(&gBattleStruct->multiBuffer.linkBattlerHeader.versionSignatureLo) = 0;
                *(&gBattleStruct->multiBuffer.linkBattlerHeader.versionSignatureHi) = 2;
                BufferPartyVsScreenHealth_AtStart();
                SetPlayerBerryDataInBattleStruct();
                SendBlock(BitmaskAllOtherLinkPlayers(), &gBattleStruct->multiBuffer.linkBattlerHeader, sizeof(gBattleStruct->multiBuffer.linkBattlerHeader));
                gBattleCommunication[MULTIUSE_STATE]++;
            }
            if (gWirelessCommType)
#if DEBUG
                CreateWirelessStatusIndicatorSprite(230, 8);
#else
                CreateWirelessStatusIndicatorSprite(0, 0);
#endif
        }
        break;
    case 2:
        if ((GetBlockReceivedStatus() & 0xF) == 0xF)
        {
            ResetBlockReceivedFlags();
            LinkBattleComputeBattleTypeFlags(4, playerMultiplayerId);
            SetAllPlayersBerryData();
            SetDeoxysStats();
            memcpy(gDecompressionBuffer, gPlayerParty, sizeof(struct Pokemon) * 3);
            taskId = CreateTask(InitLinkBattleVsScreen, 0);
            gTasks[taskId].data[1] = 270;
            gTasks[taskId].data[2] = 90;
            gTasks[taskId].data[5] = 0;
            gTasks[taskId].data[3] = 0;
            gTasks[taskId].data[4] = 0;
            for (id = 0; id < MAX_LINK_PLAYERS; ++id)
            {
                switch (gLinkPlayers[id].id)
                {
                case 0:
                    gTasks[taskId].data[3] |= gBlockRecvBuffer[id][1] & 0x3F;
                    break;
                case 1:
                    gTasks[taskId].data[4] |= gBlockRecvBuffer[id][1] & 0x3F;
                    break;
                case 2:
                    gTasks[taskId].data[3] |= (gBlockRecvBuffer[id][1] & 0x3F) << 6;
                    break;
                case 3:
                    gTasks[taskId].data[4] |= (gBlockRecvBuffer[id][1] & 0x3F) << 6;
                    break;
                }
            }
            ZeroPlayerPartyMons();
            ZeroEnemyPartyMons();
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        else
        {
            break;
        }
        // fall through
    case 3:
        if (IsLinkTaskFinished())
        {
            SendBlock(BitmaskAllOtherLinkPlayers(), gDecompressionBuffer, sizeof(struct Pokemon) * 2);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 4:
        if ((GetBlockReceivedStatus() & 0xF) == 0xF)
        {
            ResetBlockReceivedFlags();
            for (id = 0; id < MAX_LINK_PLAYERS; ++id)
            {
                if (id == playerMultiplayerId)
                {
                    switch (gLinkPlayers[id].id)
                    {
                    case 0:
                    case 3:
                        memcpy(gPlayerParty, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                        break;
                    case 1:
                    case 2:
                        memcpy(gPlayerParty + 3, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                        break;
                    }
                }
                else
                {
                    if ((!(gLinkPlayers[id].id & 1) && !(gLinkPlayers[playerMultiplayerId].id & 1))
                     || ((gLinkPlayers[id].id & 1) && (gLinkPlayers[playerMultiplayerId].id & 1)))
                    {
                        switch (gLinkPlayers[id].id)
                        {
                        case 0:
                        case 3:
                            memcpy(gPlayerParty, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                            break;
                        case 1:
                        case 2:
                            memcpy(gPlayerParty + 3, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                            break;
                        }
                    }
                    else
                    {
                        switch (gLinkPlayers[id].id)
                        {
                        case 0:
                        case 3:
                            memcpy(gEnemyParty, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                            break;
                        case 1:
                        case 2:
                            memcpy(gEnemyParty + 3, gBlockRecvBuffer[id], sizeof(struct Pokemon) * 2);
                            break;
                        }
                    }
                }
            }
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 7:
        if (IsLinkTaskFinished())
        {
            SendBlock(BitmaskAllOtherLinkPlayers(), gDecompressionBuffer + sizeof(struct Pokemon) * 2, sizeof(struct Pokemon));
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 8:
        if ((GetBlockReceivedStatus() & 0xF) == 0xF)
        {
            ResetBlockReceivedFlags();
            for (id = 0; id < MAX_LINK_PLAYERS; ++id)
            {
                if (id == playerMultiplayerId)
                {
                    switch (gLinkPlayers[id].id)
                    {
                    case 0:
                    case 3:
                        memcpy(gPlayerParty + 2, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                        break;
                    case 1:
                    case 2:
                        memcpy(gPlayerParty + 5, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                        break;
                    }
                }
                else
                {
                    if ((!(gLinkPlayers[id].id & 1) && !(gLinkPlayers[playerMultiplayerId].id & 1))
                     || ((gLinkPlayers[id].id & 1) && (gLinkPlayers[playerMultiplayerId].id & 1)))
                    {
                        switch (gLinkPlayers[id].id)
                        {
                        case 0:
                        case 3:
                            memcpy(gPlayerParty + 2, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                            break;
                        case 1:
                        case 2:
                            memcpy(gPlayerParty + 5, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                            break;
                        }
                    }
                    else
                    {
                        switch (gLinkPlayers[id].id)
                        {
                        case 0:
                        case 3:
                            memcpy(gEnemyParty + 2, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                            break;
                        case 1:
                        case 2:
                            memcpy(gEnemyParty + 5, gBlockRecvBuffer[id], sizeof(struct Pokemon));
                            break;
                        }
                    }
                }
            }
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 11:
        InitBattleControllers();
        gBattleCommunication[MULTIUSE_STATE]++;
        gBattleCommunication[SPRITES_INIT_STATE1] = 0;
        gBattleCommunication[SPRITES_INIT_STATE2] = 0;
        break;
    case 12:
        if (BattleInitAllSprites(&gBattleCommunication[SPRITES_INIT_STATE1], &gBattleCommunication[SPRITES_INIT_STATE2]))
        {
            gPreBattleCallback1 = gMain.callback1;
            gMain.callback1 = BattleMainCB1;
            SetMainCallback2(BattleMainCB2);
            if (gBattleTypeFlags & BATTLE_TYPE_LINK)
                gBattleTypeFlags |= BATTLE_TYPE_LINK_IN_BATTLE;
        }
        break;
    case 5:
    case 9:
        ++gBattleCommunication[0];
        gBattleCommunication[SPRITES_INIT_STATE1] = 1;
        // fall through
    case 6:
    case 10:
        if (--gBattleCommunication[SPRITES_INIT_STATE1] == 0)
            ++gBattleCommunication[0];
        break;
    }
}

void BattleMainCB2(void)
{
    AnimateSprites();
    BuildOamBuffer();

#if DEBUG
    if (JOY_HELD(R_BUTTON | SELECT_BUTTON) == (R_BUTTON | SELECT_BUTTON))
    {
        gSpecialVar_Result = gBattleOutcome = B_OUTCOME_WON;
        gMain.inBattle = FALSE;
        gScanlineEffect.state = 3;
        gMain.callback1 = gPreBattleCallback1;
        ZeroEnemyPartyMons();
        m4aSongNumStop(SE_LOW_HEALTH);
        if (!(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP))
        {
            FreeMonSpritesGfx();
            FreeBattleSpritesData();
            FreeBattleResources();
            FreeAllWindowBuffers();
        }
        if (gBattleTypeFlags & BATTLE_TYPE_LINK)
            SetMainCallback2(CB2_ReturnToFieldFromMultiplayer);
        else
            SetMainCallback2(gMain.savedCallback);
    }
#endif

    RunTextPrinters();
    UpdatePaletteFade();
    RunTasks();

    if (JOY_HELD(B_BUTTON) && gBattleTypeFlags & BATTLE_TYPE_POKEDUDE)
    {
        gSpecialVar_Result = gBattleOutcome = B_OUTCOME_DREW;
        ResetPaletteFadeControl();
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_QuitPokedudeBattle);
    }
}

void FreeRestoreBattleData(void)
{
    gMain.callback1 = gPreBattleCallback1;
    gScanlineEffect.state = 3;
    gMain.inBattle = FALSE;
    ZeroEnemyPartyMons();
    m4aSongNumStop(SE_LOW_HEALTH);
    FreeMonSpritesGfx();
    FreeBattleSpritesData();
    FreeBattleResources();
}

static void CB2_QuitPokedudeBattle(void)
{
    UpdatePaletteFade();
    if (!gPaletteFade.active)
    {
        FreeRestoreBattleData();
        FreeAllWindowBuffers();
        SetMainCallback2(gMain.savedCallback);
    }
}

static void SpriteCB_DebugBattleTransition(struct Sprite *sprite)
{
    sprite->data[0] = 0;
    sprite->callback = SpriteCB_DebugBattleTransition_Main;
}

static void SpriteCB_DebugBattleTransition_Main(struct Sprite *sprite)
{
    switch (sprite->data[0])
    {
    case 0:
        sDebugBattleTransitionTilemap = AllocZeroed(0x1000);
        ++sprite->data[0];
        sprite->data[1] = 0;
        sprite->data[2] = 0x281;
        sprite->data[3] = 0;
        sprite->data[4] = 1;
        // fall through
    case 1:
        if (--sprite->data[4] == 0)
        {
            s32 i, r2, r0;

            sprite->data[4] = 2;
            r2 = sprite->data[1] + sprite->data[3] * 32;
            r0 = sprite->data[2] - sprite->data[3] * 32;
            for (i = 0; i <= 29; i += 2)
            {
                *(&sDebugBattleTransitionTilemap[r2] + i) = 0x3D;
                *(&sDebugBattleTransitionTilemap[r0] + i) = 0x3D;
            }
            if (++sprite->data[3] == 21)
            {
                ++sprite->data[0];
                sprite->data[1] = 32;
            }
        }
        break;
    case 2:
        if (--sprite->data[1] == 20)
        {
            if (sDebugBattleTransitionTilemap != NULL)
            {
                memset(sDebugBattleTransitionTilemap, 0, 0x1000);
                FREE_AND_SET_NULL(sDebugBattleTransitionTilemap);
            }
            SetMainCallback2(CB2_InitBattle);
        }
        break;
    }
}

static u8 CreateNPCTrainerParty(struct Pokemon *party, u16 trainerNum)
{
    u32 nameHash = 0;
    s32 i;
    u32 personalityValue;
    u8 fixedIV;
    s32 j;

    if (trainerNum == TRAINER_SECRET_BASE)
        return 0;

    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER
     && !(gBattleTypeFlags & (BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_EREADER_TRAINER | BATTLE_TYPE_TRAINER_TOWER)))
    {
        ZeroEnemyPartyMons();
        for (i = 0; i < gTrainers[trainerNum].partySize; i++)
        {

            if (gTrainers[trainerNum].doubleBattle == TRUE)
                personalityValue = 0x80;
            else if (gTrainers[trainerNum].encounterMusic_gender & F_TRAINER_FEMALE)
                personalityValue = 0x78; // Use personality more likely to result in a female Pokémon
            else
                personalityValue = 0x88; // Use personality more likely to result in a male Pokémon

            for (j = 0; gTrainers[trainerNum].trainerName[j] != EOS; j++)
                nameHash += gTrainers[trainerNum].trainerName[j];

            switch (gTrainers[trainerNum].partyFlags)
            {
            case 0:
            {
                const struct TrainerMonNoItemDefaultMoves *partyData = gTrainers[trainerNum].party.NoItemDefaultMoves;

                for (j = 0; gSpeciesNames[partyData[i].species][j] != EOS; j++)
                    nameHash += gSpeciesNames[partyData[i].species][j];

                personalityValue += nameHash << 8;
                fixedIV = partyData[i].iv * MAX_PER_STAT_IVS / 255;
                CreateMon(&party[i], partyData[i].species, partyData[i].lvl, fixedIV, TRUE, personalityValue, OT_ID_RANDOM_NO_SHINY, 0);
                break;
            }
            case F_TRAINER_PARTY_CUSTOM_MOVESET:
            {
                const struct TrainerMonNoItemCustomMoves *partyData = gTrainers[trainerNum].party.NoItemCustomMoves;

                for (j = 0; gSpeciesNames[partyData[i].species][j] != EOS; j++)
                    nameHash += gSpeciesNames[partyData[i].species][j];

                personalityValue += nameHash << 8;
                fixedIV = partyData[i].iv * MAX_PER_STAT_IVS / 255;
                CreateMon(&party[i], partyData[i].species, partyData[i].lvl, fixedIV, TRUE, personalityValue, OT_ID_RANDOM_NO_SHINY, 0);

                for (j = 0; j < MAX_MON_MOVES; j++)
                {
                    SetMonData(&party[i], MON_DATA_MOVE1 + j, &partyData[i].moves[j]);
                    SetMonData(&party[i], MON_DATA_PP1 + j, &gBattleMoves[partyData[i].moves[j]].pp);
                }
                break;
            }
            case F_TRAINER_PARTY_HELD_ITEM:
            {
                const struct TrainerMonItemDefaultMoves *partyData = gTrainers[trainerNum].party.ItemDefaultMoves;

                for (j = 0; gSpeciesNames[partyData[i].species][j] != EOS; j++)
                    nameHash += gSpeciesNames[partyData[i].species][j];

                personalityValue += nameHash << 8;
                fixedIV = partyData[i].iv * MAX_PER_STAT_IVS / 255;
                CreateMon(&party[i], partyData[i].species, partyData[i].lvl, fixedIV, TRUE, personalityValue, OT_ID_RANDOM_NO_SHINY, 0);

                SetMonData(&party[i], MON_DATA_HELD_ITEM, &partyData[i].heldItem);
                break;
            }
            case F_TRAINER_PARTY_CUSTOM_MOVESET | F_TRAINER_PARTY_HELD_ITEM:
            {
                const struct TrainerMonItemCustomMoves *partyData = gTrainers[trainerNum].party.ItemCustomMoves;

                for (j = 0; gSpeciesNames[partyData[i].species][j] != EOS; j++)
                    nameHash += gSpeciesNames[partyData[i].species][j];

                personalityValue += nameHash << 8;
                fixedIV = partyData[i].iv * MAX_PER_STAT_IVS / 255;
                CreateMon(&party[i], partyData[i].species, partyData[i].lvl, fixedIV, TRUE, personalityValue, OT_ID_RANDOM_NO_SHINY, 0);
                SetMonData(&party[i], MON_DATA_HELD_ITEM, &partyData[i].heldItem);

                for (j = 0; j < MAX_MON_MOVES; j++)
                {
                    SetMonData(&party[i], MON_DATA_MOVE1 + j, &partyData[i].moves[j]);
                    SetMonData(&party[i], MON_DATA_PP1 + j, &gBattleMoves[partyData[i].moves[j]].pp);
                }
                break;
            }
            }
        }

        gBattleTypeFlags |= gTrainers[trainerNum].doubleBattle;
    }

    return gTrainers[trainerNum].partySize;
}

// Unused
static void HBlankCB_Battle(void)
{
    if (REG_VCOUNT < DISPLAY_HEIGHT && REG_VCOUNT >= 111)
        REG_BG0CNT = BGCNT_PRIORITY(0) | BGCNT_CHARBASE(0) | BGCNT_SCREENBASE(24) | BGCNT_16COLOR | BGCNT_TXT256x512;
}

void VBlankCB_Battle(void)
{
    // Change gRngSeed every vblank.
    Random();

    SetGpuReg(REG_OFFSET_BG0HOFS, gBattle_BG0_X);
    SetGpuReg(REG_OFFSET_BG0VOFS, gBattle_BG0_Y);
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
    SetGpuReg(REG_OFFSET_BG2HOFS, gBattle_BG2_X);
    SetGpuReg(REG_OFFSET_BG2VOFS, gBattle_BG2_Y);
    SetGpuReg(REG_OFFSET_BG3HOFS, gBattle_BG3_X);
    SetGpuReg(REG_OFFSET_BG3VOFS, gBattle_BG3_Y);
    SetGpuReg(REG_OFFSET_WIN0H, gBattle_WIN0H);
    SetGpuReg(REG_OFFSET_WIN0V, gBattle_WIN0V);
    SetGpuReg(REG_OFFSET_WIN1H, gBattle_WIN1H);
    SetGpuReg(REG_OFFSET_WIN1V, gBattle_WIN1V);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

void SpriteCB_VsLetterDummy(struct Sprite *sprite)
{

}

static void SpriteCB_VsLetter(struct Sprite *sprite)
{
    if (sprite->data[0] != 0)
        sprite->x = sprite->data[1] + ((sprite->data[2] & 0xFF00) >> 8);
    else
        sprite->x = sprite->data[1] - ((sprite->data[2] & 0xFF00) >> 8);

    sprite->data[2] += 0x180;

    if (sprite->affineAnimEnded)
    {
        FreeSpriteTilesByTag(ANIM_SPRITES_START);
        FreeSpritePaletteByTag(ANIM_SPRITES_START);
        FreeSpriteOamMatrix(sprite);
        DestroySprite(sprite);
    }
}

void SpriteCB_VsLetterInit(struct Sprite *sprite)
{
    StartSpriteAffineAnim(sprite, 1);
    sprite->callback = SpriteCB_VsLetter;
    PlaySE(SE_MUGSHOT);
}

static void BufferPartyVsScreenHealth_AtEnd(u8 taskId)
{
    struct Pokemon *party1 = NULL;
    struct Pokemon *party2 = NULL;
    u8 multiplayerId = gBattleStruct->multiplayerId;
    u32 flags;
    s32 i;

    if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
    {
        switch (gLinkPlayers[multiplayerId].id)
        {
        case 0:
        case 2:
            party1 = gPlayerParty;
            party2 = gEnemyParty;
            break;
        case 1:
        case 3:
            party1 = gEnemyParty;
            party2 = gPlayerParty;
            break;
        }
    }
    else
    {
        party1 = gPlayerParty;
        party2 = gEnemyParty;
    }

    flags = 0;
    BUFFER_PARTY_VS_SCREEN_STATUS(party1, flags, i);
    gTasks[taskId].data[3] = flags;

    flags = 0;
    BUFFER_PARTY_VS_SCREEN_STATUS(party2, flags, i);
    gTasks[taskId].data[4] = flags;
}

void CB2_InitEndLinkBattle(void)
{
    s32 i;
    u8 taskId;

    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    CpuFill32(0, (void *)VRAM, VRAM_SIZE);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(0, 0xF0));
    SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(0x50, 0x51));
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    gBattle_WIN0H = WIN_RANGE(0, 0xF0);
    gBattle_WIN0V = WIN_RANGE(0x50, 0x51);
    ScanlineEffect_Clear();
    for (i = 0; i < 80; i++)
    {
        gScanlineEffectRegBuffers[0][i] = 0xF0;
        gScanlineEffectRegBuffers[1][i] = 0xF0;
    }

    for (; i < 160; i++)
    {
        gScanlineEffectRegBuffers[0][i] = 0xFF10;
        gScanlineEffectRegBuffers[1][i] = 0xFF10;
    }
    ResetPaletteFade();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
    InitBattleBgsVideo();
    LoadCompressedPalette(gBattleInterface_Textbox_Pal, BG_PLTT_ID(0), 2 * PLTT_SIZE_4BPP);
    LoadBattleMenuWindowGfx();
    ResetSpriteData();
    ResetTasks();
    DrawBattleEntryBackground();
    SetGpuReg(REG_OFFSET_WINOUT, WININ_WIN0_BG0 | WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_OBJ | WININ_WIN0_CLR);
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 4;
    SetVBlankCallback(VBlankCB_Battle);
    taskId = CreateTask(InitLinkBattleVsScreen, 0);
    gTasks[taskId].data[1] = 270;
    gTasks[taskId].data[2] = 90;
    gTasks[taskId].data[5] = 1;
    BufferPartyVsScreenHealth_AtEnd(taskId);
    SetMainCallback2(CB2_EndLinkBattle);
    gBattleCommunication[MULTIUSE_STATE] = 0;
}

static void CB2_EndLinkBattle(void)
{
    EndLinkBattleInSteps();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
    RunTasks();
}

static void EndLinkBattleInSteps(void)
{
    s32 i;

    switch (gBattleCommunication[MULTIUSE_STATE])
    {
    case 0:
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        gBattleCommunication[1] = 0xFF;
        gBattleCommunication[MULTIUSE_STATE]++;
        break;
    case 1:
        if (--gBattleCommunication[1] == 0)
        {
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0x10, RGB_BLACK);
            gBattleCommunication[MULTIUSE_STATE]++;
        }
        break;
    case 2:
        if (!gPaletteFade.active)
        {
            SetMainCallback2(gMain.savedCallback);
            TrySetQuestLogLinkBattleEvent();
#if DEBUG
            if (!(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP))
#endif
            {
                FreeMonSpritesGfx();
                FreeBattleSpritesData();
                FreeBattleResources();
            }
        }
        break;
    }
}

u32 GetBattleBgTemplateData(u8 arrayId, u8 caseId)
{
    u32 ret = 0;

    switch (caseId)
    {
    case 0:
        ret = gBattleBgTemplates[arrayId].bg;
        break;
    case 1:
        ret = gBattleBgTemplates[arrayId].charBaseIndex;
        break;
    case 2:
        ret = gBattleBgTemplates[arrayId].mapBaseIndex;
        break;
    case 3:
        ret = gBattleBgTemplates[arrayId].screenSize;
        break;
    case 4:
        ret = gBattleBgTemplates[arrayId].paletteMode;
        break;
    case 5:
        ret = gBattleBgTemplates[arrayId].priority;
        break;
    case 6:
        ret = gBattleBgTemplates[arrayId].baseTile;
        break;
    }
    return ret;
}

#if DEBUG
void ResetDebugBattlePartyData(void);
void CB2_InitDebugBattlePartyEditor(void);
void CB2_DebugBattlePartyEditor(void);
void CB2_DebugBattleMoveEditor(void);
void StartDebugBattleFromPartyEditor(void);
void VBlankCB_DebugBattlePartyEditor(void);
void DrawAllDebugBattlePartyFields(void);
void DrawAllDebugBattleMoves(void);
void DrawDebugBattlePartyField(u8);
void DrawDebugBattleMove(void);
void DrawDebugBattleAbilities(u8);
void DrawDebugBattleModeValue(void);
void debug_ShowCurrentAnimAudioOptions(void);
void ShowDebugBattlePartyCursor(void);
void HideDebugBattlePartyCursor(void);
void ShowDebugBattleMoveCursor(void);
void HideDebugBattleMoveCursor(void);
u32 WriteDebugDataToFlash(u8 sectorNum, void *src, u32 size);
void ReadDebugDataFromFlash(u8 sectorNum, void *dest, u32 size);

#define DEBUG_BATTLE_PARTY_SAVE_SIZE (sizeof(gDebugBattlePartyData) + sizeof(gDebugBattlePartyMoves))

void InitDebugBattleDisplay(void)
{
    InitHeap(gHeap, HEAP_SIZE);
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
    ResetBgsAndClearDma3BusyFlags(FALSE);
    InitBgsFromTemplates(0, sDebugBattleBgTemplates, ARRAY_COUNT(sDebugBattleBgTemplates));
    ChangeBgX(0, 0, BG_COORD_SET);
    ChangeBgY(0, 0, BG_COORD_SET);
    SetBgTilemapBuffer(0, AllocZeroed(BG_SCREEN_SIZE));
    InitWindows(sDebugBattleWindowTemplates);
    DeactivateAllTextPrinters();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    FillWindowPixelBuffer(0, PIXEL_FILL(0));
    PutWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_FULL);
    ShowBg(0);
    ShowBg(1);
    Menu_LoadStdPalAt(BG_PLTT_ID(15));
    gHelpSystemEnabled = FALSE;
}

void FreeDebugBattleDisplay(void)
{
    FreeAllWindowBuffers();
    Free(GetBgTilemapBuffer(0));
    gHelpSystemEnabled = TRUE;
}

void PrintDebugBattleText(const u8 *str, u16 x, u16 y)
{
    u8 colors[3];

    colors[0] = TEXT_COLOR_WHITE;
    colors[1] = TEXT_COLOR_DARK_GRAY;
    colors[2] = TEXT_COLOR_LIGHT_GRAY;
    AddTextPrinterParameterized4(0, FONT_NORMAL_COPY_1, x * 8, y * 8, 0, 0, colors, 0, str);
    ScheduleBgCopyTilemapToVram(0);
}

void CB2_StartDebugBattlePartyEditor(void)
{
    Save_ResetSaveCounters();
    LoadGameSave(SAVE_NORMAL);
    if (gSaveFileStatus == SAVE_STATUS_EMPTY || gSaveFileStatus == SAVE_STATUS_INVALID)
        Sav2_ClearSetDefault();
    SetPokemonCryStereo(gSaveBlock2Ptr->optionsSound);
    sDebugBattleTilemap = NULL;
    ResetDebugBattlePartyData();
    CB2_InitDebugBattlePartyEditor();
    gDebugAutoBattleCount = 0;
}

void ResetDebugBattlePartyData(void)
{
    s32 i;

    gDebugBattlePartyData[0][0] = SPECIES_BULBASAUR;
    gDebugBattlePartyData[1][0] = SPECIES_BULBASAUR;
    for (i = 1; i <= DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT; i++)
    {
        gDebugBattlePartyData[0][i] = sDebugBattlePartyFieldData[i][4];
        gDebugBattlePartyData[1][i] = sDebugBattlePartyFieldData[i][4];
    }

    for (i = 0; i < PARTY_SIZE; i++)
    {
        for (gDebugBattlePartyEditorMoveSlot = 0; gDebugBattlePartyEditorMoveSlot < MAX_MON_MOVES; gDebugBattlePartyEditorMoveSlot++)
        {
            gDebugBattlePartyMoves[0][i][gDebugBattlePartyEditorMoveSlot] = sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][4];
            gDebugBattlePartyMoves[1][i][gDebugBattlePartyEditorMoveSlot] = sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][4];
        }
    }
}

void CB2_InitDebugBattlePartyEditor(void)
{
    s32 i;

    if (sDebugBattleTilemap != NULL)
    {
        FREE_AND_SET_NULL(sDebugBattleTilemap);
        FreeBattleSpritesData();
        FreeMonSpritesGfx();
    }
    m4aSoundVSyncOff();
    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    InitDebugBattleDisplay();
    gHelpSystemEnabled = FALSE;
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_OBJ_ON);
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 4;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    gBattleSpritesDataPtr = NULL;
    gMonSpritesGfxPtr = NULL;
    AllocateMonSpritesGfx();
    AllocateBattleResources();
    AllocateBattleSpritesData();
    gBattleStruct = AllocZeroed(sizeof(*gBattleStruct));
    sDebugBattleTilemap = AllocZeroed(2 * BG_SCREEN_SIZE);
    if (sDebugBattleTilemap != NULL)
    {
        LZDecompressVram(gDebugBattleCharmap_Gfx_lz, (void *)VRAM);
        LZDecompressWram(gDebugBattleCharmap_Tilemap_lz, sDebugBattleTilemap);
        LZDecompressVram(gDebugBattleCharmap_Pal_lz, gPlttBufferUnfaded);
        LZDecompressVram(gDebugBattleCharmap_Pal_lz, &gPlttBufferUnfaded[BG_PLTT_ID(15) + 1]);
        Menu_LoadStdPalAt(BG_PLTT_ID(15));
        CpuCopy16(gPlttBufferUnfaded, gPlttBufferFaded, BG_PLTT_SIZE);
    }
    m4aSoundVSyncOn();
    SetVBlankCallback(VBlankCB_DebugBattlePartyEditor);
    SetMainCallback2(CB2_DebugBattlePartyEditor);
    gDebugBattlePartyEditorSide = 0;
    gDebugBattlePartyEditorColumn = 0;
    gDebugBattlePartyEditorRow = 0;
    for (i = 0; i <= DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT; i++)
        DrawDebugBattlePartyField(i);
    for (gDebugBattlePartyEditorMoveSlot = 0; gDebugBattlePartyEditorMoveSlot < MAX_MON_MOVES; gDebugBattlePartyEditorMoveSlot++)
        DrawDebugBattleMove();
    DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
    DrawDebugBattleModeValue();
    debug_ShowCurrentAnimAudioOptions();
    gDebugBattlePartyEditorMoveSlot = 0;
    ShowDebugBattlePartyCursor();
    if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] == 8)
    {
        StartDebugBattleFromPartyEditor();
    }
    else
    {
        for (i = 0; i < 8; i++)
            *(i + &gBattleStruct->lastTakenMove[8]) = 0;
    }
}

void FillDebugBattleTextBuffer(u8 fillByte, u8 count)
{
    s32 i;

    for (i = 0; i < count; i++)
        gBattleTextBuff1[i] = fillByte;
    gBattleTextBuff1[i] = B_BUFF_EOS;
}

void SetDebugBattleMonGender(u8 toggle)
{
    switch (gSpeciesInfo[gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5]].genderRatio)
    {
    case MON_MALE:
        gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] = 2;
        break;
    case MON_FEMALE:
        gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] = 3;
        break;
    case MON_GENDERLESS:
        gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] = 4;
        break;
    default:
        gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] &= 1;
        if (toggle != 0)
            gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] ^= 1;
        else
            gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + 4] = 0;
        break;
    }
}

void AdjustDebugBattleModeDigits(u8 adjustment)
{
    s8 tens = 0;
    s8 ones = gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5];

    while (ones >= 10)
    {
        ones -= 10;
        tens++;
    }

    if (adjustment & 2)
    {
        if (adjustment & 1)
            tens++;
        else
            tens--;
        if (tens < 0)
            tens = 9;
        if (tens > 9)
            tens = 0;
    }
    else
    {
        if (adjustment & 1)
            ones++;
        else
            ones--;
        if (ones < 1)
            ones = 9;
        if (ones > 9)
            ones = 1;
    }
    gDebugBattlePartyData[gDebugBattlePartyEditorSide ^ 1][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5]
    = gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5]
    = tens * 10 + ones;
}

void CB2_DebugBattlePartyEditor(void)
{
    s32 moveSlotOrOptions;

    if (gMain.heldKeysRaw == (R_BUTTON | START_BUTTON))
    {
        SetWirelessCommType1();
        StartDebugBattleFromPartyEditor();
    }
    if (gMain.heldKeysRaw == (L_BUTTON | SELECT_BUTTON))
        DoSoftReset();
    if (gMain.newKeysRaw == SELECT_BUTTON)
    {
        if (gDebugBattlePartyEditorRow < PARTY_SIZE)
        {
            gDebugBattlePartyEditorMoveSlot = 0;
            ShowDebugBattleMoveCursor();
            SetMainCallback2(CB2_DebugBattleMoveEditor);
        }
        if (gDebugBattlePartyEditorColumn == 0 && gDebugBattlePartyEditorRow == PARTY_SIZE)
        {
            gMain.savedCallback = CB2_InitDebugBattlePartyEditor;
            CreateMon(
              &gPlayerParty[0],
              gDebugBattlePartyData[0][0 * 5 + 0],
              gDebugBattlePartyData[0][0 * 5 + 1],
              USE_RANDOM_IVS,
              FALSE, 0, OT_ID_PLAYER_ID, 0);
            for (moveSlotOrOptions = 0; moveSlotOrOptions < MAX_MON_MOVES; moveSlotOrOptions++)
            {
                SetMonData(&gPlayerParty[0], MON_DATA_MOVE1 + moveSlotOrOptions, &gDebugBattlePartyMoves[0][0][moveSlotOrOptions]);
                SetMonData(&gPlayerParty[0], MON_DATA_PP1 + moveSlotOrOptions, &gBattleMoves[gDebugBattlePartyMoves[0][0][moveSlotOrOptions]].pp);
            }
            switch (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT])
            {
            case 1:
                gCB2_AfterEvolution = CB2_InitDebugBattlePartyEditor;
                EvolutionScene(&gPlayerParty[0], gDebugBattlePartyData[0][1 * 5 + 0], 1, 0);
                break;
            }
        }
        if (gDebugBattlePartyEditorColumn == 1 && gDebugBattlePartyEditorRow == PARTY_SIZE)
        {
            moveSlotOrOptions = (gSaveBlock2Ptr->optionsBattleSceneOff | (gSaveBlock2Ptr->optionsSound << 1));
            moveSlotOrOptions++;
            if (moveSlotOrOptions == 4)
                moveSlotOrOptions = 0;
            gSaveBlock2Ptr->optionsBattleSceneOff = (moveSlotOrOptions & 1);
            gSaveBlock2Ptr->optionsSound = (moveSlotOrOptions & 2) >> 1;
            SetPokemonCryStereo(gSaveBlock2Ptr->optionsSound);
            debug_ShowCurrentAnimAudioOptions();
        }
    }
    if (gMain.newKeysRaw == START_BUTTON)
        StartDebugBattleFromPartyEditor();
    if (gMain.newKeysRaw == DPAD_UP)
    {
        HideDebugBattlePartyCursor();
        if (gDebugBattlePartyEditorRow != 0)
            gDebugBattlePartyEditorRow--;
        else
            gDebugBattlePartyEditorRow = PARTY_SIZE;
        DrawAllDebugBattleMoves();
        DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
        ShowDebugBattlePartyCursor();
    }
    if (gMain.newKeysRaw == DPAD_DOWN)
    {
        HideDebugBattlePartyCursor();
        if (gDebugBattlePartyEditorRow == PARTY_SIZE)
            gDebugBattlePartyEditorRow = 0;
        else
            gDebugBattlePartyEditorRow++;
        DrawAllDebugBattleMoves();
        DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
        ShowDebugBattlePartyCursor();
    }
    if (gMain.newKeysRaw == DPAD_LEFT)
    {
        HideDebugBattlePartyCursor();
        if (gDebugBattlePartyEditorColumn != 0)
        {
            gDebugBattlePartyEditorColumn--;
        }
        else
        {
            if (gDebugBattlePartyEditorSide != 0)
            {
                gDebugBattlePartyEditorSide = 0;
                gDebugBattlePartyEditorColumn = 4;
                gBattle_BG1_X = 0;
                DrawAllDebugBattlePartyFields();
                DrawAllDebugBattleMoves();
                DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            }
        }
        ShowDebugBattlePartyCursor();
    }
    if (gMain.newKeysRaw == DPAD_RIGHT)
    {
        HideDebugBattlePartyCursor();
        if (gDebugBattlePartyEditorColumn != 4)
        {
            gDebugBattlePartyEditorColumn++;
        }
        else
        {
            if (gDebugBattlePartyEditorSide == 0)
            {
                gDebugBattlePartyEditorSide = 1;
                gDebugBattlePartyEditorColumn = 0;
                gBattle_BG1_X = 0x100;
                DrawAllDebugBattlePartyFields();
                DrawAllDebugBattleMoves();
                DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            }
        }
        ShowDebugBattlePartyCursor();
    }
    if (JOY_REPT(B_BUTTON))
    {
        switch (gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5)
        {
        case DEBUG_BATTLE_FIELD_RESET:
            ResetDebugBattlePartyData();
            DrawAllDebugBattlePartyFields();
            DrawAllDebugBattleMoves();
            DrawDebugBattleModeValue();
            debug_ShowCurrentAnimAudioOptions();
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        case DEBUG_BATTLE_FIELD_LOAD:
            ReadDebugDataFromFlash(31, gDebugBattlePartyData, DEBUG_BATTLE_PARTY_SAVE_SIZE);
            DrawAllDebugBattlePartyFields();
            DrawAllDebugBattleMoves();
            DrawDebugBattleModeValue();
            debug_ShowCurrentAnimAudioOptions();
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        case DEBUG_BATTLE_FIELD_SAVE:
            WriteDebugDataToFlash(31, gDebugBattlePartyData, DEBUG_BATTLE_PARTY_SAVE_SIZE);
            break;
        case DEBUG_BATTLE_FIELD_MODE:
            if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] != 0)
            {
                gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE]--;
                gDebugBattlePartyData[1][DEBUG_BATTLE_FIELD_MODE]--;
            }
            else
            {
                gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] = 8;
                gDebugBattlePartyData[1][DEBUG_BATTLE_FIELD_MODE] = 8;
            }
            DrawDebugBattleModeValue();
            break;
        case DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT:
            AdjustDebugBattleModeDigits(0);
            DrawDebugBattlePartyField(gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5);
            break;
        default:
            if (gDebugBattlePartyEditorColumn == 4 && gDebugBattlePartyEditorRow < PARTY_SIZE)
            {
                SetDebugBattleMonGender(1);
            }
            else
            {
                gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5]--;
                if (gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] < sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][4])
                    gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] = sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][3];
            }
            if (gDebugBattlePartyEditorColumn == 0)
            {
                SetDebugBattleMonGender(0);
                DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + 4);
            }
            DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn);
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        }
    }
    if (JOY_REPT(A_BUTTON))
    {
        switch (gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5)
        {
        case DEBUG_BATTLE_FIELD_RESET:
            ResetDebugBattlePartyData();
            DrawAllDebugBattlePartyFields();
            DrawAllDebugBattleMoves();
            DrawDebugBattleModeValue();
            debug_ShowCurrentAnimAudioOptions();
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        case DEBUG_BATTLE_FIELD_LOAD:
            ReadDebugDataFromFlash(31, gDebugBattlePartyData, DEBUG_BATTLE_PARTY_SAVE_SIZE);
            DrawAllDebugBattlePartyFields();
            DrawAllDebugBattleMoves();
            DrawDebugBattleModeValue();
            debug_ShowCurrentAnimAudioOptions();
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        case DEBUG_BATTLE_FIELD_SAVE:
            WriteDebugDataToFlash(31, gDebugBattlePartyData, DEBUG_BATTLE_PARTY_SAVE_SIZE);
            break;
        case DEBUG_BATTLE_FIELD_MODE:
            if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] < 8)
            {
                gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE]++;
                gDebugBattlePartyData[1][DEBUG_BATTLE_FIELD_MODE]++;
            }
            else
            {
                gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] = 0;
                gDebugBattlePartyData[1][DEBUG_BATTLE_FIELD_MODE] = 0;
            }
            DrawDebugBattleModeValue();
            break;
        case DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT:
            AdjustDebugBattleModeDigits(1);
            DrawDebugBattlePartyField(gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5);
            break;
        default:
            if (gDebugBattlePartyEditorColumn == 4 && gDebugBattlePartyEditorRow < PARTY_SIZE)
            {
                SetDebugBattleMonGender(1);
            }
            else
            {
                gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5]++;
                if (gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] > sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][3])
                    gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] = sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][4];
            }
            if (gDebugBattlePartyEditorColumn == 0)
            {
                SetDebugBattleMonGender(0);
                DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + 4);
            }
            DrawDebugBattlePartyField(gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5);
            DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
            break;
        }
    }
    if (JOY_REPT(L_BUTTON))
    {
        if (gDebugBattlePartyEditorColumn == 4 && gDebugBattlePartyEditorRow < PARTY_SIZE)
        {
            SetDebugBattleMonGender(1);
        }
        else
        {
            if (gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn == DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT)
            {
                AdjustDebugBattleModeDigits(2);
            }
            else
            {
                gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] -= 10;
                while (gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] < sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][4])
                    gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] += sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][3];
            }
        }
        if (gDebugBattlePartyEditorColumn == 0)
        {
            SetDebugBattleMonGender(0);
            DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + 4);
        }
        DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn);
        DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
    }
    if (JOY_REPT(R_BUTTON))
    {
        if (gDebugBattlePartyEditorColumn == 4 && gDebugBattlePartyEditorRow < PARTY_SIZE)
        {
            SetDebugBattleMonGender(1);
        }
        else
        {
            if (gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn == DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT)
            {
                AdjustDebugBattleModeDigits(3);
            }
            else
            {
                gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] += 10;
                while (gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] > sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][3])
                    gDebugBattlePartyData[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn] -= sDebugBattlePartyFieldData[gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn][3];
            }
        }
        if (gDebugBattlePartyEditorColumn == 0)
        {
            SetDebugBattleMonGender(0);
            DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + 4);
        }
        DrawDebugBattlePartyField(gDebugBattlePartyEditorRow * 5 + gDebugBattlePartyEditorColumn);
        DrawDebugBattleAbilities(gDebugBattlePartyEditorRow * 5);
    }
    AnimateSprites();
    BuildOamBuffer();
}

void CB2_DebugBattleMoveEditor(void)
{
    u8 fieldIndex = gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5;

    if (gMain.heldKeysRaw == (L_BUTTON | SELECT_BUTTON))
        DoSoftReset();
    if (gMain.newKeysRaw == SELECT_BUTTON)
    {
        HideDebugBattleMoveCursor();
        SetMainCallback2(CB2_DebugBattlePartyEditor);
    }
    if (gMain.newKeysRaw == START_BUTTON)
        StartDebugBattleFromPartyEditor();
    if (gMain.newKeysRaw == DPAD_UP || gMain.newKeysRaw == DPAD_DOWN)
    {
        HideDebugBattleMoveCursor();
        gDebugBattlePartyEditorMoveSlot ^= 2;
        ShowDebugBattleMoveCursor();
    }
    if (gMain.newKeysRaw == DPAD_LEFT || gMain.newKeysRaw == DPAD_RIGHT)
    {
        HideDebugBattleMoveCursor();
        gDebugBattlePartyEditorMoveSlot ^= 1;
        ShowDebugBattleMoveCursor();
    }
    if (JOY_REPT(B_BUTTON))
    {
        gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot]--;
        if (gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] < sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][4])
            gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] = sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][3];
        DrawDebugBattleMove();
    }
    if (JOY_REPT(A_BUTTON))
    {
        gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot]++;
        if (gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] > sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][3])
            gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] = sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][4];
        DrawDebugBattleMove();
    }
    if (JOY_REPT(L_BUTTON))
    {
        gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] -= 10;
        while (gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] < sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][4])
            gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] += sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][3];
        DrawDebugBattleMove();
    }
    if (JOY_REPT(R_BUTTON))
    {
        gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] += 10;
        while (gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] > sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][3])
            gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot] -= sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][3];
        DrawDebugBattleMove();
    }
    AnimateSprites();
    BuildOamBuffer();
    DoScheduledBgTilemapCopiesToVram();
}

void StartDebugBattleFromPartyEditor(void)
{
    u8 unownLetter = 0;
    u8 playerNameIndexOrMonGender;
    s32 i;
    s32 setupValue; // Battle environment, ability number, then party slot.
    u16 ballItemIndex;

    gIsDebugMode = TRUE;
    playerNameIndexOrMonGender = gDebugBattlePartyEditorSide;
    StringCopy(gSaveBlock2Ptr->playerName, gDebugBattlePlayerNames[playerNameIndexOrMonGender * 2]);
    gSaveBlock2Ptr->playerGender = gDebugBattlePartyEditorSide;
    StringCopy(gSaveBlock1Ptr->rivalName, gText_DebugBattleRivalName);
    ZeroPlayerPartyMons();
    ZeroEnemyPartyMons();
    i = gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT];
    setupValue = 0;
    if (i >= 10)
    {
        setupValue = 0;
        while (i >= 10)
        {
            i -= 10;
            setupValue++;
        }
    }
    gBattleTypeFlags = sDebugBattleTypeFlags[i - 1];
    gDebugBattleFlags = BATTLE_DEBUG_USE_EDITOR_SETUP;
    gBattleTerrain = setupValue;
    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
        EnterSafariMode();
    if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT] >= 2 && gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT] <= 4)
        gTrainerBattleOpponent_A = (Random() & 7) + 1;

    if (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)
        gTrainerBattleOpponent_A = TRAINER_RIVAL_OAKS_LAB_SQUIRTLE;
    gPlayerPartyCount = 0;
    for (i = 0; i < PARTY_SIZE * 5; i += 5)
    {
        if (gDebugBattlePartyData[0][i] != 0)
        {
            switch (gDebugBattlePartyData[0][i + 4])
            {
            case 0:
            case 2:
                playerNameIndexOrMonGender = MON_MALE;
                break;
            case 1:
            case 3:
                playerNameIndexOrMonGender = MON_FEMALE;
                break;
            default:
                playerNameIndexOrMonGender = MON_GENDERLESS;
                break;
            }
            if (gDebugBattlePartyData[0][i] == SPECIES_UNOWN && i + 5 < PARTY_SIZE * 5)
                unownLetter = gDebugBattlePartyData[0][i + 7];
            else
                unownLetter = 0;
            CreateMonWithGenderNatureLetter(
                &gEnemyParty[i / 5],
                gDebugBattlePartyData[0][i],
                gDebugBattlePartyData[0][i + 1],
                0,
                playerNameIndexOrMonGender,
                0,
                unownLetter);
        }
        SetMonData(&gEnemyParty[i / 5], MON_DATA_HELD_ITEM, &gDebugBattlePartyData[0][i + 2]);
        ballItemIndex = gDebugBattlePartyData[0][i + 2] - 1;
        if (ballItemIndex <= 11)
            SetMonData(&gEnemyParty[i / 5], MON_DATA_POKEBALL, &gDebugBattlePartyData[0][i + 2]);
        if (gDebugBattlePartyData[0][i + 3] != 0 && gDebugBattlePartyData[0][i + 3] != 3)
        {
            if (gDebugBattlePartyData[0][i + 3] <= 2)
                setupValue = gDebugBattlePartyData[0][i + 3] - 1;
            else
                setupValue = gDebugBattlePartyData[0][i + 3] - 4;
            SetMonData(&gEnemyParty[i / 5], MON_DATA_ABILITY_NUM, &setupValue);
        }

        if (gDebugBattlePartyData[1][i] != 0)
        {
            switch (gDebugBattlePartyData[1][i + 4])
            {
            case 0:
            case 2:
                playerNameIndexOrMonGender = MON_MALE;
                break;
            case 1:
            case 3:
                playerNameIndexOrMonGender = MON_FEMALE;
                break;
            default:
                playerNameIndexOrMonGender = MON_GENDERLESS;
                break;
            }
            if (gDebugBattlePartyData[1][i] == SPECIES_UNOWN && i + 5 < PARTY_SIZE * 5)
                unownLetter = gDebugBattlePartyData[1][i + 7];
            else
                unownLetter = 0;
            CreateMonWithGenderNatureLetter(
                &gPlayerParty[i / 5],
                gDebugBattlePartyData[1][i],
                gDebugBattlePartyData[1][i + 1],
                0,
                playerNameIndexOrMonGender,
                0,
                unownLetter);
            gPlayerPartyCount++;
        }
        SetMonData(&gPlayerParty[i / 5], MON_DATA_HELD_ITEM, &gDebugBattlePartyData[1][i + 2]);
        ballItemIndex = gDebugBattlePartyData[0][i + 2] - 1;
        if (ballItemIndex <= 11)
            SetMonData(&gPlayerParty[i / 5], MON_DATA_POKEBALL, &gDebugBattlePartyData[1][i + 2]);
        if (gDebugBattlePartyData[1][i + 3] != 0 && gDebugBattlePartyData[1][i + 3] != 3)
        {
            if (gDebugBattlePartyData[1][i + 3] <= 2)
                setupValue = gDebugBattlePartyData[1][i + 3] - 1;
            else
                setupValue = gDebugBattlePartyData[1][i + 3] - 4;
            SetMonData(&gPlayerParty[i / 5], MON_DATA_ABILITY_NUM, &setupValue);
        }
        if (gDebugBattlePartyData[1][i + 3] > 2)
        {
            SetMonData(&gPlayerParty[i / 5], MON_DATA_OT_NAME, gText_DebugBattleOtName);
            gDebugBattleFlags |= BATTLE_DEBUG_OBEDIENCE_LEVEL_10;
        }
    }

    for (setupValue = 0; setupValue < PARTY_SIZE; setupValue++)
    {
        for (i = 0; i < MAX_MON_MOVES; i++)
        {
            SetMonData(&gEnemyParty[setupValue], MON_DATA_MOVE1 + i, &gDebugBattlePartyMoves[0][setupValue][i]);
            SetMonData(&gEnemyParty[setupValue], MON_DATA_PP1 + i, &gBattleMoves[gDebugBattlePartyMoves[0][setupValue][i]].pp);
            SetMonData(&gPlayerParty[setupValue], MON_DATA_MOVE1 + i, &gDebugBattlePartyMoves[1][setupValue][i]);
            SetMonData(&gPlayerParty[setupValue], MON_DATA_PP1 + i, &gBattleMoves[gDebugBattlePartyMoves[1][setupValue][i]].pp);
        }
    }

    if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] == 8)
    {
        gDebugBattleFlags |= BATTLE_DEBUG_AUTO_ACTIONS;
        PlayBattleBGM();
    }
    else if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] == 7)
    {
        gDebugBattleFlags |= BATTLE_DEBUG_NO_TRAINER_ITEMS;
        PlayBattleBGM();
    }
    else if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] == 6)
    {
        gDebugBattleFlags |= BATTLE_DEBUG_OVERRIDE_TRAINER_PIC;
        if (gDebugBattlePartyData[0][2] > 5)
            *(&gBattleStruct->debugTrainerPicIndex) = gDebugBattlePartyData[0][2] - 2;
        else
            *(&gBattleStruct->debugTrainerPicIndex) = gDebugBattlePartyData[0][2];
        PlayBattleBGM();
    }
    else if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] == 5)
    {
        gDebugBattleFlags |= BATTLE_DEBUG_NO_TRAINER_ITEMS | BATTLE_DEBUG_OVERRIDE_AI_FLAGS;
        PlayBattleBGM();
    }
    else
    {
        if (!(gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] & 1))
            PlayBattleBGM();
        if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] & 2)
            gDebugBattleFlags |= BATTLE_DEBUG_CYCLE_MOVES;
        if (gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE] & 4)
            gDebugBattleFlags |= BATTLE_DEBUG_CYCLE_MOVES | BATTLE_DEBUG_TARGET_PARTNER;
    }

    gMain.savedCallback = CB2_InitDebugBattlePartyEditor;
    FreeDebugBattleDisplay();
    SetMainCallback2(CB2_InitDebugBattleTransition);

    ClearBag();

    AddBagItem(ITEM_MASTER_BALL, 10);
    AddBagItem(ITEM_ULTRA_BALL, 10);
    AddBagItem(ITEM_GREAT_BALL, 10);
    AddBagItem(ITEM_POKE_BALL, 10);
    AddBagItem(ITEM_SAFARI_BALL, 10);
    AddBagItem(ITEM_NET_BALL, 10);
    AddBagItem(ITEM_DIVE_BALL, 10);
    AddBagItem(ITEM_NEST_BALL, 10);
    AddBagItem(ITEM_REPEAT_BALL, 10);
    AddBagItem(ITEM_TIMER_BALL, 10);
    AddBagItem(ITEM_LUXURY_BALL, 10);
    AddBagItem(ITEM_PREMIER_BALL, 10);

    AddBagItem(ITEM_POTION, 99);
    AddBagItem(ITEM_FULL_RESTORE, 99);
    AddBagItem(ITEM_MAX_POTION, 99);
    AddBagItem(ITEM_MAX_REVIVE, 99);
    AddBagItem(ITEM_ETHER, 99);
    AddBagItem(ITEM_MAX_ETHER, 99);
    AddBagItem(ITEM_MAX_ELIXIR, 99);

    AddBagItem(ITEM_GUARD_SPEC, 99);
    AddBagItem(ITEM_DIRE_HIT, 99);
    AddBagItem(ITEM_X_ATTACK, 99);
    AddBagItem(ITEM_X_DEFEND, 99);
    AddBagItem(ITEM_X_SPEED, 99);
    AddBagItem(ITEM_X_ACCURACY, 99);
    AddBagItem(ITEM_POKE_DOLL, 99);

    AddBagItem(ITEM_POKE_FLUTE, 1);
    gHelpSystemEnabled = TRUE;
}

void VBlankCB_DebugBattlePartyEditor(void)
{
    DmaCopy16(3, sDebugBattleTilemap, BG_SCREEN_ADDR(8), 2 * BG_SCREEN_SIZE);
    ChangeBgX(0, gBattle_BG0_X << 8, BG_COORD_SET);
    ChangeBgY(0, gBattle_BG0_Y << 8, BG_COORD_SET);
    ChangeBgX(1, gBattle_BG1_X << 8, BG_COORD_SET);
    ChangeBgY(1, gBattle_BG1_Y << 8, BG_COORD_SET);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

void HBlankCB_DebugFlyingMonSpriteOffsetEditorDummy(void)
{
}

void VBlankCB_DebugFlyingMonSpriteOffsetEditor(void)
{
    SetGpuReg(REG_OFFSET_BG0CNT, BGCNT_PRIORITY(3) | BGCNT_CHARBASE(0) | BGCNT_16COLOR | BGCNT_SCREENBASE(24) | BGCNT_TXT256x512);
    SetGpuReg(REG_OFFSET_BG0HOFS, gBattle_BG0_X);
    SetGpuReg(REG_OFFSET_BG0VOFS, gBattle_BG0_Y);
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
    SetGpuReg(REG_OFFSET_BG2HOFS, gBattle_BG2_X);
    SetGpuReg(REG_OFFSET_BG2VOFS, gBattle_BG2_Y);
    SetGpuReg(REG_OFFSET_BG3HOFS, gBattle_BG3_X);
    SetGpuReg(REG_OFFSET_BG3VOFS, gBattle_BG3_Y);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

void DrawAllDebugBattlePartyFields(void)
{
    s32 i;

    for (i = 0; i <= DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT; i++)
        DrawDebugBattlePartyField(i);
}

void DrawAllDebugBattleMoves(void)
{
    u8 savedMoveSlot = gDebugBattlePartyEditorMoveSlot;

    for (gDebugBattlePartyEditorMoveSlot = 0; gDebugBattlePartyEditorMoveSlot < MAX_MON_MOVES; gDebugBattlePartyEditorMoveSlot++)
        DrawDebugBattleMove();

    gDebugBattlePartyEditorMoveSlot = savedMoveSlot;
}

void DrawDebugBattlePartyField(u8 fieldIndex)
{
    u32 length;

    switch (fieldIndex)
    {
    case 0:
    case 5:
    case 10:
    case 15:
    case 20:
    case 25:
        FillDebugBattleTextBuffer(0, 8);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex], STR_CONV_MODE_LEADING_ZEROS, 3);
        StringAppend(gBattleTextBuff1, gSpeciesNames[gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex]]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        break;
    case 1:
    case 6:
    case 11:
    case 16:
    case 21:
    case 26:
    case DEBUG_BATTLE_FIELD_TYPE_AND_ENVIRONMENT:
        ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex], STR_CONV_MODE_LEADING_ZEROS, 3);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        break;
    case 2:
    case 7:
    case 12:
    case 17:
    case 22:
    case 27:
        FillDebugBattleTextBuffer(0, 11);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex], STR_CONV_MODE_LEADING_ZEROS, 3);
        if (gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex] != 0)
            StringAppend(gBattleTextBuff1, ItemId_GetName(gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex]));
        else
            StringAppend(gBattleTextBuff1, gText_DebugBattleNoHeldItem);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        break;
    case 4:
    case 9:
    case 14:
    case 19:
    case 24:
    case 29:
        FillDebugBattleTextBuffer(0, 2);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        length = 0;
        switch (gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex])
        {
        case 0:
            gBattleTextBuff1[0] = CHAR_MALE;
            length = 1;
            break;
        case 1:
            gBattleTextBuff1[0] = CHAR_FEMALE;
            length = 1;
            break;
        case 2:
            gBattleTextBuff1[0] = CHAR_MALE;
            gBattleTextBuff1[1] = CHAR_MALE;
            length = 2;
            break;
        case 3:
            gBattleTextBuff1[0] = CHAR_FEMALE;
            gBattleTextBuff1[1] = CHAR_FEMALE;
            length = 2;
            break;
        default:
            gBattleTextBuff1[length] = CHAR_QUESTION_MARK;
            length++;
            break;
        }
        gBattleTextBuff1[length] = B_BUFF_EOS;
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        break;
    case 3:
    case 8:
    case 13:
    case 18:
    case 23:
    case 28:
    default:
        ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyData[gDebugBattlePartyEditorSide][fieldIndex], STR_CONV_MODE_LEADING_ZEROS, 1);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[fieldIndex][1], sDebugBattlePartyFieldData[fieldIndex][2]);
        break;
    case DEBUG_BATTLE_FIELD_RESET:
    case DEBUG_BATTLE_FIELD_LOAD:
    case DEBUG_BATTLE_FIELD_SAVE:
    case DEBUG_BATTLE_FIELD_MODE:
        break;
    }
}

void DrawDebugBattleMove(void)
{
    u8 fieldIndex = gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5;

    if (fieldIndex < PARTY_SIZE * 5)
    {
        FillDebugBattleTextBuffer(0, 10);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][1], sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][2]);
        ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot], STR_CONV_MODE_LEADING_ZEROS, 3);
        StringAppend(gBattleTextBuff1, gMoveNames[gDebugBattlePartyMoves[gDebugBattlePartyEditorSide][fieldIndex / 5][gDebugBattlePartyEditorMoveSlot]]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][1], sDebugBattleMoveFieldData[gDebugBattlePartyEditorMoveSlot][2]);
    }
}

void DrawDebugBattleAbilities(u8 monRecordOffset)
{
    if (monRecordOffset < PARTY_SIZE * 5)
    {
        FillDebugBattleTextBuffer(0, 7);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[1], sDebugBattleAbilityFieldData[2]);
        StringCopy(gBattleTextBuff1, gAbilityNames[gSpeciesInfo[gDebugBattlePartyData[gDebugBattlePartyEditorSide][monRecordOffset]].abilities[0]]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[1], sDebugBattleAbilityFieldData[2]);
        FillDebugBattleTextBuffer(0, 7);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[4], sDebugBattleAbilityFieldData[5]);
        StringCopy(gBattleTextBuff1, gAbilityNames[gSpeciesInfo[gDebugBattlePartyData[gDebugBattlePartyEditorSide][monRecordOffset]].abilities[1]]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[4], sDebugBattleAbilityFieldData[5]);
    }
    else
    {
        StringCopy(gBattleTextBuff1, gAbilityNames[0]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[1], sDebugBattleAbilityFieldData[2]);
        PrintDebugBattleText(gBattleTextBuff1, sDebugBattleAbilityFieldData[4], sDebugBattleAbilityFieldData[5]);
    }
}

void DrawDebugBattleModeValue(void)
{
    ConvertIntToDecimalStringN(gBattleTextBuff1, gDebugBattlePartyData[0][DEBUG_BATTLE_FIELD_MODE], STR_CONV_MODE_LEFT_ALIGN, 1);
    PrintDebugBattleText(gBattleTextBuff1, sDebugBattlePartyFieldData[31][1], sDebugBattlePartyFieldData[31][2]);
}

void debug_ShowCurrentAnimAudioOptions(void)
{
    if (gSaveBlock2Ptr->optionsBattleSceneOff)
        PrintDebugBattleText(gText_DebugBattleSceneOff, gDebugBattlePartyEditorSide * 32 + 21, 0);
    else
        PrintDebugBattleText(gText_DebugBattleSceneOn, gDebugBattlePartyEditorSide * 32 + 21, 0);

    if (gSaveBlock2Ptr->optionsSound)
        PrintDebugBattleText(gText_DebugBattleSoundStereo, gDebugBattlePartyEditorSide * 32 + 24, 0);
    else
        PrintDebugBattleText(gText_DebugBattleSoundMono, gDebugBattlePartyEditorSide * 32 + 24, 0);
}

void ShowDebugBattlePartyCursor(void)
{
    u8 text[2];
    u16 x, y;

    memcpy(text, sText_DebugBattleCursor, sizeof(text));
    x = gDebugBattlePartyCursorTilemapOffsets[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] % 64 / 2;
    y = gDebugBattlePartyCursorTilemapOffsets[0][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] / 64 - 1;
    PrintDebugBattleText(text, x, y);
}

void HideDebugBattlePartyCursor(void)
{
    u8 text[2];
    u16 x, y;

    memcpy(text, sText_DebugBattleSpace, sizeof(text));
    x = gDebugBattlePartyCursorTilemapOffsets[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] % 64 / 2;
    y = gDebugBattlePartyCursorTilemapOffsets[0][gDebugBattlePartyEditorColumn + gDebugBattlePartyEditorRow * 5] / 64 - 1;
    PrintDebugBattleText(text, x, y);
}

void ShowDebugBattleMoveCursor(void)
{
    u8 text[2];
    u16 x, y;

    memcpy(text, sText_DebugBattleCursor, sizeof(text));
    x = gDebugBattleMoveCursorTilemapOffsets[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorMoveSlot] % 64 / 2;
    y = gDebugBattleMoveCursorTilemapOffsets[0][gDebugBattlePartyEditorMoveSlot] / 64 - 1;
    PrintDebugBattleText(text, x, y);
}

void HideDebugBattleMoveCursor(void)
{
    u8 text[2];
    u16 x, y;

    memcpy(text, sText_DebugBattleSpace, sizeof(text));
    x = gDebugBattleMoveCursorTilemapOffsets[gDebugBattlePartyEditorSide][gDebugBattlePartyEditorMoveSlot] % 64 / 2;
    y = gDebugBattleMoveCursorTilemapOffsets[0][gDebugBattlePartyEditorMoveSlot] / 64 - 1;
    PrintDebugBattleText(text, x, y);
}

u8 IsDebugFlashUnavailable(void)
{
    if (IdentifyFlash() == 0)
        return 0;
    else
        return 1;
}

u32 ProgramDebugFlashSectors(u16 sectorNum, u8 *src, u32 size)
{
    while (1)
    {
        if (ProgramFlashSectorAndVerify(sectorNum, src) != 0)
            return 0;
        if (size <= SECTOR_SIZE)
            break;
        size -= SECTOR_SIZE;
        src += SECTOR_SIZE;
        sectorNum++;
    }
    return 1;
}

u32 WriteDebugDataToFlash(u8 sectorNum, void *src, u32 size)
{
    u32 result;

    if (IsDebugFlashUnavailable() != 0)
        return 0;
    m4aSoundVSyncOff();
    result = ProgramDebugFlashSectors(sectorNum, src, size);
    m4aSoundVSyncOn();
    return result;
}

void ReadDebugDataFromFlash(u8 sectorNum, void *dest, u32 size)
{
    if (IsDebugFlashUnavailable() == 0)
        ReadFlash(sectorNum, 0, dest, size);
}
#endif

#define sBattler            data[0]
#define sSpeciesId          data[2]

void SpriteCB_EnemyMon(struct Sprite *sprite)
{
    sprite->callback = SpriteCB_MoveWildMonToRight;
    StartSpriteAnimIfDifferent(sprite, 0);
    BeginNormalPaletteFade(0x20000, 0, 10, 10, RGB(8, 8, 8));
}

static void SpriteCB_MoveWildMonToRight(struct Sprite *sprite)
{
    if ((gIntroSlideFlags & 1) == 0)
    {
        sprite->x2 += 2;
        if (sprite->x2 == 0)
        {
            sprite->callback = SpriteCB_WildMonShowHealthbox;
            PlayCry_Normal(sprite->data[2], 25);
        }
    }
}

static void SpriteCB_WildMonShowHealthbox(struct Sprite *sprite)
{
    if (sprite->animEnded)
    {
        StartHealthboxSlideIn(sprite->sBattler);
        SetHealthboxSpriteVisible(gHealthboxSpriteIds[sprite->sBattler]);
        sprite->callback = SpriteCallbackDummy_2;
        StartSpriteAnimIfDifferent(sprite, 0);
        BeginNormalPaletteFade(0x20000, 0, 10, 0, RGB(8, 8, 8));
    }
}

void SpriteCallbackDummy_2(struct Sprite *sprite)
{
}

#define sNumFlickers data[3]
#define sDelay       data[4]

// Unused
static void SpriteCB_InitFlicker(struct Sprite *sprite)
{
    sprite->sNumFlickers = 6;
    sprite->sDelay = 1;
    sprite->callback = SpriteCB_Flicker;
}

static void SpriteCB_Flicker(struct Sprite *sprite)
{
    sprite->sDelay--;
    if (sprite->sDelay == 0)
    {
        sprite->sDelay = 8;
        sprite->invisible ^= 1;
        sprite->sNumFlickers--;
        if (sprite->sNumFlickers == 0)
        {
            sprite->invisible = FALSE;
            sprite->callback = SpriteCallbackDummy_2;
            *(u32 *)gBattleTextBuff3 = 0;
        }
    }
}

#undef sNumFlickers
#undef sDelay

void SpriteCB_FaintOpponentMon(struct Sprite *sprite)
{
    u8 battler = sprite->sBattler;
    u16 species;
    u8 yOffset;

    if (gBattleSpritesDataPtr->battlerData[battler].transformSpecies != 0)
        species = gBattleSpritesDataPtr->battlerData[battler].transformSpecies;
    else
        species = sprite->sSpeciesId;

    GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);  // Unused return value.

    if (species == SPECIES_UNOWN)
    {
        u32 personalityValue = GetMonData(&gEnemyParty[gBattlerPartyIndexes[battler]], MON_DATA_PERSONALITY);
        u16 unownForm = GET_UNOWN_LETTER(personalityValue);
        u16 unownSpecies;

        if (unownForm == 0)
            unownSpecies = SPECIES_UNOWN;  // Use the A Unown form.
        else
            unownSpecies = NUM_SPECIES + unownForm;  // Use one of the other Unown letters.

        yOffset = gMonFrontPicCoords[unownSpecies].y_offset;
    }
    else if (species == SPECIES_CASTFORM)
    {
        yOffset = gCastformFrontSpriteCoords[gBattleMonForms[battler]].y_offset;
    }
    else if (species > NUM_SPECIES)
    {
        yOffset = gMonFrontPicCoords[SPECIES_NONE].y_offset;
    }
    else
    {
        yOffset = gMonFrontPicCoords[species].y_offset;
    }

    sprite->data[3] = 8 - yOffset / 8;
    sprite->data[4] = 1;
    sprite->callback = SpriteCB_AnimFaintOpponent;
}

static void SpriteCB_AnimFaintOpponent(struct Sprite *sprite)
{
    s32 i;

    if (--sprite->data[4] == 0)
    {
        sprite->data[4] = 2;
        sprite->y2 += 8; // Move the sprite down.
        if (--sprite->data[3] < 0)
        {
            FreeSpriteOamMatrix(sprite);
            DestroySprite(sprite);
        }
        else // Erase bottom part of the sprite to create a smooth illusion of mon falling down.
        {
            u8 *dst = (u8 *)gMonSpritesGfxPtr->sprites[GetBattlerPosition(sprite->sBattler)] + (gBattleMonForms[sprite->sBattler] << 11) + (sprite->data[3] << 8);

            for (i = 0; i < 0x100; i++)
                *(dst++) = 0;
            StartSpriteAnim(sprite, gBattleMonForms[sprite->sBattler]);
        }
    }
}

// Used when selecting a move, which can hit multiple targets, in double battles.
void SpriteCB_ShowAsMoveTarget(struct Sprite *sprite)
{
    sprite->data[3] = 8;
    sprite->data[4] = sprite->invisible;
    sprite->callback = SpriteCB_BlinkVisible;
}

static void SpriteCB_BlinkVisible(struct Sprite *sprite)
{
    if (--sprite->data[3] == 0)
    {
        sprite->invisible ^= 1;
        sprite->data[3] = 8;
    }
}

void SpriteCB_HideAsMoveTarget(struct Sprite *sprite)
{
    sprite->invisible = sprite->data[4];
    sprite->data[4] = FALSE;
    sprite->callback = SpriteCallbackDummy_2;
}

void SpriteCB_AllyMon(struct Sprite *sprite)
{
    sprite->callback = oac_poke_ally_;
}

static void oac_poke_ally_(struct Sprite *sprite)
{
    if (!(gIntroSlideFlags & 1))
    {
        sprite->x2 -= 2;
        if (sprite->x2 == 0)
        {
            sprite->callback = SpriteCB_Idle;
            sprite->data[1] = 0;
        }
    }
}

void SetIdleSpriteCallback(struct Sprite *sprite)
{
    sprite->callback = SpriteCB_Idle;
}

static void SpriteCB_Idle(struct Sprite *sprite)
{
}

#define sSpeedX data[1]
#define sSpeedY data[2]

void SpriteCB_FaintSlideAnim(struct Sprite *sprite)
{
    if (!(gIntroSlideFlags & 1))
    {
        sprite->x2 += sprite->sSpeedX;
        sprite->y2 += sprite->sSpeedY;
    }
}

#define sSpeedX data[1]
#define sSpeedY data[2]

#define sSinIndex           data[0]
#define sDelta              data[1]
#define sAmplitude          data[2]
#define sBouncerSpriteId    data[3]
#define sWhich              data[4]

void DoBounceEffect(u8 battler, u8 which, s8 delta, s8 amplitude)
{
    u8 invisibleSpriteId;
    u8 bouncerSpriteId;

    switch (which)
    {
    case BOUNCE_HEALTHBOX:
    default:
        if (gBattleSpritesDataPtr->healthBoxesData[battler].healthboxIsBouncing)
            return;
        break;
    case BOUNCE_MON:
        if (gBattleSpritesDataPtr->healthBoxesData[battler].battlerIsBouncing)
            return;
        break;
    }

    invisibleSpriteId = CreateInvisibleSpriteWithCallback(SpriteCB_BounceEffect);
    if (which == BOUNCE_HEALTHBOX)
    {
        bouncerSpriteId = gHealthboxSpriteIds[battler];
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxBounceSpriteId = invisibleSpriteId;
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxIsBouncing = 1;
        gSprites[invisibleSpriteId].sSinIndex = 128; // 0
    }
    else
    {
        bouncerSpriteId = gBattlerSpriteIds[battler];
        gBattleSpritesDataPtr->healthBoxesData[battler].battlerBounceSpriteId = invisibleSpriteId;
        gBattleSpritesDataPtr->healthBoxesData[battler].battlerIsBouncing = 1;
        gSprites[invisibleSpriteId].sSinIndex = 192; // -1
    }
    gSprites[invisibleSpriteId].sDelta = delta;
    gSprites[invisibleSpriteId].sAmplitude = amplitude;
    gSprites[invisibleSpriteId].sBouncerSpriteId = bouncerSpriteId;
    gSprites[invisibleSpriteId].sWhich = which;
    gSprites[bouncerSpriteId].x2 = 0;
    gSprites[bouncerSpriteId].y2 = 0;
}

void EndBounceEffect(u8 battler, u8 which)
{
    u8 bouncerSpriteId;

    if (which == BOUNCE_HEALTHBOX)
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].healthboxIsBouncing)
            return;

        bouncerSpriteId = gSprites[gBattleSpritesDataPtr->healthBoxesData[battler].healthboxBounceSpriteId].sBouncerSpriteId;
        DestroySprite(&gSprites[gBattleSpritesDataPtr->healthBoxesData[battler].healthboxBounceSpriteId]);
        gBattleSpritesDataPtr->healthBoxesData[battler].healthboxIsBouncing = 0;
    }
    else
    {
        if (!gBattleSpritesDataPtr->healthBoxesData[battler].battlerIsBouncing)
            return;

        bouncerSpriteId = gSprites[gBattleSpritesDataPtr->healthBoxesData[battler].battlerBounceSpriteId].sBouncerSpriteId;
        DestroySprite(&gSprites[gBattleSpritesDataPtr->healthBoxesData[battler].battlerBounceSpriteId]);
        gBattleSpritesDataPtr->healthBoxesData[battler].battlerIsBouncing = 0;
    }

    gSprites[bouncerSpriteId].x2 = 0;
    gSprites[bouncerSpriteId].y2 = 0;
}

static void SpriteCB_BounceEffect(struct Sprite *sprite)
{
    u8 bouncerSpriteId = sprite->sBouncerSpriteId;
    s32 index;

    if (sprite->sWhich == BOUNCE_HEALTHBOX)
        index = sprite->sSinIndex;
    else
        index = sprite->sSinIndex;
    gSprites[bouncerSpriteId].y2 = Sin(index, sprite->sAmplitude) + sprite->sAmplitude;
    sprite->sSinIndex = (sprite->sSinIndex + sprite->sDelta) & 0xFF;
}

void SpriteCB_PlayerThrowInit(struct Sprite *sprite)
{
    StartSpriteAnim(sprite, 1);
    sprite->callback = SpriteCB_PlayerThrowUpdate;
}

void UpdatePlayerPosInThrowAnim(struct Sprite *sprite)
{
    if (sprite->animDelayCounter == 0)
        sprite->centerToCornerVecX = sPlayerThrowXTranslation[sprite->animCmdIndex];
}

static void SpriteCB_PlayerThrowUpdate(struct Sprite *sprite)
{
    UpdatePlayerPosInThrowAnim(sprite);
    if (sprite->animEnded)
        sprite->callback = SpriteCB_Idle;
}

void BeginBattleIntroDummy(void)
{

}

void BeginBattleIntro(void)
{
    BattleStartClearSetData();
    gBattleCommunication[1] = 0;
    gBattleMainFunc = BattleIntroGetMonsData;
}

#if DEBUG
void DebugAutoAdvancePlayerBattleAction(void)
{
    if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
    {
        switch (gBattleStruct->debugAutoActionState)
        {
        case 0:
            gBattleStruct->debugAutoActionState++;
            break;
        case 1:
            gMain.heldKeys = A_BUTTON;
            gMain.newKeys = A_BUTTON;
            gBattleStruct->debugAutoActionState++;
            gBattleStruct->debugAutoActionDelay = 0x40;
            break;
        case 2:
            if (--gBattleStruct->debugAutoActionDelay == 0)
            {
                gMain.heldKeys = A_BUTTON;
                gMain.newKeys = A_BUTTON;
                gBattleStruct->debugAutoActionState++;
                gBattleStruct->debugAutoActionDelay = 0x40;
            }
            break;
        case 3:
            if (--gBattleStruct->debugAutoActionDelay == 0)
            {
                gMain.heldKeys = A_BUTTON;
                gMain.newKeys = A_BUTTON;
                gBattleStruct->debugAutoActionState++;
            }
            break;
        case 4:
            gBattleStruct->debugAutoActionState = 0;
            break;
        }
    }
}
#endif

static void BattleMainCB1(void)
{
#if DEBUG
    if (gDebugBattleFlags & BATTLE_DEBUG_AUTO_ACTIONS)
    {
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            DebugAutoAdvancePlayerBattleAction();
        gBattleMainFunc();
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            gBattlerControllerFuncs[gActiveBattler]();
    }
    else
#endif
    {
        gBattleMainFunc();
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            gBattlerControllerFuncs[gActiveBattler]();
    }
}

static void BattleStartClearSetData(void)
{
    s32 i;
    u32 j;
    u8 *dataPtr;

    TurnValuesCleanUp(FALSE);
    SpecialStatusesClear();

    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        gStatuses3[i] = 0;

        dataPtr = (u8 *)&gDisableStructs[i];
        for (j = 0; j < sizeof(struct DisableStruct); j++)
            dataPtr[j] = 0;

        gDisableStructs[i].isFirstTurn = 2;
        sUnusedBattlersArray[i] = 0;
        gLastMoves[i] = MOVE_NONE;
        gLastLandedMoves[i] = MOVE_NONE;
        gLastHitByType[i] = 0;
        gLastResultingMoves[i] = MOVE_NONE;
        gLastHitBy[i] = 0xFF;
        gLockedMoves[i] = MOVE_NONE;
        gLastPrintedMoves[i] = MOVE_NONE;
        gBattleResources->flags->flags[i] = 0;
    }

    for (i = 0; i < 2; i++)
    {
        gSideStatuses[i] = 0;

        dataPtr = (u8 *)&gSideTimers[i];
        for (j = 0; j < sizeof(struct SideTimer); j++)
            dataPtr[j] = 0;
    }

    gBattlerAttacker = 0;
    gBattlerTarget = 0;
    gBattleWeather = 0;

    dataPtr = (u8 *)&gWishFutureKnock;
    for (i = 0; i < sizeof(struct WishFutureKnock); i++)
        dataPtr[i] = 0;

    gHitMarker = 0;

    if (!(gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_POKEDUDE)) && gSaveBlock2Ptr->optionsBattleSceneOff)
        gHitMarker |= HITMARKER_NO_ANIMATIONS;

    gBattleScripting.battleStyle = gSaveBlock2Ptr->optionsBattleStyle;

    gMultiHitCounter = 0;
    gBattleOutcome = 0;
    gBattleControllerExecFlags = 0;
    gPaydayMoney = 0;
    gBattleResources->battleScriptsStack->size = 0;
    gBattleResources->battleCallbackStack->size = 0;

    for (i = 0; i < BATTLE_COMMUNICATION_ENTRIES_COUNT; i++)
        gBattleCommunication[i] = 0;

    gPauseCounterBattle = 0;
    gBattleMoveDamage = 0;
    gIntroSlideFlags = 0;
    gBattleScripting.animTurn = 0;
    gBattleScripting.animTargetsHit = 0;
    gLeveledUpInBattle = 0;
    gAbsentBattlerFlags = 0;
    gBattleStruct->runTries = 0;
    gBattleStruct->safariRockThrowCounter = 0;
    gBattleStruct->safariBaitThrowCounter = 0;
    *(&gBattleStruct->safariCatchFactor) = gSpeciesInfo[GetMonData(&gEnemyParty[0], MON_DATA_SPECIES)].catchRate * 100 / 1275;
    *(&gBattleStruct->safariEscapeFactor) = gSpeciesInfo[GetMonData(&gEnemyParty[0], MON_DATA_SPECIES)].safariZoneFleeRate * 100 / 1275;
    if (gBattleStruct->safariEscapeFactor <= 1)
        gBattleStruct->safariEscapeFactor = 2;
    gBattleStruct->wildVictorySong = 0;
    gBattleStruct->moneyMultiplier = 1;

    for (i = 0; i < 8; i++)
    {
        *((u8 *)gBattleStruct->lastTakenMove + i) = MOVE_NONE;
        *((u8 *)gBattleStruct->usedHeldItems + i) = ITEM_NONE;
        *((u8 *)gBattleStruct->choicedMove + i) = MOVE_NONE;
        *((u8 *)gBattleStruct->changedItems + i) = ITEM_NONE;
        *(i + 0 * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
        *(i + 1 * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
        *(i + 2 * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
        *(i + 3 * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    }
    *(gBattleStruct->AI_monToSwitchIntoId + 0) = PARTY_SIZE;
    *(gBattleStruct->AI_monToSwitchIntoId + 1) = PARTY_SIZE;
    *(&gBattleStruct->givenExpMons) = 0;
    for (i = 0; i < 11; i++)
        gBattleResults.catchAttempts[i] = 0;
    gBattleResults.battleTurnCounter = 0;
    gBattleResults.playerFaintCounter = 0;
    gBattleResults.opponentFaintCounter = 0;
    gBattleResults.playerSwitchesCounter = 0;
    gBattleResults.numHealingItemsUsed = 0;
    gBattleResults.numRevivesUsed = 0;
    gBattleResults.playerMonWasDamaged = FALSE;
    gBattleResults.usedMasterBall = FALSE;
    gBattleResults.lastOpponentSpecies = SPECIES_NONE;
    gBattleResults.lastUsedMovePlayer = MOVE_NONE;
    gBattleResults.lastUsedMoveOpponent = MOVE_NONE;
    gBattleResults.playerMon1Species = SPECIES_NONE;
    gBattleResults.playerMon2Species = SPECIES_NONE;
    gBattleResults.caughtMonSpecies = SPECIES_NONE;
    for (i = 0; i < POKEMON_NAME_LENGTH; ++i)
    {
        gBattleResults.playerMon1Name[i] = 0;
        gBattleResults.playerMon2Name[i] = 0;
        gBattleResults.caughtMonNick[i] = 0;
    }
#if DEBUG
    gBattleStruct->dbgAICycleMoveTracker[0] = 0;
    gBattleStruct->dbgAICycleMoveTracker[1] = 0;
#endif
}

void SwitchInClearSetData(void)
{
    struct DisableStruct disableStructCopy = gDisableStructs[gActiveBattler];
    s32 i;
    u8 *ptr;

    if (gBattleMoves[gCurrentMove].effect != EFFECT_BATON_PASS)
    {
        for (i = 0; i < NUM_BATTLE_STATS; i++)
            gBattleMons[gActiveBattler].statStages[i] = DEFAULT_STAT_STAGE;
        for (i = 0; i < gBattlersCount; i++)
        {
            if ((gBattleMons[i].status2 & STATUS2_ESCAPE_PREVENTION) && gDisableStructs[i].battlerPreventingEscape == gActiveBattler)
                gBattleMons[i].status2 &= ~STATUS2_ESCAPE_PREVENTION;
            if ((gStatuses3[i] & STATUS3_ALWAYS_HITS) && gDisableStructs[i].battlerWithSureHit == gActiveBattler)
            {
                gStatuses3[i] &= ~STATUS3_ALWAYS_HITS;
                gDisableStructs[i].battlerWithSureHit = 0;
            }
        }
    }
    if (gBattleMoves[gCurrentMove].effect == EFFECT_BATON_PASS)
    {
        gBattleMons[gActiveBattler].status2 &= (STATUS2_CONFUSION | STATUS2_FOCUS_ENERGY | STATUS2_SUBSTITUTE | STATUS2_ESCAPE_PREVENTION | STATUS2_CURSED);
        gStatuses3[gActiveBattler] &= (STATUS3_LEECHSEED_BATTLER | STATUS3_LEECHSEED | STATUS3_ALWAYS_HITS | STATUS3_PERISH_SONG | STATUS3_ROOTED | STATUS3_MUDSPORT | STATUS3_WATERSPORT);
        for (i = 0; i < gBattlersCount; i++)
        {
            if (GetBattlerSide(gActiveBattler) != GetBattlerSide(i)
             && (gStatuses3[i] & STATUS3_ALWAYS_HITS) != 0
             && (gDisableStructs[i].battlerWithSureHit == gActiveBattler))
            {
                gStatuses3[i] &= ~STATUS3_ALWAYS_HITS;
                gStatuses3[i] |= STATUS3_ALWAYS_HITS_TURN(2);
            }
        }
    }
    else
    {
        gBattleMons[gActiveBattler].status2 = 0;
        gStatuses3[gActiveBattler] = 0;
    }

    for (i = 0; i < gBattlersCount; i++)
    {
        if (gBattleMons[i].status2 & STATUS2_INFATUATED_WITH(gActiveBattler))
            gBattleMons[i].status2 &= ~STATUS2_INFATUATED_WITH(gActiveBattler);
        if ((gBattleMons[i].status2 & STATUS2_WRAPPED) && *(gBattleStruct->wrappedBy + i) == gActiveBattler)
            gBattleMons[i].status2 &= ~STATUS2_WRAPPED;
    }

    gActionSelectionCursor[gActiveBattler] = 0;
    gMoveSelectionCursor[gActiveBattler] = 0;

    ptr = (u8 *)&gDisableStructs[gActiveBattler];
    for (i = 0; i < sizeof(struct DisableStruct); i++)
        ptr[i] = 0;

    if (gBattleMoves[gCurrentMove].effect == EFFECT_BATON_PASS)
    {
        gDisableStructs[gActiveBattler].substituteHP = disableStructCopy.substituteHP;
        gDisableStructs[gActiveBattler].battlerWithSureHit = disableStructCopy.battlerWithSureHit;
        gDisableStructs[gActiveBattler].perishSongTimer = disableStructCopy.perishSongTimer;
        gDisableStructs[gActiveBattler].perishSongTimerStartValue = disableStructCopy.perishSongTimerStartValue;
        gDisableStructs[gActiveBattler].battlerPreventingEscape = disableStructCopy.battlerPreventingEscape;
    }

    gMoveResultFlags = 0;
    gDisableStructs[gActiveBattler].isFirstTurn = 2;
    gLastMoves[gActiveBattler] = MOVE_NONE;
    gLastLandedMoves[gActiveBattler] = MOVE_NONE;
    gLastHitByType[gActiveBattler] = 0;
    gLastResultingMoves[gActiveBattler] = MOVE_NONE;
    gLastPrintedMoves[gActiveBattler] = MOVE_NONE;
    gLastHitBy[gActiveBattler] = 0xFF;

    *(gBattleStruct->lastTakenMove + gActiveBattler * 2 + 0) = MOVE_NONE;
    *(gBattleStruct->lastTakenMove + gActiveBattler * 2 + 1) = MOVE_NONE;
    *(0 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(0 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(1 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(1 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(2 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(2 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(3 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(3 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;

    for (i = 0; i < gBattlersCount; i++)
    {
        if (i != gActiveBattler)
        {
            *(gBattleStruct->lastTakenMove + i * 2 + 0) = MOVE_NONE;
            *(gBattleStruct->lastTakenMove + i * 2 + 1) = MOVE_NONE;
        }
        *(i * 8 + gActiveBattler * 2 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
        *(i * 8 + gActiveBattler * 2 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    }

    *((u8 *)(&gBattleStruct->choicedMove[gActiveBattler]) + 0) = MOVE_NONE;
    *((u8 *)(&gBattleStruct->choicedMove[gActiveBattler]) + 1) = MOVE_NONE;

    gBattleResources->flags->flags[gActiveBattler] = 0;
    gCurrentMove = MOVE_NONE;
}

void FaintClearSetData(void)
{
    s32 i;
    u8 *ptr;

    for (i = 0; i < NUM_BATTLE_STATS; i++)
        gBattleMons[gActiveBattler].statStages[i] = DEFAULT_STAT_STAGE;

    gBattleMons[gActiveBattler].status2 = 0;
    gStatuses3[gActiveBattler] = 0;

    for (i = 0; i < gBattlersCount; i++)
    {
        if ((gBattleMons[i].status2 & STATUS2_ESCAPE_PREVENTION) && gDisableStructs[i].battlerPreventingEscape == gActiveBattler)
            gBattleMons[i].status2 &= ~STATUS2_ESCAPE_PREVENTION;
        if (gBattleMons[i].status2 & STATUS2_INFATUATED_WITH(gActiveBattler))
            gBattleMons[i].status2 &= ~STATUS2_INFATUATED_WITH(gActiveBattler);
        if ((gBattleMons[i].status2 & STATUS2_WRAPPED) && *(gBattleStruct->wrappedBy + i) == gActiveBattler)
            gBattleMons[i].status2 &= ~STATUS2_WRAPPED;
    }

    gActionSelectionCursor[gActiveBattler] = 0;
    gMoveSelectionCursor[gActiveBattler] = 0;

    ptr = (u8 *)&gDisableStructs[gActiveBattler];
    for (i = 0; i < sizeof(struct DisableStruct); i++)
        ptr[i] = 0;

    gProtectStructs[gActiveBattler].protected = FALSE;
    gProtectStructs[gActiveBattler].endured = FALSE;
    gProtectStructs[gActiveBattler].noValidMoves = FALSE;
    gProtectStructs[gActiveBattler].helpingHand = FALSE;
    gProtectStructs[gActiveBattler].bounceMove = FALSE;
    gProtectStructs[gActiveBattler].stealMove = FALSE;
    gProtectStructs[gActiveBattler].flag0Unknown = FALSE;
    gProtectStructs[gActiveBattler].prlzImmobility = FALSE;
    gProtectStructs[gActiveBattler].confusionSelfDmg = FALSE;
    gProtectStructs[gActiveBattler].targetNotAffected = FALSE;
    gProtectStructs[gActiveBattler].chargingTurn = FALSE;
    gProtectStructs[gActiveBattler].fleeType = 0;
    gProtectStructs[gActiveBattler].usedImprisonedMove = FALSE;
    gProtectStructs[gActiveBattler].loveImmobility = FALSE;
    gProtectStructs[gActiveBattler].usedDisabledMove = FALSE;
    gProtectStructs[gActiveBattler].usedTauntedMove = FALSE;
    gProtectStructs[gActiveBattler].flag2Unknown = FALSE;
    gProtectStructs[gActiveBattler].flinchImmobility = FALSE;
    gProtectStructs[gActiveBattler].notFirstStrike = FALSE;

    gDisableStructs[gActiveBattler].isFirstTurn = 2;

    gLastMoves[gActiveBattler] = MOVE_NONE;
    gLastLandedMoves[gActiveBattler] = MOVE_NONE;
    gLastHitByType[gActiveBattler] = 0;
    gLastResultingMoves[gActiveBattler] = MOVE_NONE;
    gLastPrintedMoves[gActiveBattler] = MOVE_NONE;
    gLastHitBy[gActiveBattler] = 0xFF;

    *((u8 *)(&gBattleStruct->choicedMove[gActiveBattler]) + 0) = MOVE_NONE;
    *((u8 *)(&gBattleStruct->choicedMove[gActiveBattler]) + 1) = MOVE_NONE;

    *(gBattleStruct->lastTakenMove + gActiveBattler * 2 + 0) = MOVE_NONE;
    *(gBattleStruct->lastTakenMove + gActiveBattler * 2 + 1) = MOVE_NONE;
    *(0 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(0 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(1 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(1 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(2 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(2 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    *(3 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
    *(3 * 2 + gActiveBattler * 8 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;

    for (i = 0; i < gBattlersCount; i++)
    {
        if (i != gActiveBattler)
        {
            *(gBattleStruct->lastTakenMove + i * 2 + 0) = MOVE_NONE;
            *(gBattleStruct->lastTakenMove + i * 2 + 1) = MOVE_NONE;
        }
        *(i * 8 + gActiveBattler * 2 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 0) = 0;
        *(i * 8 + gActiveBattler * 2 + (u8 *)(gBattleStruct->lastTakenMoveFrom) + 1) = 0;
    }
    gBattleResources->flags->flags[gActiveBattler] = 0;
    gBattleMons[gActiveBattler].type1 = gSpeciesInfo[gBattleMons[gActiveBattler].species].types[0];
    gBattleMons[gActiveBattler].type2 = gSpeciesInfo[gBattleMons[gActiveBattler].species].types[1];
}

static void BattleIntroGetMonsData(void)
{
    switch (gBattleCommunication[MULTIUSE_STATE])
    {
    case 0:
        gActiveBattler = gBattleCommunication[1];
        BtlController_EmitGetMonData(BUFFER_A, REQUEST_ALL_BATTLE, 0);
        MarkBattlerForControllerExec(gActiveBattler);
        gBattleCommunication[MULTIUSE_STATE]++;
        break;
    case 1:
        if (gBattleControllerExecFlags == 0)
        {
            gBattleCommunication[1]++;
            if (gBattleCommunication[1] == gBattlersCount)
                gBattleMainFunc = BattleIntroPrepareBackgroundSlide;
            else
                gBattleCommunication[MULTIUSE_STATE] = 0;
        }
        break;
    }
}

static void BattleIntroPrepareBackgroundSlide(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        gActiveBattler = GetBattlerAtPosition(0);
        BtlController_EmitIntroSlide(BUFFER_A, gBattleTerrain);
        MarkBattlerForControllerExec(gActiveBattler);
        gBattleMainFunc = BattleIntroDrawTrainersOrMonsSprites;
        gBattleCommunication[MULTIUSE_STATE] = 0;
        gBattleCommunication[SPRITES_INIT_STATE1] = 0;
    }
}

static void BattleIntroDrawTrainersOrMonsSprites(void)
{
    u8 *ptr;
    s32 i;

    if (gBattleControllerExecFlags)
        return;

    for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
    {
        if ((gBattleTypeFlags & BATTLE_TYPE_SAFARI)
            && GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
        {
            ptr = (u8 *)&gBattleMons[gActiveBattler];
            for (i = 0; i < sizeof(struct BattlePokemon); i++)
                ptr[i] = 0;
        }
        else
        {
            u16 *hpOnSwitchout;

            ptr = (u8 *)&gBattleMons[gActiveBattler];
            for (i = 0; i < sizeof(struct BattlePokemon); i++)
                ptr[i] = gBattleBufferB[gActiveBattler][4 + i];

            gBattleMons[gActiveBattler].type1 = gSpeciesInfo[gBattleMons[gActiveBattler].species].types[0];
            gBattleMons[gActiveBattler].type2 = gSpeciesInfo[gBattleMons[gActiveBattler].species].types[1];
            gBattleMons[gActiveBattler].ability = GetAbilityBySpecies(gBattleMons[gActiveBattler].species, gBattleMons[gActiveBattler].abilityNum);
            hpOnSwitchout = &gBattleStruct->hpOnSwitchout[GetBattlerSide(gActiveBattler)];
            *hpOnSwitchout = gBattleMons[gActiveBattler].hp;
            for (i = 0; i < NUM_BATTLE_STATS; i++)
                gBattleMons[gActiveBattler].statStages[i] = DEFAULT_STAT_STAGE;
            gBattleMons[gActiveBattler].status2 = 0;
        }

        if (GetBattlerPosition(gActiveBattler) == B_POSITION_PLAYER_LEFT)
        {
            BtlController_EmitDrawTrainerPic(BUFFER_A);
            MarkBattlerForControllerExec(gActiveBattler);
        }

        if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        {
            if (GetBattlerPosition(gActiveBattler) == B_POSITION_OPPONENT_LEFT)
            {
                BtlController_EmitDrawTrainerPic(BUFFER_A);
                MarkBattlerForControllerExec(gActiveBattler);
            }
            if (GetBattlerSide(gActiveBattler) == B_SIDE_OPPONENT
                && !(gBattleTypeFlags & (BATTLE_TYPE_EREADER_TRAINER
                                    | BATTLE_TYPE_POKEDUDE
                                    | BATTLE_TYPE_LINK
                                    | BATTLE_TYPE_GHOST
                                    | BATTLE_TYPE_OLD_MAN_TUTORIAL
                                    | BATTLE_TYPE_LEGENDARY)))
            {
                GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[gActiveBattler].species), FLAG_SET_SEEN);
            }
        }
        else
        {
            if (GetBattlerSide(gActiveBattler) == B_SIDE_OPPONENT)
            {
                if (gBattleTypeFlags & (BATTLE_TYPE_GHOST | BATTLE_TYPE_GHOST_UNVEILED))
                {
                    if (!IS_BATTLE_TYPE_GHOST_WITHOUT_SCOPE(gBattleTypeFlags))
                        GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[gActiveBattler].species), FLAG_SET_SEEN);
                }
                else if (!(gBattleTypeFlags & (BATTLE_TYPE_EREADER_TRAINER
                                            | BATTLE_TYPE_POKEDUDE
                                            | BATTLE_TYPE_LINK
                                            | BATTLE_TYPE_GHOST
                                            | BATTLE_TYPE_OLD_MAN_TUTORIAL
                                            | BATTLE_TYPE_LEGENDARY)))
                {
                    GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[gActiveBattler].species), FLAG_SET_SEEN);
                }
                BtlController_EmitLoadMonSprite(0);
                MarkBattlerForControllerExec(gActiveBattler);
            }
        }
        if (gBattleTypeFlags & BATTLE_TYPE_MULTI
            && (GetBattlerPosition(gActiveBattler) == B_POSITION_PLAYER_RIGHT || GetBattlerPosition(gActiveBattler) == B_POSITION_OPPONENT_RIGHT))
        {
            BtlController_EmitDrawTrainerPic(BUFFER_A);
            MarkBattlerForControllerExec(gActiveBattler);
        }
    }
    gBattleMainFunc = BattleIntroDrawPartySummaryScreens;
}

static void BattleIntroDrawPartySummaryScreens(void)
{
    s32 i;
    struct HpAndStatus hpStatus[PARTY_SIZE];

    if (gBattleControllerExecFlags)
        return;

    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetMonData(&gEnemyParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_NONE
             || GetMonData(&gEnemyParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_EGG)
            {
                hpStatus[i].hp = HP_EMPTY_SLOT;
                hpStatus[i].status = 0;
            }
            else
            {
                hpStatus[i].hp = GetMonData(&gEnemyParty[i], MON_DATA_HP);
                hpStatus[i].status = GetMonData(&gEnemyParty[i], MON_DATA_STATUS);
            }
        }
        gActiveBattler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        BtlController_EmitDrawPartyStatusSummary(BUFFER_A, hpStatus, PARTY_SUMM_SKIP_DRAW_DELAY);
        MarkBattlerForControllerExec(gActiveBattler);

        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_NONE
             || GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_EGG)
            {
                hpStatus[i].hp = HP_EMPTY_SLOT;
                hpStatus[i].status = 0;
            }
            else
            {
                hpStatus[i].hp = GetMonData(&gPlayerParty[i], MON_DATA_HP);
                hpStatus[i].status = GetMonData(&gPlayerParty[i], MON_DATA_STATUS);
            }
        }
        gActiveBattler = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        BtlController_EmitDrawPartyStatusSummary(BUFFER_A, hpStatus, PARTY_SUMM_SKIP_DRAW_DELAY);
        MarkBattlerForControllerExec(gActiveBattler);

        gBattleMainFunc = BattleIntroPrintTrainerWantsToBattle;
    }
    else
    {
        // The struct gets set here, but nothing is ever done with it since
        // wild battles don't show the party summary.
        // Still, there's no point in having dead code.

        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_NONE
             || GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG) == SPECIES_EGG)
            {
                hpStatus[i].hp = HP_EMPTY_SLOT;
                hpStatus[i].status = 0;
            }
            else
            {
                hpStatus[i].hp = GetMonData(&gPlayerParty[i], MON_DATA_HP);
                hpStatus[i].status = GetMonData(&gPlayerParty[i], MON_DATA_STATUS);
            }
        }

        gBattleMainFunc = BattleIntroPrintWildMonAttacked;
    }
}

static void BattleIntroPrintTrainerWantsToBattle(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        gActiveBattler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        PrepareStringBattle(STRINGID_INTROMSG, gActiveBattler);
        gBattleMainFunc = BattleIntroPrintOpponentSendsOut;
    }
}

static void BattleIntroPrintWildMonAttacked(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        gBattleMainFunc = BattleIntroPrintPlayerSendsOut;
        PrepareStringBattle(STRINGID_INTROMSG, 0);
        if (IS_BATTLE_TYPE_GHOST_WITH_SCOPE(gBattleTypeFlags))
        {
            gBattleScripting.battler = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            BattleScriptExecute(BattleScript_SilphScopeUnveiled);
        }
    }
}

static void BattleIntroPrintOpponentSendsOut(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        PrepareStringBattle(STRINGID_INTROSENDOUT, GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT));
        gBattleMainFunc = BattleIntroOpponentSendsOutMonAnimation;
    }
}

static void BattleIntroOpponentSendsOutMonAnimation(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
        {
            if (GetBattlerPosition(gActiveBattler) == B_POSITION_OPPONENT_LEFT)
            {
                BtlController_EmitIntroTrainerBallThrow(0);
                MarkBattlerForControllerExec(gActiveBattler);
            }
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI && GetBattlerPosition(gActiveBattler) == B_POSITION_OPPONENT_RIGHT)
            {
                BtlController_EmitIntroTrainerBallThrow(0);
                MarkBattlerForControllerExec(gActiveBattler);
            }
        }
        gBattleMainFunc = BattleIntroRecordMonsToDex;
    }
}

static void BattleIntroRecordMonsToDex(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            if (GetBattlerSide(gActiveBattler) == B_SIDE_OPPONENT
             && !(gBattleTypeFlags & (BATTLE_TYPE_EREADER_TRAINER
                                   | BATTLE_TYPE_POKEDUDE
                                   | BATTLE_TYPE_LINK
                                   | BATTLE_TYPE_GHOST
                                   | BATTLE_TYPE_OLD_MAN_TUTORIAL
                                   | BATTLE_TYPE_LEGENDARY)))
                GetSetPokedexFlag(SpeciesToNationalPokedexNum(gBattleMons[gActiveBattler].species), FLAG_SET_SEEN);
        gBattleMainFunc = BattleIntroPrintPlayerSendsOut;
    }
}

// not used
static void Unused_AutoProgressToIntro(void)
{
    if (gBattleControllerExecFlags == 0)
        gBattleMainFunc = BattleIntroPrintPlayerSendsOut;
}

static void BattleIntroPrintPlayerSendsOut(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        if (!(gBattleTypeFlags & BATTLE_TYPE_SAFARI))
            PrepareStringBattle(STRINGID_INTROSENDOUT, GetBattlerAtPosition(B_POSITION_PLAYER_LEFT));
        gBattleMainFunc = BattleIntroPlayerSendsOutMonAnimation;
    }
}

static void BattleIntroPlayerSendsOutMonAnimation(void)
{
    u32 position;

    if (gBattleControllerExecFlags)
        return;

    for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
    {
        if (GetBattlerPosition(gActiveBattler) == B_POSITION_PLAYER_LEFT)
        {
            BtlController_EmitIntroTrainerBallThrow(0);
            MarkBattlerForControllerExec(gActiveBattler);
        }
        if (gBattleTypeFlags & BATTLE_TYPE_MULTI && GetBattlerPosition(gActiveBattler) == B_POSITION_PLAYER_RIGHT)
        {
            BtlController_EmitIntroTrainerBallThrow(0);
            MarkBattlerForControllerExec(gActiveBattler);
        }
    }
    gBattleStruct->switchInAbilitiesCounter = 0;
    gBattleStruct->switchInItemsCounter = 0;
    gBattleStruct->overworldWeatherDone = FALSE;

    gBattleMainFunc = TryDoEventsBeforeFirstTurn;
}

// Unused
static void BattleIntroSwitchInPlayerMons(void)
{
    if (gBattleControllerExecFlags == 0)
    {
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
        {
            if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
            {
                BtlController_EmitSwitchInAnim(BUFFER_A, gBattlerPartyIndexes[gActiveBattler], FALSE);
                MarkBattlerForControllerExec(gActiveBattler);
            }
        }

        gBattleStruct->switchInAbilitiesCounter = 0;
        gBattleStruct->switchInItemsCounter = 0;
        gBattleStruct->overworldWeatherDone = FALSE;

        gBattleMainFunc = TryDoEventsBeforeFirstTurn;
    }
}

static void TryDoEventsBeforeFirstTurn(void)
{
    s32 i, j;
    u8 effect = 0;

    if (gBattleControllerExecFlags)
        return;

    if (gBattleStruct->switchInAbilitiesCounter == 0)
    {
        for (i = 0; i < gBattlersCount; i++)
            gBattlerByTurnOrder[i] = i;
        for (i = 0; i < gBattlersCount - 1; i++)
            for (j = i + 1; j < gBattlersCount; j++)
                if (GetWhoStrikesFirst(gBattlerByTurnOrder[i], gBattlerByTurnOrder[j], TRUE) != 0)
                    SwapTurnOrder(i, j);
    }
    if (!gBattleStruct->overworldWeatherDone
        && AbilityBattleEffects(0, 0, 0, ABILITYEFFECT_SWITCH_IN_WEATHER, 0) != 0)
    {
        gBattleStruct->overworldWeatherDone = TRUE;
        return;
    }
    // Check all switch in abilities happening from the fastest mon to slowest.
    while (gBattleStruct->switchInAbilitiesCounter < gBattlersCount)
    {
        if (AbilityBattleEffects(ABILITYEFFECT_ON_SWITCHIN, gBattlerByTurnOrder[gBattleStruct->switchInAbilitiesCounter], 0, 0, 0) != 0)
            effect++;
        ++gBattleStruct->switchInAbilitiesCounter;
        if (effect != 0)
            return;
    }
    if (AbilityBattleEffects(ABILITYEFFECT_INTIMIDATE1, 0, 0, 0, 0) != 0)
        return;
    if (AbilityBattleEffects(ABILITYEFFECT_TRACE, 0, 0, 0, 0) != 0)
        return;
    // Check all switch in items having effect from the fastest mon to slowest.
    while (gBattleStruct->switchInItemsCounter < gBattlersCount)
    {
        if (ItemBattleEffects(ITEMEFFECT_ON_SWITCH_IN, gBattlerByTurnOrder[gBattleStruct->switchInItemsCounter], FALSE))
            effect++;
        ++gBattleStruct->switchInItemsCounter;
        if (effect != 0)
            return;
    }
    for (i = 0; i < gBattlersCount; i++) // pointless, ruby leftover
        ;
    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
    {
        *(gBattleStruct->monToSwitchIntoId + i) = PARTY_SIZE;
        gChosenActionByBattler[i] = B_ACTION_NONE;
        gChosenMoveByBattler[i] = MOVE_NONE;
    }
    TurnValuesCleanUp(FALSE);
    SpecialStatusesClear();
    *(&gBattleStruct->absentBattlerFlags) = gAbsentBattlerFlags;
    gBattleMainFunc = HandleTurnActionSelectionState;
    ResetSentPokesToOpponentValue();
    for (i = 0; i < BATTLE_COMMUNICATION_ENTRIES_COUNT; i++)
        gBattleCommunication[i] = 0;
    for (i = 0; i < gBattlersCount; i++)
        gBattleMons[i].status2 &= ~(STATUS2_FLINCHED);
    *(&gBattleStruct->turnEffectsTracker) = 0;
    *(&gBattleStruct->turnEffectsBattlerId) = 0;
    *(&gBattleStruct->wishPerishSongState) = 0;
    *(&gBattleStruct->wishPerishSongBattlerId) = 0;
    gBattleScripting.moveendState = 0;
    gBattleStruct->faintedActionsState = 0;
    gBattleStruct->turnCountersTracker = 0;
    gMoveResultFlags = 0;
    gRandomTurnNumber = Random();
}

static void HandleEndTurn_ContinueBattle(void)
{
    s32 i;

    if (gBattleControllerExecFlags == 0)
    {
        gBattleMainFunc = BattleTurnPassed;
        for (i = 0; i < BATTLE_COMMUNICATION_ENTRIES_COUNT; i++)
            gBattleCommunication[i] = 0;
        for (i = 0; i < gBattlersCount; i++)
        {
            gBattleMons[i].status2 &= ~(STATUS2_FLINCHED);
            if ((gBattleMons[i].status1 & STATUS1_SLEEP) && (gBattleMons[i].status2 & STATUS2_MULTIPLETURNS))
                CancelMultiTurnMoves(i);
        }
        gBattleStruct->turnEffectsTracker = 0;
        gBattleStruct->turnEffectsBattlerId = 0;
        gBattleStruct->wishPerishSongState = 0;
        gBattleStruct->wishPerishSongBattlerId = 0;
        gBattleStruct->turnCountersTracker = 0;
        gMoveResultFlags = 0;
    }
}

void BattleTurnPassed(void)
{
    s32 i;

    TurnValuesCleanUp(TRUE);
    if (gBattleOutcome == 0)
    {
        if (DoFieldEndTurnEffects())
            return;
        if (DoBattlerEndTurnEffects())
            return;
    }
    if (HandleFaintedMonActions())
        return;
    gBattleStruct->faintedActionsState = 0;
    if (HandleWishPerishSongOnTurnEnd())
        return;
    TurnValuesCleanUp(FALSE);
    gHitMarker &= ~(HITMARKER_NO_ATTACKSTRING);
    gHitMarker &= ~(HITMARKER_UNABLE_TO_USE_MOVE);
    gHitMarker &= ~(HITMARKER_PLAYER_FAINTED);
    gHitMarker &= ~(HITMARKER_PASSIVE_DAMAGE);
    gBattleScripting.animTurn = 0;
    gBattleScripting.animTargetsHit = 0;
    gBattleScripting.moveendState = 0;
    gBattleMoveDamage = 0;
    gMoveResultFlags = 0;
    for (i = 0; i < 5; i++)
        gBattleCommunication[i] = 0;
    if (gBattleOutcome != 0)
    {
        gCurrentActionFuncId = B_ACTION_FINISHED;
        gBattleMainFunc = RunTurnActionsFunctions;
        return;
    }
    if (gBattleResults.battleTurnCounter < 0xFF)
        ++gBattleResults.battleTurnCounter;
    for (i = 0; i < gBattlersCount; i++)
    {
        gChosenActionByBattler[i] = B_ACTION_NONE;
        gChosenMoveByBattler[i] = MOVE_NONE;
    }
    for (i = 0; i < MAX_BATTLERS_COUNT; i++)
        *(gBattleStruct->monToSwitchIntoId + i) = PARTY_SIZE;
    *(&gBattleStruct->absentBattlerFlags) = gAbsentBattlerFlags;
    gBattleMainFunc = HandleTurnActionSelectionState;
    gRandomTurnNumber = Random();
}

u8 IsRunningFromBattleImpossible(void)
{
    u8 holdEffect;
    u8 side;
    s32 i;

    if (gBattleMons[gActiveBattler].item == ITEM_ENIGMA_BERRY)
        holdEffect = gEnigmaBerries[gActiveBattler].holdEffect;
    else
        holdEffect = ItemId_GetHoldEffect(gBattleMons[gActiveBattler].item);
    gPotentialItemEffectBattler = gActiveBattler;
    if (holdEffect == HOLD_EFFECT_CAN_ALWAYS_RUN
     || (gBattleTypeFlags & BATTLE_TYPE_LINK)
     || gBattleMons[gActiveBattler].ability == ABILITY_RUN_AWAY)
        return BATTLE_RUN_SUCCESS;
    side = GetBattlerSide(gActiveBattler);
    for (i = 0; i < gBattlersCount; i++)
    {
        if (side != GetBattlerSide(i)
         && gBattleMons[i].ability == ABILITY_SHADOW_TAG)
        {
            gBattleScripting.battler = i;
            gLastUsedAbility = gBattleMons[i].ability;
            gBattleCommunication[MULTISTRING_CHOOSER] = 2;
            return BATTLE_RUN_FAILURE;
        }
        if (side != GetBattlerSide(i)
         && gBattleMons[gActiveBattler].ability != ABILITY_LEVITATE
         && !IS_BATTLER_OF_TYPE(gActiveBattler, TYPE_FLYING)
         && gBattleMons[i].ability == ABILITY_ARENA_TRAP)
        {
            gBattleScripting.battler = i;
            gLastUsedAbility = gBattleMons[i].ability;
            gBattleCommunication[MULTISTRING_CHOOSER] = 2;
            return BATTLE_RUN_FAILURE;
        }
    }
    i = AbilityBattleEffects(ABILITYEFFECT_CHECK_FIELD_EXCEPT_BATTLER, gActiveBattler, ABILITY_MAGNET_PULL, 0, 0);
    if (i != 0 && IS_BATTLER_OF_TYPE(gActiveBattler, TYPE_STEEL))
    {
        gBattleScripting.battler = i - 1;
        gLastUsedAbility = gBattleMons[i - 1].ability;
        gBattleCommunication[MULTISTRING_CHOOSER] = 2;
        return BATTLE_RUN_FAILURE;
    }
    if ((gBattleMons[gActiveBattler].status2 & (STATUS2_ESCAPE_PREVENTION | STATUS2_WRAPPED))
     || (gStatuses3[gActiveBattler] & STATUS3_ROOTED))
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = 0;
        return BATTLE_RUN_FORBIDDEN;
    }
    if (gBattleTypeFlags & BATTLE_TYPE_FIRST_BATTLE)
    {
        gBattleCommunication[MULTISTRING_CHOOSER] = 1;
        return BATTLE_RUN_FORBIDDEN;
    }
    return BATTLE_RUN_SUCCESS;
}

void UpdatePartyOwnerOnSwitch_NonMulti(u8 battler)
{
    s32 i;
    u8 r4, r1;

    for (i = 0; i < 3; i++)
        gBattlePartyCurrentOrder[i] = *(battler * 3 + i + (u8 *)(gBattleStruct->battlerPartyOrders));
    r4 = GetPartyIdFromBattlePartyId(gBattlerPartyIndexes[battler]);
    r1 = GetPartyIdFromBattlePartyId(*(gBattleStruct->monToSwitchIntoId + battler));
    SwitchPartyMonSlots(r4, r1);
    if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
    {
        for (i = 0; i < 3; i++)
        {
            *(battler * 3 + i + (u8 *)(gBattleStruct->battlerPartyOrders)) = gBattlePartyCurrentOrder[i];
            *(BATTLE_PARTNER(battler) * 3 + i + (u8 *)(gBattleStruct->battlerPartyOrders)) = gBattlePartyCurrentOrder[i];
        }
    }
    else
    {
        for (i = 0; i < 3; i++)
            *(battler * 3 + i + (u8 *)(gBattleStruct->battlerPartyOrders)) = gBattlePartyCurrentOrder[i];
    }
}

enum
{
    STATE_BEFORE_ACTION_CHOSEN,
    STATE_WAIT_ACTION_CHOSEN,
    STATE_WAIT_ACTION_CASE_CHOSEN,
    STATE_WAIT_ACTION_CONFIRMED_STANDBY,
    STATE_WAIT_ACTION_CONFIRMED,
    STATE_SELECTION_SCRIPT,
    STATE_WAIT_SET_BEFORE_ACTION,
};

static void HandleTurnActionSelectionState(void)
{
    s32 i;

    gBattleCommunication[ACTIONS_CONFIRMED_COUNT] = 0;
    for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
    {
        u8 position = GetBattlerPosition(gActiveBattler);

        switch (gBattleCommunication[gActiveBattler])
        {
        case STATE_BEFORE_ACTION_CHOSEN: // Choose an action.
            *(gBattleStruct->monToSwitchIntoId + gActiveBattler) = PARTY_SIZE;
            if (gBattleTypeFlags & BATTLE_TYPE_MULTI
             || (position & BIT_FLANK) == B_FLANK_LEFT
             || gBattleStruct->absentBattlerFlags & gBitTable[GetBattlerAtPosition(BATTLE_PARTNER(position))]
             || gBattleCommunication[GetBattlerAtPosition(BATTLE_PARTNER(position))] == STATE_WAIT_ACTION_CONFIRMED)
            {
                if (gBattleStruct->absentBattlerFlags & gBitTable[gActiveBattler])
                {
                    gChosenActionByBattler[gActiveBattler] = B_ACTION_NOTHING_FAINTED;
                    if (!(gBattleTypeFlags & BATTLE_TYPE_MULTI))
                        gBattleCommunication[gActiveBattler] = STATE_WAIT_ACTION_CONFIRMED;
                    else
                        gBattleCommunication[gActiveBattler] = STATE_WAIT_ACTION_CONFIRMED_STANDBY;
                }
                else
                {
                    if (gBattleMons[gActiveBattler].status2 & STATUS2_MULTIPLETURNS
                     || gBattleMons[gActiveBattler].status2 & STATUS2_RECHARGE)
                    {
                        gChosenActionByBattler[gActiveBattler] = B_ACTION_USE_MOVE;
                        gBattleCommunication[gActiveBattler] = STATE_WAIT_ACTION_CONFIRMED_STANDBY;
                    }
                    else
                    {
                        BtlController_EmitChooseAction(0, gChosenActionByBattler[0], gBattleBufferB[0][1] | (gBattleBufferB[0][2] << 8));
                        MarkBattlerForControllerExec(gActiveBattler);
                        gBattleCommunication[gActiveBattler]++;
                    }
                }
            }
            break;
        case STATE_WAIT_ACTION_CHOSEN: // Try to perform an action.
            if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
            {
                gChosenActionByBattler[gActiveBattler] = gBattleBufferB[gActiveBattler][1];
                switch (gBattleBufferB[gActiveBattler][1])
                {
                case B_ACTION_USE_MOVE:
                    if (AreAllMovesUnusable())
                    {
                        gBattleCommunication[gActiveBattler] = STATE_SELECTION_SCRIPT;
                        *(gBattleStruct->selectionScriptFinished + gActiveBattler) = FALSE;
                        *(gBattleStruct->stateIdAfterSelScript + gActiveBattler) = STATE_WAIT_ACTION_CONFIRMED_STANDBY;
                        *(gBattleStruct->moveTarget + gActiveBattler) = gBattleBufferB[gActiveBattler][3];
                        return;
                    }
                    else if (gDisableStructs[gActiveBattler].encoredMove != MOVE_NONE)
                    {
                        gChosenMoveByBattler[gActiveBattler] = gDisableStructs[gActiveBattler].encoredMove;
                        *(gBattleStruct->chosenMovePositions + gActiveBattler) = gDisableStructs[gActiveBattler].encoredMovePos;
                        gBattleCommunication[gActiveBattler] = STATE_WAIT_ACTION_CONFIRMED_STANDBY;
                        return;
                    }
                    else
                    {
                        struct ChooseMoveStruct moveInfo;

                        moveInfo.species = gBattleMons[gActiveBattler].species;
                        moveInfo.monType1 = gBattleMons[gActiveBattler].type1;
                        moveInfo.monType2 = gBattleMons[gActiveBattler].type2;
                        for (i = 0; i < MAX_MON_MOVES; i++)
                        {
                            moveInfo.moves[i] = gBattleMons[gActiveBattler].moves[i];
                            moveInfo.currentPp[i] = gBattleMons[gActiveBattler].pp[i];
                            moveInfo.maxPp[i] = CalculatePPWithBonus(gBattleMons[gActiveBattler].moves[i],
                                                                     gBattleMons[gActiveBattler].ppBonuses,
                                                                     i);
                        }
                        BtlController_EmitChooseMove(0, (gBattleTypeFlags & BATTLE_TYPE_DOUBLE) != 0, FALSE, &moveInfo);
                        MarkBattlerForControllerExec(gActiveBattler);
                    }
                    break;
                case B_ACTION_USE_ITEM:
                    if (gBattleTypeFlags & (BATTLE_TYPE_LINK | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_EREADER_TRAINER))
                    {
                        gSelectionBattleScripts[gActiveBattler] = BattleScript_ActionSelectionItemsCantBeUsed;
                        gBattleCommunication[gActiveBattler] = STATE_SELECTION_SCRIPT;
                        *(gBattleStruct->selectionScriptFinished + gActiveBattler) = FALSE;
                        *(gBattleStruct->stateIdAfterSelScript + gActiveBattler) = STATE_BEFORE_ACTION_CHOSEN;
                        return;
                    }
                    else
                    {
                        BtlController_EmitChooseItem(0, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                        MarkBattlerForControllerExec(gActiveBattler);
                    }
                    break;
                case B_ACTION_SWITCH:
                    *(gBattleStruct->battlerPartyIndexes + gActiveBattler) = gBattlerPartyIndexes[gActiveBattler];
                    if (gBattleMons[gActiveBattler].status2 & (STATUS2_WRAPPED | STATUS2_ESCAPE_PREVENTION) || gStatuses3[gActiveBattler] & STATUS3_ROOTED)
                    {
                        BtlController_EmitChoosePokemon(BUFFER_A, PARTY_ACTION_CANT_SWITCH, 6, ABILITY_NONE, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                    }
                    else if ((i = ABILITY_ON_OPPOSING_FIELD(gActiveBattler, ABILITY_SHADOW_TAG))
                          || ((i = ABILITY_ON_OPPOSING_FIELD(gActiveBattler, ABILITY_ARENA_TRAP))
                              && !IS_BATTLER_OF_TYPE(gActiveBattler, TYPE_FLYING)
                              && gBattleMons[gActiveBattler].ability != ABILITY_LEVITATE)
                          || ((i = AbilityBattleEffects(ABILITYEFFECT_CHECK_FIELD_EXCEPT_BATTLER, gActiveBattler, ABILITY_MAGNET_PULL, 0, 0))
                              && IS_BATTLER_OF_TYPE(gActiveBattler, TYPE_STEEL)))
                    {
                        BtlController_EmitChoosePokemon(BUFFER_A, ((i - 1) << 4) | PARTY_ACTION_ABILITY_PREVENTS, 6, gLastUsedAbility, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                    }
                    else
                    {
                        if (gActiveBattler == 2 && gChosenActionByBattler[0] == B_ACTION_SWITCH)
                            BtlController_EmitChoosePokemon(BUFFER_A, PARTY_ACTION_CHOOSE_MON, *(gBattleStruct->monToSwitchIntoId + 0), ABILITY_NONE, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                        else if (gActiveBattler == 3 && gChosenActionByBattler[1] == B_ACTION_SWITCH)
                            BtlController_EmitChoosePokemon(BUFFER_A, PARTY_ACTION_CHOOSE_MON, *(gBattleStruct->monToSwitchIntoId + 1), ABILITY_NONE, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                        else
                            BtlController_EmitChoosePokemon(BUFFER_A, PARTY_ACTION_CHOOSE_MON, 6, ABILITY_NONE, gBattleStruct->battlerPartyOrders[gActiveBattler]);
                    }
                    MarkBattlerForControllerExec(gActiveBattler);
                    break;
                case B_ACTION_SAFARI_BALL:
                    if (IsPlayerPartyAndPokemonStorageFull())
                    {
                        gSelectionBattleScripts[gActiveBattler] = BattleScript_PrintFullBox;
                        gBattleCommunication[gActiveBattler] = STATE_SELECTION_SCRIPT;
                        *(gBattleStruct->selectionScriptFinished + gActiveBattler) = FALSE;
                        *(gBattleStruct->stateIdAfterSelScript + gActiveBattler) = STATE_BEFORE_ACTION_CHOSEN;
                        return;
                    }
                    break;
                case B_ACTION_CANCEL_PARTNER:
                    gBattleCommunication[gActiveBattler] = STATE_WAIT_SET_BEFORE_ACTION;
                    gBattleCommunication[GetBattlerAtPosition(BATTLE_PARTNER(GetBattlerPosition(gActiveBattler)))] = STATE_BEFORE_ACTION_CHOSEN;
                    BtlController_EmitEndBounceEffect(0);
                    MarkBattlerForControllerExec(gActiveBattler);
                    return;
                }
                if (gBattleTypeFlags & BATTLE_TYPE_TRAINER
                 && !(gBattleTypeFlags & BATTLE_TYPE_LINK)
                 && gBattleBufferB[gActiveBattler][1] == B_ACTION_RUN)
                {
                    BattleScriptExecute(BattleScript_PrintCantRunFromTrainer);
                    gBattleCommunication[gActiveBattler] = STATE_BEFORE_ACTION_CHOSEN;
                }
                else if (IsRunningFromBattleImpossible() != BATTLE_RUN_SUCCESS
                      && gBattleBufferB[gActiveBattler][1] == B_ACTION_RUN)
                {
                    gSelectionBattleScripts[gActiveBattler] = BattleScript_PrintCantEscapeFromBattle;
                    gBattleCommunication[gActiveBattler] = STATE_SELECTION_SCRIPT;
                    *(gBattleStruct->selectionScriptFinished + gActiveBattler) = FALSE;
                    *(gBattleStruct->stateIdAfterSelScript + gActiveBattler) = STATE_BEFORE_ACTION_CHOSEN;
                    return;
                }
                else
                {
                    gBattleCommunication[gActiveBattler]++;
                }
            }
            break;
        case STATE_WAIT_ACTION_CASE_CHOSEN:
            if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
            {
                switch (gChosenActionByBattler[gActiveBattler])
                {
                case B_ACTION_USE_MOVE:
                    switch (gBattleBufferB[gActiveBattler][1])
                    {
                    case 3 ... 9:
                        gChosenActionByBattler[gActiveBattler] = gBattleBufferB[gActiveBattler][1];
                        return;
                    default:
                        if ((gBattleBufferB[gActiveBattler][2] | (gBattleBufferB[gActiveBattler][3] << 8)) == 0xFFFF)
                        {
                            gBattleCommunication[gActiveBattler] = STATE_BEFORE_ACTION_CHOSEN;
                        }
                        else if (TrySetCantSelectMoveBattleScript())
                        {
                            gBattleCommunication[gActiveBattler] = STATE_SELECTION_SCRIPT;
                            *(gBattleStruct->selectionScriptFinished + gActiveBattler) = FALSE;
                            gBattleBufferB[gActiveBattler][1] = 0;
                            *(gBattleStruct->stateIdAfterSelScript + gActiveBattler) = STATE_WAIT_ACTION_CHOSEN;
                            return;
                        }
                        else
                        {
                            *(gBattleStruct->chosenMovePositions + gActiveBattler) = gBattleBufferB[gActiveBattler][2];
                            gChosenMoveByBattler[gActiveBattler] = gBattleMons[gActiveBattler].moves[*(gBattleStruct->chosenMovePositions + gActiveBattler)];
                            *(gBattleStruct->moveTarget + gActiveBattler) = gBattleBufferB[gActiveBattler][3];
                            gBattleCommunication[gActiveBattler]++;
                        }
                        break;
                    }
                    break;
                case B_ACTION_USE_ITEM:
                    if ((gBattleBufferB[gActiveBattler][1] | (gBattleBufferB[gActiveBattler][2] << 8)) == 0)
                    {
                        gBattleCommunication[gActiveBattler] = STATE_BEFORE_ACTION_CHOSEN;
                    }
                    else
                    {
                        gLastUsedItem = (gBattleBufferB[gActiveBattler][1] | (gBattleBufferB[gActiveBattler][2] << 8));
                        gBattleCommunication[gActiveBattler]++;
                    }
                    break;
                case B_ACTION_SWITCH:
                    if (gBattleBufferB[gActiveBattler][1] == PARTY_SIZE)
                    {
                        gBattleCommunication[gActiveBattler] = STATE_BEFORE_ACTION_CHOSEN;
                    }
                    else
                    {
                        *(gBattleStruct->monToSwitchIntoId + gActiveBattler) = gBattleBufferB[gActiveBattler][1];
                        if (gBattleTypeFlags & BATTLE_TYPE_MULTI)
                        {
                            *(gActiveBattler * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 0) &= 0xF;
                            *(gActiveBattler * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 0) |= (gBattleBufferB[gActiveBattler][2] & 0xF0);
                            *(gActiveBattler * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 1) = gBattleBufferB[gActiveBattler][3];
                            *((gActiveBattler ^ BIT_FLANK) * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 0) &= (0xF0);
                            *((gActiveBattler ^ BIT_FLANK) * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 0) |= (gBattleBufferB[gActiveBattler][2] & 0xF0) >> 4;
                            *((gActiveBattler ^ BIT_FLANK) * 3 + (u8 *)(gBattleStruct->battlerPartyOrders) + 2) = gBattleBufferB[gActiveBattler][3];
                        }
                        gBattleCommunication[gActiveBattler]++;
                    }
                    break;
                case B_ACTION_RUN:
                    gHitMarker |= HITMARKER_RUN;
                    gBattleCommunication[gActiveBattler]++;
                    break;
                case B_ACTION_SAFARI_WATCH_CAREFULLY:
                    gBattleCommunication[gActiveBattler]++;
                    break;
                case B_ACTION_SAFARI_BALL:
                    gBattleCommunication[gActiveBattler]++;
                    break;
                case B_ACTION_SAFARI_BAIT:
                case B_ACTION_SAFARI_GO_NEAR:
                    gBattleCommunication[gActiveBattler]++;
                    break;
                case B_ACTION_SAFARI_RUN:
                    gHitMarker |= HITMARKER_RUN;
                    gBattleCommunication[gActiveBattler]++;
                    break;
                case B_ACTION_OLDMAN_THROW:
                    gBattleCommunication[gActiveBattler]++;
                    break;
                }
            }
            break;
        case STATE_WAIT_ACTION_CONFIRMED_STANDBY:
            if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
            {
                if (((gBattleTypeFlags & (BATTLE_TYPE_MULTI | BATTLE_TYPE_DOUBLE)) != BATTLE_TYPE_DOUBLE)
                 || (position & BIT_FLANK) != B_FLANK_LEFT
                 || (*(&gBattleStruct->absentBattlerFlags) & gBitTable[GetBattlerAtPosition(position ^ BIT_FLANK)]))
                    BtlController_EmitLinkStandbyMsg(BUFFER_A, LINK_STANDBY_MSG_STOP_BOUNCE);
                else
                    BtlController_EmitLinkStandbyMsg(BUFFER_A, LINK_STANDBY_STOP_BOUNCE_ONLY);
                MarkBattlerForControllerExec(gActiveBattler);
                gBattleCommunication[gActiveBattler]++;
            }
            break;
        case STATE_WAIT_ACTION_CONFIRMED:
            if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
                ++gBattleCommunication[ACTIONS_CONFIRMED_COUNT];
            break;
        case STATE_SELECTION_SCRIPT:
            if (*(gBattleStruct->selectionScriptFinished + gActiveBattler))
            {
                gBattleCommunication[gActiveBattler] = *(gBattleStruct->stateIdAfterSelScript + gActiveBattler);
            }
            else
            {
                gBattlerAttacker = gActiveBattler;
                gBattlescriptCurrInstr = gSelectionBattleScripts[gActiveBattler];
                if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
                    gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
                gSelectionBattleScripts[gActiveBattler] = gBattlescriptCurrInstr;
            }
            break;
        case STATE_WAIT_SET_BEFORE_ACTION:
            if (!(gBattleControllerExecFlags & ((gBitTable[gActiveBattler]) | (0xF0000000) | (gBitTable[gActiveBattler] << 4) | (gBitTable[gActiveBattler] << 8) | (gBitTable[gActiveBattler] << 0xC))))
                gBattleCommunication[gActiveBattler] = STATE_BEFORE_ACTION_CHOSEN;
            break;
        }
    }
    // Check if everyone chose actions.
    if (gBattleCommunication[ACTIONS_CONFIRMED_COUNT] == gBattlersCount)
        gBattleMainFunc = SetActionsAndBattlersTurnOrder;
}

void SwapTurnOrder(u8 id1, u8 id2)
{
    u32 temp;

    SWAP(gActionsByTurnOrder[id1], gActionsByTurnOrder[id2], temp);
    SWAP(gBattlerByTurnOrder[id1], gBattlerByTurnOrder[id2], temp);
}

u8 GetWhoStrikesFirst(u8 battler1, u8 battler2, bool8 ignoreChosenMoves)
{
    u8 strikesFirst = 0;
    u8 speedMultiplierBattler1 = 0, speedMultiplierBattler2 = 0;
    u32 speedBattler1 = 0, speedBattler2 = 0;
    u8 holdEffect = 0;
    u8 holdEffectParam = 0;
    u16 moveBattler1 = 0, moveBattler2 = 0;

    if (WEATHER_HAS_EFFECT)
    {
        if ((gBattleMons[battler1].ability == ABILITY_SWIFT_SWIM && gBattleWeather & B_WEATHER_RAIN)
            || (gBattleMons[battler1].ability == ABILITY_CHLOROPHYLL && gBattleWeather & B_WEATHER_SUN))
            speedMultiplierBattler1 = 2;
        else
            speedMultiplierBattler1 = 1;
        if ((gBattleMons[battler2].ability == ABILITY_SWIFT_SWIM && gBattleWeather & B_WEATHER_RAIN)
            || (gBattleMons[battler2].ability == ABILITY_CHLOROPHYLL && gBattleWeather & B_WEATHER_SUN))
            speedMultiplierBattler2 = 2;
        else
            speedMultiplierBattler2 = 1;
    }
    else
    {
        speedMultiplierBattler1 = 1;
        speedMultiplierBattler2 = 1;
    }

    speedBattler1 = (gBattleMons[battler1].speed * speedMultiplierBattler1)
                * (gStatStageRatios[gBattleMons[battler1].statStages[STAT_SPEED]][0])
                / (gStatStageRatios[gBattleMons[battler1].statStages[STAT_SPEED]][1]);

    if (gBattleMons[battler1].item == ITEM_ENIGMA_BERRY)
    {
        holdEffect = gEnigmaBerries[battler1].holdEffect;
        holdEffectParam = gEnigmaBerries[battler1].holdEffectParam;
    }
    else
    {
        holdEffect = ItemId_GetHoldEffect(gBattleMons[battler1].item);
        holdEffectParam = ItemId_GetHoldEffectParam(gBattleMons[battler1].item);
    }
    // badge boost
    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK)
     && FlagGet(FLAG_BADGE03_GET)
     && GetBattlerSide(battler1) == B_SIDE_PLAYER)
        speedBattler1 = (speedBattler1 * 110) / 100;
    if (holdEffect == HOLD_EFFECT_MACHO_BRACE)
        speedBattler1 /= 2;
    if (gBattleMons[battler1].status1 & STATUS1_PARALYSIS)
        speedBattler1 /= 4;
#if DEBUG
    if (holdEffect == HOLD_EFFECT_QUICK_CLAW)
    {
        if (gDebugBattleFlags & BATTLE_DEBUG_FORCE_QUICK_CLAW)
            speedBattler1 = UINT_MAX;
        else if (gRandomTurnNumber < (0xFFFF * holdEffectParam) / 100)
            speedBattler1 = UINT_MAX;
    }
#else
    if (holdEffect == HOLD_EFFECT_QUICK_CLAW && gRandomTurnNumber < (0xFFFF * holdEffectParam) / 100)
        speedBattler1 = UINT_MAX;
#endif
    // check second battlerId's speed
    speedBattler2 = (gBattleMons[battler2].speed * speedMultiplierBattler2)
                    * (gStatStageRatios[gBattleMons[battler2].statStages[STAT_SPEED]][0])
                    / (gStatStageRatios[gBattleMons[battler2].statStages[STAT_SPEED]][1]);
    if (gBattleMons[battler2].item == ITEM_ENIGMA_BERRY)
    {
        holdEffect = gEnigmaBerries[battler2].holdEffect;
        holdEffectParam = gEnigmaBerries[battler2].holdEffectParam;
    }
    else
    {
        holdEffect = ItemId_GetHoldEffect(gBattleMons[battler2].item);
        holdEffectParam = ItemId_GetHoldEffectParam(gBattleMons[battler2].item);
    }
    // badge boost
    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK)
     && FlagGet(FLAG_BADGE03_GET)
     && GetBattlerSide(battler2) == B_SIDE_PLAYER)
        speedBattler2 = (speedBattler2 * 110) / 100;
    if (holdEffect == HOLD_EFFECT_MACHO_BRACE)
        speedBattler2 /= 2;
    if (gBattleMons[battler2].status1 & STATUS1_PARALYSIS)
        speedBattler2 /= 4;
#if DEBUG
    if (holdEffect == HOLD_EFFECT_QUICK_CLAW)
    {
        if (gDebugBattleFlags & BATTLE_DEBUG_FORCE_QUICK_CLAW)
            speedBattler2 = UINT_MAX;
        else if (gRandomTurnNumber < (0xFFFF * holdEffectParam) / 100)
            speedBattler2 = UINT_MAX;
    }
#else
    if (holdEffect == HOLD_EFFECT_QUICK_CLAW && gRandomTurnNumber < (0xFFFF * holdEffectParam) / 100)
        speedBattler2 = UINT_MAX;
#endif
    if (ignoreChosenMoves)
    {
        moveBattler1 = MOVE_NONE;
        moveBattler2 = MOVE_NONE;
    }
    else
    {
        if (gChosenActionByBattler[battler1] == B_ACTION_USE_MOVE)
        {
            if (gProtectStructs[battler1].noValidMoves)
                moveBattler1 = MOVE_STRUGGLE;
            else
                moveBattler1 = gBattleMons[battler1].moves[*(gBattleStruct->chosenMovePositions + battler1)];
        }
        else
            moveBattler1 = MOVE_NONE;
        if (gChosenActionByBattler[battler2] == B_ACTION_USE_MOVE)
        {
            if (gProtectStructs[battler2].noValidMoves)
                moveBattler2 = MOVE_STRUGGLE;
            else
                moveBattler2 = gBattleMons[battler2].moves[*(gBattleStruct->chosenMovePositions + battler2)];
        }
        else
            moveBattler2 = MOVE_NONE;
    }
    // both move priorities are different than 0
    if (gBattleMoves[moveBattler1].priority != 0 || gBattleMoves[moveBattler2].priority != 0)
    {
        // both priorities are the same
        if (gBattleMoves[moveBattler1].priority == gBattleMoves[moveBattler2].priority)
        {
            if (speedBattler1 == speedBattler2 && Random() & 1)
                strikesFirst = 2; // same speeds, same priorities
            else if (speedBattler1 < speedBattler2)
                strikesFirst = 1; // battler2 has more speed
            // else battler1 has more speed
        }
        else if (gBattleMoves[moveBattler1].priority < gBattleMoves[moveBattler2].priority)
            strikesFirst = 1; // battler2's move has greater priority
        // else battler1's move has greater priority
    }
    // both priorities are equal to 0
    else
    {
        if (speedBattler1 == speedBattler2 && Random() & 1)
            strikesFirst = 2; // same speeds, same priorities
        else if (speedBattler1 < speedBattler2)
            strikesFirst = 1; // battler2 has more speed
        // else battler1 has more speed
    }
    return strikesFirst;
}

#if !defined(NONMATCHING) && !DEBUG
// The retail build keeps the two loop-carried pointers in r9 and ip; agbcc
// assigns them the other way round and no C formulation flips that choice, so
// the matching build emits the retail instruction stream directly.
__asm__("	.text\n"
        "	.align	2, 0\n"
        "	.global	SetActionsAndBattlersTurnOrder\n"
        "	.type	 SetActionsAndBattlersTurnOrder,function\n"
        "	.thumb_func\n"
        "SetActionsAndBattlersTurnOrder:\n"
        "	push	{r4, r5, r6, r7, lr}\n"
        "	mov	r7, sl\n"
        "	mov	r6, r9\n"
        "	mov	r5, r8\n"
        "	push	{r5, r6, r7}\n"
        "	mov	r3, #0\n"
        "	ldr	r0, .Lp_1491c\n"
        "	ldr	r1, [r0, #0]\n"
        "	mov	r0, #128\n"
        "	and	r0, r1\n"
        "	cmp	r0, #0\n"
        "	beq	.L_14934\n"
        "	ldr	r0, .Lp_14920\n"
        "	strb	r3, [r0, #0]\n"
        "	ldr	r4, .Lp_14924\n"
        "	mov	r8, r0\n"
        "	ldrb	r0, [r4, #0]\n"
        "	cmp	r3, r0\n"
        "	bcc	.L_148f0\n"
        "	b	.L_14b1a\n"
        ".L_148f0:\n"
        "	ldr	r7, .Lp_14928\n"
        "	ldr	r6, .Lp_1492c\n"
        "	mov	r2, r8\n"
        "	ldr	r5, .Lp_14930\n"
        ".L_148f8:\n"
        "	add	r1, r3, r7\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, r0, r6\n"
        "	ldrb	r0, [r0, #0]\n"
        "	strb	r0, [r1, #0]\n"
        "	add	r1, r3, r5\n"
        "	ldrb	r0, [r2, #0]\n"
        "	strb	r0, [r1, #0]\n"
        "	add	r3, #1\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r2, #0]\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	ldrb	r1, [r4, #0]\n"
        "	cmp	r0, r1\n"
        "	bcc	.L_148f8\n"
        "	b	.L_14b1a\n"
        "	.align	2, 0\n"
        ".Lp_1491c:\n"
        "	.word	gBattleTypeFlags\n"
        ".Lp_14920:\n"
        "	.word	gActiveBattler\n"
        ".Lp_14924:\n"
        "	.word	gBattlersCount\n"
        ".Lp_14928:\n"
        "	.word	gActionsByTurnOrder\n"
        ".Lp_1492c:\n"
        "	.word	gChosenActionByBattler\n"
        ".Lp_14930:\n"
        "	.word	gBattlerByTurnOrder\n"
        ".L_14934:\n"
        "	mov	r0, #2\n"
        "	and	r1, r0\n"
        "	cmp	r1, #0\n"
        "	beq	.L_14984\n"
        "	ldr	r0, .Lp_14978\n"
        "	strb	r3, [r0, #0]\n"
        "	ldr	r1, .Lp_1497c\n"
        "	mov	r8, r0\n"
        "	add	r2, r1, #0\n"
        "	ldrb	r2, [r2, #0]\n"
        "	cmp	r3, r2\n"
        "	bcs	.L_14994\n"
        "	ldr	r0, .Lp_14980\n"
        "	ldrb	r1, [r0, #0]\n"
        "	add	r4, r0, #0\n"
        "	cmp	r1, #3\n"
        "	beq	.L_14992\n"
        ".L_14956:\n"
        "	mov	r7, r8\n"
        "	ldrb	r0, [r7, #0]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r7, #0]\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	ldr	r1, .Lp_1497c\n"
        "	ldrb	r1, [r1, #0]\n"
        "	cmp	r0, r1\n"
        "	bcs	.L_14994\n"
        "	ldrb	r0, [r7, #0]\n"
        "	add	r0, r0, r4\n"
        "	ldrb	r0, [r0, #0]\n"
        "	cmp	r0, #3\n"
        "	bne	.L_14956\n"
        "	b	.L_14992\n"
        "	.align	2, 0\n"
        ".Lp_14978:\n"
        "	.word	gActiveBattler\n"
        ".Lp_1497c:\n"
        "	.word	gBattlersCount\n"
        ".Lp_14980:\n"
        "	.word	gChosenActionByBattler\n"
        ".L_14984:\n"
        "	ldr	r0, .Lp_149f8\n"
        "	ldrb	r0, [r0, #0]\n"
        "	ldr	r2, .Lp_149fc\n"
        "	mov	r8, r2\n"
        "	cmp	r0, #3\n"
        "	bne	.L_14994\n"
        "	strb	r3, [r2, #0]\n"
        ".L_14992:\n"
        "	mov	r3, #5\n"
        ".L_14994:\n"
        "	cmp	r3, #5\n"
        "	bne	.L_14a18\n"
        "	ldr	r6, .Lp_14a00\n"
        "	ldr	r1, .Lp_149f8\n"
        "	mov	r3, r8\n"
        "	ldrb	r0, [r3, #0]\n"
        "	add	r0, r0, r1\n"
        "	ldrb	r0, [r0, #0]\n"
        "	strb	r0, [r6, #0]\n"
        "	ldr	r2, .Lp_14a04\n"
        "	ldrb	r0, [r3, #0]\n"
        "	strb	r0, [r2, #0]\n"
        "	mov	r3, #1\n"
        "	mov	r5, #0\n"
        "	add	r4, r1, #0\n"
        "	ldr	r7, .Lp_14a08\n"
        "	mov	sl, r7\n"
        "	ldr	r0, .Lp_14a0c\n"
        "	mov	r9, r0\n"
        "	ldr	r1, .Lp_14a10\n"
        "	mov	ip, r1\n"
        "	ldr	r7, .Lp_14a14\n"
        "	ldrb	r7, [r7, #0]\n"
        "	cmp	r5, r7\n"
        "	bge	.L_149ec\n"
        "	add	r7, r6, #0\n"
        "	add	r6, r4, #0\n"
        "	add	r4, r2, #0\n"
        "	ldr	r2, .Lp_14a14\n"
        ".L_149ce:\n"
        "	mov	r0, r8\n"
        "	ldrb	r0, [r0, #0]\n"
        "	cmp	r5, r0\n"
        "	beq	.L_149e4\n"
        "	add	r1, r3, r7\n"
        "	add	r0, r5, r6\n"
        "	ldrb	r0, [r0, #0]\n"
        "	strb	r0, [r1, #0]\n"
        "	add	r0, r3, r4\n"
        "	strb	r5, [r0, #0]\n"
        "	add	r3, #1\n"
        ".L_149e4:\n"
        "	add	r5, #1\n"
        "	ldrb	r1, [r2, #0]\n"
        "	cmp	r5, r1\n"
        "	blt	.L_149ce\n"
        ".L_149ec:\n"
        "	mov	r2, r9\n"
        "	mov	r3, sl\n"
        "	str	r2, [r3, #0]\n"
        "	mov	r7, ip\n"
        "	ldr	r0, [r7, #0]\n"
        "	b	.L_14b24\n"
        "	.align	2, 0\n"
        ".Lp_149f8:\n"
        "	.word	gChosenActionByBattler\n"
        ".Lp_149fc:\n"
        "	.word	gActiveBattler\n"
        ".Lp_14a00:\n"
        "	.word	gActionsByTurnOrder\n"
        ".Lp_14a04:\n"
        "	.word	gBattlerByTurnOrder\n"
        ".Lp_14a08:\n"
        "	.word	gBattleMainFunc\n"
        ".Lp_14a0c:\n"
        "	.word	CheckFocusPunch_ClearVarsBeforeTurnStarts\n"
        ".Lp_14a10:\n"
        "	.word	gBattleStruct\n"
        ".Lp_14a14:\n"
        "	.word	gBattlersCount\n"
        ".L_14a18:\n"
        "	mov	r0, #0\n"
        "	mov	r1, r8\n"
        "	strb	r0, [r1, #0]\n"
        "	ldr	r2, .Lp_14aa8\n"
        "	ldrb	r0, [r2, #0]\n"
        "	cmp	r0, #0\n"
        "	beq	.L_14a5e\n"
        "	ldr	r6, .Lp_14aac\n"
        "	mov	r2, r8\n"
        "	ldr	r5, .Lp_14ab0\n"
        "	ldr	r4, .Lp_14ab4\n"
        ".L_14a2e:\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, r0, r6\n"
        "	ldrb	r1, [r0, #0]\n"
        "	sub	r0, r1, #1\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	cmp	r0, #1\n"
        "	bhi	.L_14a4c\n"
        "	add	r0, r3, r5\n"
        "	strb	r1, [r0, #0]\n"
        "	add	r1, r3, r4\n"
        "	mov	r7, r8\n"
        "	ldrb	r0, [r7, #0]\n"
        "	strb	r0, [r1, #0]\n"
        "	add	r3, #1\n"
        ".L_14a4c:\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r2, #0]\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	ldr	r1, .Lp_14aa8\n"
        "	ldrb	r1, [r1, #0]\n"
        "	cmp	r0, r1\n"
        "	bcc	.L_14a2e\n"
        ".L_14a5e:\n"
        "	mov	r0, #0\n"
        "	mov	r2, r8\n"
        "	strb	r0, [r2, #0]\n"
        "	ldr	r7, .Lp_14aa8\n"
        "	ldrb	r0, [r7, #0]\n"
        "	cmp	r0, #0\n"
        "	beq	.L_14aa2\n"
        "	ldr	r6, .Lp_14aac\n"
        "	ldr	r5, .Lp_14ab0\n"
        "	ldr	r4, .Lp_14ab4\n"
        ".L_14a72:\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, r0, r6\n"
        "	ldrb	r1, [r0, #0]\n"
        "	sub	r0, r1, #1\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	cmp	r0, #1\n"
        "	bls	.L_14a90\n"
        "	add	r0, r3, r5\n"
        "	strb	r1, [r0, #0]\n"
        "	add	r1, r3, r4\n"
        "	mov	r7, r8\n"
        "	ldrb	r0, [r7, #0]\n"
        "	strb	r0, [r1, #0]\n"
        "	add	r3, #1\n"
        ".L_14a90:\n"
        "	ldrb	r0, [r2, #0]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r2, #0]\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #24\n"
        "	ldr	r1, .Lp_14aa8\n"
        "	ldrb	r1, [r1, #0]\n"
        "	cmp	r0, r1\n"
        "	bcc	.L_14a72\n"
        ".L_14aa2:\n"
        "	mov	r5, #0\n"
        "	b	.L_14b10\n"
        "	.align	2, 0\n"
        ".Lp_14aa8:\n"
        "	.word	gBattlersCount\n"
        ".Lp_14aac:\n"
        "	.word	gChosenActionByBattler\n"
        ".Lp_14ab0:\n"
        "	.word	gActionsByTurnOrder\n"
        ".Lp_14ab4:\n"
        "	.word	gBattlerByTurnOrder\n"
        ".L_14ab8:\n"
        "	add	r4, r5, #1\n"
        "	add	r7, r4, #0\n"
        "	ldrb	r1, [r1, #0]\n"
        "	cmp	r7, r1\n"
        "	bge	.L_14b0e\n"
        "	ldr	r6, .Lp_14b38\n"
        "	lsl	r2, r5, #24\n"
        "	mov	r8, r2\n"
        ".L_14ac8:\n"
        "	ldr	r0, .Lp_14b3c\n"
        "	add	r1, r5, r0\n"
        "	ldrb	r3, [r1, #0]\n"
        "	add	r0, r4, r0\n"
        "	ldrb	r1, [r0, #0]\n"
        "	add	r0, r5, r6\n"
        "	ldrb	r2, [r0, #0]\n"
        "	cmp	r2, #1\n"
        "	beq	.L_14b04\n"
        "	add	r0, r4, r6\n"
        "	ldrb	r0, [r0, #0]\n"
        "	cmp	r0, #1\n"
        "	beq	.L_14b04\n"
        "	cmp	r2, #2\n"
        "	beq	.L_14b04\n"
        "	cmp	r0, #2\n"
        "	beq	.L_14b04\n"
        "	add	r0, r3, #0\n"
        "	mov	r2, #0\n"
        "	bl	GetWhoStrikesFirst\n"
        "	lsl	r0, r0, #24\n"
        "	cmp	r0, #0\n"
        "	beq	.L_14b04\n"
        "	lsl	r1, r4, #24\n"
        "	lsr	r1, r1, #24\n"
        "	mov	r3, r8\n"
        "	lsr	r0, r3, #24\n"
        "	bl	SwapTurnOrder\n"
        ".L_14b04:\n"
        "	add	r4, #1\n"
        "	ldr	r0, .Lp_14b40\n"
        "	ldrb	r0, [r0, #0]\n"
        "	cmp	r4, r0\n"
        "	blt	.L_14ac8\n"
        ".L_14b0e:\n"
        "	add	r5, r7, #0\n"
        ".L_14b10:\n"
        "	ldr	r1, .Lp_14b40\n"
        "	ldrb	r0, [r1, #0]\n"
        "	sub	r0, #1\n"
        "	cmp	r5, r0\n"
        "	blt	.L_14ab8\n"
        ".L_14b1a:\n"
        "	ldr	r1, .Lp_14b44\n"
        "	ldr	r0, .Lp_14b48\n"
        "	str	r0, [r1, #0]\n"
        "	ldr	r0, .Lp_14b4c\n"
        "	ldr	r0, [r0, #0]\n"
        ".L_14b24:\n"
        "	add	r0, #72\n"
        "	mov	r1, #0\n"
        "	strb	r1, [r0, #0]\n"
        "	pop	{r3, r4, r5}\n"
        "	mov	r8, r3\n"
        "	mov	r9, r4\n"
        "	mov	sl, r5\n"
        "	pop	{r4, r5, r6, r7}\n"
        "	pop	{r0}\n"
        "	bx	r0\n"
        "	.align	2, 0\n"
        ".Lp_14b38:\n"
        "	.word	gActionsByTurnOrder\n"
        ".Lp_14b3c:\n"
        "	.word	gBattlerByTurnOrder\n"
        ".Lp_14b40:\n"
        "	.word	gBattlersCount\n"
        ".Lp_14b44:\n"
        "	.word	gBattleMainFunc\n"
        ".Lp_14b48:\n"
        "	.word	CheckFocusPunch_ClearVarsBeforeTurnStarts\n"
        ".Lp_14b4c:\n"
        "	.word	gBattleStruct\n"
        "	.size	 SetActionsAndBattlersTurnOrder, .-SetActionsAndBattlersTurnOrder\n");
#else
void SetActionsAndBattlersTurnOrder(void)
{
    s32 turnOrderId = 0;
    s32 i, j;

    if (gBattleTypeFlags & BATTLE_TYPE_SAFARI)
    {
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
        {
            gActionsByTurnOrder[turnOrderId] = gChosenActionByBattler[gActiveBattler];
            gBattlerByTurnOrder[turnOrderId] = gActiveBattler;
            turnOrderId++;
        }
    }
    else
    {
        if (gBattleTypeFlags & BATTLE_TYPE_LINK)
        {
            for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            {
                if (gChosenActionByBattler[gActiveBattler] == B_ACTION_RUN)
                {
                    turnOrderId = 5;
                    break;
                }
            }
        }
        else if (gChosenActionByBattler[0] == B_ACTION_RUN)
        {
            gActiveBattler = 0;
            turnOrderId = 5;
        }
        if (turnOrderId == 5) // One of battlers wants to run.
        {
            gActionsByTurnOrder[0] = gChosenActionByBattler[gActiveBattler];
            gBattlerByTurnOrder[0] = gActiveBattler;
            turnOrderId = 1;
            for (i = 0; i < gBattlersCount; i++)
            {
                if (i != gActiveBattler)
                {
                    gActionsByTurnOrder[turnOrderId] = gChosenActionByBattler[i];
                    gBattlerByTurnOrder[turnOrderId] = i;
                    turnOrderId++;
                }
            }
            gBattleMainFunc = CheckFocusPunch_ClearVarsBeforeTurnStarts;
            gBattleStruct->focusPunchBattlerId = 0;
            return;
        }
        else
        {
            for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            {
                if (gChosenActionByBattler[gActiveBattler] == B_ACTION_USE_ITEM || gChosenActionByBattler[gActiveBattler] == B_ACTION_SWITCH)
                {
                    gActionsByTurnOrder[turnOrderId] = gChosenActionByBattler[gActiveBattler];
                    gBattlerByTurnOrder[turnOrderId] = gActiveBattler;
                    turnOrderId++;
                }
            }
            for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            {
                if (gChosenActionByBattler[gActiveBattler] != B_ACTION_USE_ITEM && gChosenActionByBattler[gActiveBattler] != B_ACTION_SWITCH)
                {
                    gActionsByTurnOrder[turnOrderId] = gChosenActionByBattler[gActiveBattler];
                    gBattlerByTurnOrder[turnOrderId] = gActiveBattler;
                    turnOrderId++;
                }
            }
            for (i = 0; i < gBattlersCount - 1; i++)
            {
                for (j = i + 1; j < gBattlersCount; j++)
                {
                    u8 battler1 = gBattlerByTurnOrder[i];
                    u8 battler2 = gBattlerByTurnOrder[j];

                    if (gActionsByTurnOrder[i] != B_ACTION_USE_ITEM
                     && gActionsByTurnOrder[j] != B_ACTION_USE_ITEM
                     && gActionsByTurnOrder[i] != B_ACTION_SWITCH
                     && gActionsByTurnOrder[j] != B_ACTION_SWITCH)
                        if (GetWhoStrikesFirst(battler1, battler2, FALSE))
                            SwapTurnOrder(i, j);
                }
            }
        }
    }
    gBattleMainFunc = CheckFocusPunch_ClearVarsBeforeTurnStarts;
    gBattleStruct->focusPunchBattlerId = 0;
}
#endif

static void TurnValuesCleanUp(bool8 var0)
{
    s32 i;
    u8 *dataPtr;

    for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
    {
        if (var0)
        {
            gProtectStructs[gActiveBattler].protected = FALSE;
            gProtectStructs[gActiveBattler].endured = FALSE;
        }
        else
        {
            dataPtr = (u8 *)(&gProtectStructs[gActiveBattler]);
            for (i = 0; i < sizeof(struct ProtectStruct); i++)
                dataPtr[i] = 0;
            if (gDisableStructs[gActiveBattler].isFirstTurn)
                --gDisableStructs[gActiveBattler].isFirstTurn;
            if (gDisableStructs[gActiveBattler].rechargeTimer)
            {
                --gDisableStructs[gActiveBattler].rechargeTimer;
                if (gDisableStructs[gActiveBattler].rechargeTimer == 0)
                    gBattleMons[gActiveBattler].status2 &= ~(STATUS2_RECHARGE);
            }
        }

        if (gDisableStructs[gActiveBattler].substituteHP == 0)
            gBattleMons[gActiveBattler].status2 &= ~(STATUS2_SUBSTITUTE);
    }
    gSideTimers[0].followmeTimer = 0;
    gSideTimers[1].followmeTimer = 0;
}

static void SpecialStatusesClear(void)
{
    for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
    {
        s32 i;
        u8 *dataPtr = (u8 *)(&gSpecialStatuses[gActiveBattler]);

        for (i = 0; i < sizeof(struct SpecialStatus); i++)
            dataPtr[i] = 0;
    }
}

static void CheckFocusPunch_ClearVarsBeforeTurnStarts(void)
{
    if (!(gHitMarker & HITMARKER_RUN))
    {
        while (gBattleStruct->focusPunchBattlerId < gBattlersCount)
        {
            gActiveBattler = gBattlerAttacker = gBattleStruct->focusPunchBattlerId;
            ++gBattleStruct->focusPunchBattlerId;
            if (gChosenMoveByBattler[gActiveBattler] == MOVE_FOCUS_PUNCH
             && !(gBattleMons[gActiveBattler].status1 & STATUS1_SLEEP)
             && !(gDisableStructs[gBattlerAttacker].truantCounter)
             && !(gProtectStructs[gActiveBattler].noValidMoves))
            {
                BattleScriptExecute(BattleScript_FocusPunchSetUp);
                return;
            }
        }
    }
    TryClearRageStatuses();
    gCurrentTurnActionNumber = 0;
    {
        // something stupid needed to match
        u8 zero;

        gCurrentActionFuncId = gActionsByTurnOrder[(zero = 0)];
    }
    gDynamicBasePower = 0;
    gBattleStruct->dynamicMoveType = 0;
    gBattleMainFunc = RunTurnActionsFunctions;
    gBattleCommunication[3] = 0;
    gBattleCommunication[4] = 0;
    gBattleScripting.multihitMoveEffect = 0;
    gBattleResources->battleScriptsStack->size = 0;
}

static void RunTurnActionsFunctions(void)
{
    if (gBattleOutcome != 0)
        gCurrentActionFuncId = B_ACTION_FINISHED;
    *(&gBattleStruct->savedTurnActionNumber) = gCurrentTurnActionNumber;
    sTurnActionsFuncsTable[gCurrentActionFuncId]();

    if (gCurrentTurnActionNumber >= gBattlersCount) // everyone did their actions, turn finished
    {
        gHitMarker &= ~(HITMARKER_PASSIVE_DAMAGE);
        gBattleMainFunc = sEndTurnFuncsTable[gBattleOutcome & 0x7F];
    }
    else
    {
        if (gBattleStruct->savedTurnActionNumber != gCurrentTurnActionNumber) // action turn has been done, clear hitmarker bits for another battlerId
        {
            gHitMarker &= ~(HITMARKER_NO_ATTACKSTRING);
            gHitMarker &= ~(HITMARKER_UNABLE_TO_USE_MOVE);
        }
    }
}

static void HandleEndTurn_BattleWon(void)
{
    gCurrentActionFuncId = 0;
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        gBattleTextBuff1[0] = gBattleOutcome;
        gBattlerAttacker = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        gBattlescriptCurrInstr = BattleScript_LinkBattleWonOrLost;
        gBattleOutcome &= ~(B_OUTCOME_LINK_BATTLE_RAN);
    }
    else if (gBattleTypeFlags & (BATTLE_TYPE_TRAINER_TOWER | BATTLE_TYPE_EREADER_TRAINER | BATTLE_TYPE_BATTLE_TOWER))
    {
        PlayBGM(MUS_VICTORY_TRAINER);
        gBattlescriptCurrInstr = BattleScript_BattleTowerTrainerBattleWon;
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_TRAINER && !(gBattleTypeFlags & BATTLE_TYPE_LINK))
    {
        BattleStopLowHpSound();
        gBattlescriptCurrInstr = BattleScript_LocalTrainerBattleWon;
        switch (gTrainers[gTrainerBattleOpponent_A].trainerClass)
        {
        case TRAINER_CLASS_LEADER:
        case TRAINER_CLASS_CHAMPION:
            PlayBGM(MUS_VICTORY_GYM_LEADER);
            break;
        case TRAINER_CLASS_BOSS:
        case TRAINER_CLASS_TEAM_ROCKET:
        case TRAINER_CLASS_COOLTRAINER:
        case TRAINER_CLASS_ELITE_FOUR:
        case TRAINER_CLASS_GENTLEMAN:
        default:
            PlayBGM(MUS_VICTORY_TRAINER);
            break;
        }
    }
    else
    {
        gBattlescriptCurrInstr = BattleScript_PayDayMoneyAndPickUpItems;
    }
    gBattleMainFunc = HandleEndTurn_FinishBattle;
}

static void HandleEndTurn_BattleLost(void)
{
    gCurrentActionFuncId = 0;
    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        gBattleTextBuff1[0] = gBattleOutcome;
        gBattlerAttacker = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
        gBattlescriptCurrInstr = BattleScript_LinkBattleWonOrLost;
        gBattleOutcome &= ~(B_OUTCOME_LINK_BATTLE_RAN);
    }
    else
    {
        if (gBattleTypeFlags & BATTLE_TYPE_TRAINER && GetTrainerBattleMode() == TRAINER_BATTLE_EARLY_RIVAL)
        {
            if (GetRivalBattleFlags() & RIVAL_BATTLE_HEAL_AFTER)
                gBattleCommunication[MULTISTRING_CHOOSER] = 1; // Dont do white out text
            else
                gBattleCommunication[MULTISTRING_CHOOSER] = 2; // Do white out text
            gBattlerAttacker = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
        }
        else
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = 0;
        }
        gBattlescriptCurrInstr = BattleScript_LocalBattleLost;
    }
    gBattleMainFunc = HandleEndTurn_FinishBattle;
}

static void HandleEndTurn_RanFromBattle(void)
{
    gCurrentActionFuncId = 0;
    switch (gProtectStructs[gBattlerAttacker].fleeType)
    {
    default:
        gBattlescriptCurrInstr = BattleScript_GotAwaySafely;
        break;
    case 1:
        gBattlescriptCurrInstr = BattleScript_SmokeBallEscape;
        break;
    case 2:
        gBattlescriptCurrInstr = BattleScript_RanAwayUsingMonAbility;
        break;
    }
    gBattleMainFunc = HandleEndTurn_FinishBattle;
}

static void HandleEndTurn_MonFled(void)
{
    gCurrentActionFuncId = 0;
    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, gBattlerAttacker, gBattlerPartyIndexes[gBattlerAttacker]);
    gBattlescriptCurrInstr = BattleScript_WildMonFled;
    gBattleMainFunc = HandleEndTurn_FinishBattle;
}

static void HandleEndTurn_FinishBattle(void)
{
    if (gCurrentActionFuncId == B_ACTION_TRY_FINISH || gCurrentActionFuncId == B_ACTION_FINISHED)
    {
        if (!(gBattleTypeFlags & (BATTLE_TYPE_TRAINER_TOWER | BATTLE_TYPE_EREADER_TRAINER | BATTLE_TYPE_OLD_MAN_TUTORIAL | BATTLE_TYPE_BATTLE_TOWER | BATTLE_TYPE_SAFARI | BATTLE_TYPE_FIRST_BATTLE | BATTLE_TYPE_LINK)))
        {
            for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            {
                if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
                {
                    if (gBattleResults.playerMon1Species == SPECIES_NONE)
                    {
                        gBattleResults.playerMon1Species = gBattleMons[gActiveBattler].species;
                        StringCopy(gBattleResults.playerMon1Name, gBattleMons[gActiveBattler].nickname);
                    }
                    else
                    {
                        gBattleResults.playerMon2Species = gBattleMons[gActiveBattler].species;
                        StringCopy(gBattleResults.playerMon2Name, gBattleMons[gActiveBattler].nickname);
                    }
                }
            }
        }
        TrySetQuestLogBattleEvent();
        if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
            ClearRematchStateByTrainerId();
        BeginFastPaletteFade(3);
        FadeOutMapMusic(5);
        gBattleMainFunc = FreeResetData_ReturnToOvOrDoEvolutions;
        gCB2_AfterEvolution = BattleMainCB2;
    }
    else if (gBattleControllerExecFlags == 0)
    {
        gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
    }
}

static void FreeResetData_ReturnToOvOrDoEvolutions(void)
{
    if (!gPaletteFade.active)
    {
        ResetSpriteData();
        if (gLeveledUpInBattle == 0 || gBattleOutcome != B_OUTCOME_WON)
            gBattleMainFunc = ReturnFromBattleToOverworld;
        else
            gBattleMainFunc = TryEvolvePokemon;
        FreeAllWindowBuffers();
#if DEBUG
        if (!(gDebugBattleFlags & BATTLE_DEBUG_USE_EDITOR_SETUP))
#endif
        {
            if (!(gBattleTypeFlags & BATTLE_TYPE_LINK))
            {
                FreeMonSpritesGfx();
                FreeBattleSpritesData();
                FreeBattleResources();
            }
        }
    }
}

static void TryEvolvePokemon(void)
{
    s32 i;

    while (gLeveledUpInBattle != 0)
    {
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (gLeveledUpInBattle & gBitTable[i])
            {
                u16 species;
                u8 levelUpBits = gLeveledUpInBattle;

                levelUpBits &= ~(gBitTable[i]);
                gLeveledUpInBattle = levelUpBits;

                species = GetEvolutionTargetSpecies(&gPlayerParty[i], EVO_MODE_NORMAL, levelUpBits);
                if (species != SPECIES_NONE)
                {
                    gBattleMainFunc = WaitForEvoSceneToFinish;
                    EvolutionScene(&gPlayerParty[i], species, 0x81, i);
                    return;
                }
            }
        }
    }
    gBattleMainFunc = ReturnFromBattleToOverworld;
}

static void WaitForEvoSceneToFinish(void)
{
    if (gMain.callback2 == BattleMainCB2)
        gBattleMainFunc = TryEvolvePokemon;
}

static void ReturnFromBattleToOverworld(void)
{
    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK))
    {
        RandomlyGivePartyPokerus(gPlayerParty);
        PartySpreadPokerus(gPlayerParty);
    }
    if (!(gBattleTypeFlags & BATTLE_TYPE_LINK) || !gReceivedRemoteLinkPlayers)
    {
        gSpecialVar_Result = gBattleOutcome;
        gMain.inBattle = FALSE;
        gMain.callback1 = gPreBattleCallback1;
        if (gBattleTypeFlags & BATTLE_TYPE_ROAMER)
        {
            UpdateRoamerHPStatus(&gEnemyParty[0]);
#if REVISION >= 0xA
            if ((gBattleOutcome == B_OUTCOME_WON) || gBattleOutcome == B_OUTCOME_CAUGHT || gBattleOutcome == B_OUTCOME_DREW)
#else
            if ((gBattleOutcome == B_OUTCOME_WON) || gBattleOutcome == B_OUTCOME_CAUGHT)
#endif
                SetRoamerInactive();
        }
        m4aSongNumStop(SE_LOW_HEALTH);
        SetMainCallback2(gMain.savedCallback);
    }
}

void RunBattleScriptCommands_PopCallbacksStack(void)
{
    if (gCurrentActionFuncId == B_ACTION_TRY_FINISH || gCurrentActionFuncId == B_ACTION_FINISHED)
    {
        if (gBattleResources->battleCallbackStack->size != 0)
            gBattleResources->battleCallbackStack->size--;
        gBattleMainFunc = gBattleResources->battleCallbackStack->function[gBattleResources->battleCallbackStack->size];
    }
    else
    {
        if (gBattleControllerExecFlags == 0)
            gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
    }
}

void RunBattleScriptCommands(void)
{
    if (gBattleControllerExecFlags == 0)
        gBattleScriptingCommandsTable[gBattlescriptCurrInstr[0]]();
}

static void HandleAction_UseMove(void)
{
    u8 side;
    u8 var = 4;

    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    if (*(&gBattleStruct->absentBattlerFlags) & gBitTable[gBattlerAttacker])
    {
        gCurrentActionFuncId = B_ACTION_FINISHED;
        return;
    }
    gCritMultiplier = 1;
    gBattleScripting.dmgMultiplier = 1;
    gBattleStruct->atkCancellerTracker = 0;
    gMoveResultFlags = 0;
    gMultiHitCounter = 0;
    gBattleCommunication[MISS_TYPE] = 0;
    gCurrMovePos = gChosenMovePos = *(gBattleStruct->chosenMovePositions + gBattlerAttacker);
    // choose move
    if (gProtectStructs[gBattlerAttacker].noValidMoves)
    {
        gProtectStructs[gBattlerAttacker].noValidMoves = 0;
        gCurrentMove = gChosenMove = MOVE_STRUGGLE;
        gHitMarker |= HITMARKER_NO_PPDEDUCT;
        *(gBattleStruct->moveTarget + gBattlerAttacker) = GetMoveTarget(MOVE_STRUGGLE, NO_TARGET_OVERRIDE);
    }
    else if (gBattleMons[gBattlerAttacker].status2 & STATUS2_MULTIPLETURNS || gBattleMons[gBattlerAttacker].status2 & STATUS2_RECHARGE)
    {
        gCurrentMove = gChosenMove = gLockedMoves[gBattlerAttacker];
    }
    // encore forces you to use the same move
    else if (gDisableStructs[gBattlerAttacker].encoredMove != MOVE_NONE
          && gDisableStructs[gBattlerAttacker].encoredMove == gBattleMons[gBattlerAttacker].moves[gDisableStructs[gBattlerAttacker].encoredMovePos])
    {
        gCurrentMove = gChosenMove = gDisableStructs[gBattlerAttacker].encoredMove;
        gCurrMovePos = gChosenMovePos = gDisableStructs[gBattlerAttacker].encoredMovePos;
        *(gBattleStruct->moveTarget + gBattlerAttacker) = GetMoveTarget(gCurrentMove, NO_TARGET_OVERRIDE);
    }
    // check if the encored move wasn't overwritten
    else if (gDisableStructs[gBattlerAttacker].encoredMove != MOVE_NONE
          && gDisableStructs[gBattlerAttacker].encoredMove != gBattleMons[gBattlerAttacker].moves[gDisableStructs[gBattlerAttacker].encoredMovePos])
    {
        gCurrMovePos = gChosenMovePos = gDisableStructs[gBattlerAttacker].encoredMovePos;
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
        gDisableStructs[gBattlerAttacker].encoredMove = MOVE_NONE;
        gDisableStructs[gBattlerAttacker].encoredMovePos = 0;
        gDisableStructs[gBattlerAttacker].encoreTimer = 0;
        *(gBattleStruct->moveTarget + gBattlerAttacker) = GetMoveTarget(gCurrentMove, NO_TARGET_OVERRIDE);
    }
    else if (gBattleMons[gBattlerAttacker].moves[gCurrMovePos] != gChosenMoveByBattler[gBattlerAttacker])
    {
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
        *(gBattleStruct->moveTarget + gBattlerAttacker) = GetMoveTarget(gCurrentMove, NO_TARGET_OVERRIDE);
    }
    else
    {
        gCurrentMove = gChosenMove = gBattleMons[gBattlerAttacker].moves[gCurrMovePos];
    }
    if (GetBattlerSide(gBattlerAttacker) == B_SIDE_PLAYER)
        gBattleResults.lastUsedMovePlayer = gCurrentMove;
    else
        gBattleResults.lastUsedMoveOpponent = gCurrentMove;
    // choose target
    side = GetBattlerSide(gBattlerAttacker) ^ BIT_SIDE;
    if (gSideTimers[side].followmeTimer != 0
     && gBattleMoves[gCurrentMove].target == MOVE_TARGET_SELECTED
     && GetBattlerSide(gBattlerAttacker) != GetBattlerSide(gSideTimers[side].followmeTarget)
     && gBattleMons[gSideTimers[side].followmeTarget].hp != 0)
    {
        gBattlerTarget = gSideTimers[side].followmeTarget;
    }
    else if ((gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
          && gSideTimers[side].followmeTimer == 0
          && (gBattleMoves[gCurrentMove].power != 0
             || gBattleMoves[gCurrentMove].target != MOVE_TARGET_USER)
          && gBattleMons[*(gBattleStruct->moveTarget + gBattlerAttacker)].ability != ABILITY_LIGHTNING_ROD
          && gBattleMoves[gCurrentMove].type == TYPE_ELECTRIC)
    {
        side = GetBattlerSide(gBattlerAttacker);
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
            if (side != GetBattlerSide(gActiveBattler)
             && *(gBattleStruct->moveTarget + gBattlerAttacker) != gActiveBattler
             && gBattleMons[gActiveBattler].ability == ABILITY_LIGHTNING_ROD
             && GetBattlerTurnOrderNum(gActiveBattler) < var)
                var = GetBattlerTurnOrderNum(gActiveBattler);
        if (var == 4)
        {
            if (gBattleMoves[gChosenMove].target & MOVE_TARGET_RANDOM)
            {
                if (GetBattlerSide(gBattlerAttacker) == B_SIDE_PLAYER)
                {
                    if (Random() & 1)
                        gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
                    else
                        gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
                }
                else
                {
                    if (Random() & 1)
                        gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
                    else
                        gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
                }
            }
            else
            {
                gBattlerTarget = *(gBattleStruct->moveTarget + gBattlerAttacker);
            }
            if (gAbsentBattlerFlags & gBitTable[gBattlerTarget])
            {
                if (GetBattlerSide(gBattlerAttacker) != GetBattlerSide(gBattlerTarget))
                {
                    gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerTarget) ^ BIT_FLANK);
                }
                else
                {
                    gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerAttacker) ^ BIT_SIDE);
                    if (gAbsentBattlerFlags & gBitTable[gBattlerTarget])
                        gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerTarget) ^ BIT_FLANK);
                }
            }
        }
        else
        {
            gActiveBattler = gBattlerByTurnOrder[var];
            RecordAbilityBattle(gActiveBattler, gBattleMons[gActiveBattler].ability);
            gSpecialStatuses[gActiveBattler].lightningRodRedirected = 1;
            gBattlerTarget = gActiveBattler;
        }
    }
    else if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE
          && gBattleMoves[gChosenMove].target & MOVE_TARGET_RANDOM)
    {
        if (GetBattlerSide(gBattlerAttacker) == B_SIDE_PLAYER)
        {
            if (Random() & 1)
                gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_LEFT);
            else
                gBattlerTarget = GetBattlerAtPosition(B_POSITION_OPPONENT_RIGHT);
        }
        else
        {
            if (Random() & 1)
                gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_LEFT);
            else
                gBattlerTarget = GetBattlerAtPosition(B_POSITION_PLAYER_RIGHT);
        }
        if (gAbsentBattlerFlags & gBitTable[gBattlerTarget]
         && GetBattlerSide(gBattlerAttacker) != GetBattlerSide(gBattlerTarget))
            gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerTarget) ^ BIT_FLANK);
    }
    else
    {
        gBattlerTarget = *(gBattleStruct->moveTarget + gBattlerAttacker);
        if (gAbsentBattlerFlags & gBitTable[gBattlerTarget])
        {
            if (GetBattlerSide(gBattlerAttacker) != GetBattlerSide(gBattlerTarget))
            {
                gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerTarget) ^ BIT_FLANK);
            }
            else
            {
                gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerAttacker) ^ BIT_SIDE);
                if (gAbsentBattlerFlags & gBitTable[gBattlerTarget])
                    gBattlerTarget = GetBattlerAtPosition(GetBattlerPosition(gBattlerTarget) ^ BIT_FLANK);
            }
        }
    }
    gBattlescriptCurrInstr = gBattleScriptsForMoveEffects[gBattleMoves[gCurrentMove].effect];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

static void HandleAction_Switch(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gActionSelectionCursor[gBattlerAttacker] = 0;
    gMoveSelectionCursor[gBattlerAttacker] = 0;
    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, gBattlerAttacker, *(gBattleStruct->battlerPartyIndexes + gBattlerAttacker));
    gBattleScripting.battler = gBattlerAttacker;
    gBattlescriptCurrInstr = BattleScript_ActionSwitch;
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
    if (gBattleResults.playerSwitchesCounter < 255)
        ++gBattleResults.playerSwitchesCounter;
}

#ifndef NONMATCHING
// agbcc picks r1 instead of r6 for one of the literal-pool loads and copies r9
// into r2 before the final store instead of folding it into "add r0, r9", which
// leaves this function 4 bytes longer than the retail build; the matching build
// therefore emits the retail instruction stream directly.
__asm__("	.text\n"
        "	.align	2, 0\n"
        "	.global	HandleAction_UseItem\n"
        "	.type	 HandleAction_UseItem,function\n"
        "	.thumb_func\n"
        "HandleAction_UseItem:\n"
        "	push	{r4, r5, r6, r7, lr}\n"
        "	mov	r7, sl\n"
        "	mov	r6, r9\n"
        "	mov	r5, r8\n"
        "	push	{r5, r6, r7}\n"
        "	ldr	r4, .Lp_15c88\n"
        "	ldr	r2, .Lp_15c8c\n"
        "	ldr	r1, .Lp_15c90\n"
        "	ldr	r0, .Lp_15c94\n"
        "	ldrb	r0, [r0, #0]\n"
        "	add	r0, r0, r1\n"
        "	ldrb	r0, [r0, #0]\n"
        "	strb	r0, [r2, #0]\n"
        "	strb	r0, [r4, #0]\n"
        "	ldr	r0, .Lp_15c98\n"
        "	mov	r1, #0\n"
        "	strh	r1, [r0, #0]\n"
        "	ldr	r0, .Lp_15c9c\n"
        "	strh	r1, [r0, #0]\n"
        "	ldrb	r0, [r4, #0]\n"
        "	bl	ClearFuryCutterDestinyBondGrudge\n"
        "	ldr	r5, .Lp_15ca0\n"
        "	ldr	r2, .Lp_15ca4\n"
        "	ldrb	r1, [r4, #0]\n"
        "	lsl	r1, r1, #9\n"
        "	add	r0, r2, #1\n"
        "	add	r0, r1, r0\n"
        "	ldrb	r3, [r0, #0]\n"
        "	add	r2, #2\n"
        "	add	r1, r1, r2\n"
        "	ldrb	r0, [r1, #0]\n"
        "	lsl	r0, r0, #8\n"
        "	orr	r3, r0\n"
        "	strh	r3, [r5, #0]\n"
        "	add	r1, r3, #0\n"
        "	cmp	r1, #12\n"
        "	bhi	.L_15cb0\n"
        "	ldr	r2, .Lp_15ca8\n"
        "	ldr	r1, .Lp_15cac\n"
        "	ldrh	r0, [r5, #0]\n"
        "	lsl	r0, r0, #2\n"
        "	add	r0, r0, r1\n"
        "	ldr	r0, [r0, #0]\n"
        "	str	r0, [r2, #0]\n"
        "	b	.L_15d10\n"
        "	.align	2, 0\n"
        ".Lp_15c88:\n"
        "	.word	gBattlerAttacker\n"
        ".Lp_15c8c:\n"
        "	.word	gBattlerTarget\n"
        ".Lp_15c90:\n"
        "	.word	gBattlerByTurnOrder\n"
        ".Lp_15c94:\n"
        "	.word	gCurrentTurnActionNumber\n"
        ".Lp_15c98:\n"
        "	.word	gBattle_BG0_X\n"
        ".Lp_15c9c:\n"
        "	.word	gBattle_BG0_Y\n"
        ".Lp_15ca0:\n"
        "	.word	gLastUsedItem\n"
        ".Lp_15ca4:\n"
        "	.word	gBattleBufferB\n"
        ".Lp_15ca8:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15cac:\n"
        "	.word	gBattlescriptsForBallThrow\n"
        ".L_15cb0:\n"
        "	add	r0, r3, #0\n"
        "	sub	r0, #80\n"
        "	lsl	r0, r0, #16\n"
        "	lsr	r0, r0, #16\n"
        "	cmp	r0, #1\n"
        "	bhi	.L_15cd8\n"
        "	ldr	r0, .Lp_15ccc\n"
        "	ldr	r1, .Lp_15cd0\n"
        "	ldr	r1, [r1, #0]\n"
        "	str	r1, [r0, #0]\n"
        "	ldr	r1, .Lp_15cd4\n"
        "	mov	sl, r1\n"
        "	b	.L_15f30\n"
        "	.align	2, 0\n"
        ".Lp_15ccc:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15cd0:\n"
        "	.word	gBattlescriptsForRunningByItem\n"
        ".Lp_15cd4:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15cd8:\n"
        "	mov	r0, #175\n"
        "	lsl	r0, r0, #1\n"
        "	cmp	r1, r0\n"
        "	bne	.L_15cfc\n"
        "	ldr	r0, .Lp_15cf0\n"
        "	ldr	r1, .Lp_15cf4\n"
        "	ldr	r1, [r1, #4]\n"
        "	str	r1, [r0, #0]\n"
        "	ldr	r2, .Lp_15cf8\n"
        "	mov	sl, r2\n"
        "	b	.L_15f30\n"
        "	.align	2, 0\n"
        ".Lp_15cf0:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15cf4:\n"
        "	.word	gBattlescriptsForRunningByItem\n"
        ".Lp_15cf8:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15cfc:\n"
        "	ldrb	r0, [r4, #0]\n"
        "	bl	GetBattlerSide\n"
        "	lsl	r0, r0, #24\n"
        "	cmp	r0, #0\n"
        "	bne	.L_15d24\n"
        "	ldr	r0, .Lp_15d18\n"
        "	ldr	r1, .Lp_15d1c\n"
        "	ldr	r1, [r1, #0]\n"
        "	str	r1, [r0, #0]\n"
        ".L_15d10:\n"
        "	ldr	r0, .Lp_15d20\n"
        "	mov	sl, r0\n"
        "	b	.L_15f30\n"
        "	.align	2, 0\n"
        ".Lp_15d18:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15d1c:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15d20:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15d24:\n"
        "	ldr	r3, .Lp_15d5c\n"
        "	ldrb	r0, [r4, #0]\n"
        "	strb	r0, [r3, #23]\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r0, r0, #25\n"
        "	ldr	r2, .Lp_15d60\n"
        "	ldr	r1, [r2, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r0, #196\n"
        "	ldrb	r0, [r0, #0]\n"
        "	sub	r0, #1\n"
        "	mov	r8, r4\n"
        "	ldr	r6, .Lp_15d64\n"
        "	ldr	r1, .Lp_15d68\n"
        "	mov	r9, r1\n"
        "	mov	ip, r3\n"
        "	add	r7, r2, #0\n"
        "	ldr	r2, .Lp_15d6c\n"
        "	mov	sl, r2\n"
        "	cmp	r0, #4\n"
        "	bls	.L_15d50\n"
        "	b	.L_15f1a\n"
        ".L_15d50:\n"
        "	lsl	r0, r0, #2\n"
        "	ldr	r1, .Lp_15d70\n"
        "	add	r0, r0, r1\n"
        "	ldr	r0, [r0, #0]\n"
        "	mov	pc, r0\n"
        "	.align	2, 0\n"
        ".Lp_15d5c:\n"
        "	.word	gBattleScripting\n"
        ".Lp_15d60:\n"
        "	.word	gBattleStruct\n"
        ".Lp_15d64:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15d68:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15d6c:\n"
        "	.word	gCurrentActionFuncId\n"
        ".Lp_15d70:\n"
        "	.word	.L_15d74\n"
        ".L_15d74:\n"
        "	.word	.L_15f1a\n"
        "	.word	.L_15f1a\n"
        "	.word	.L_15d88\n"
        "	.word	.L_15e1c\n"
        "	.word	.L_15eec\n"
        ".L_15d88:\n"
        "	ldr	r5, .Lp_15dc0\n"
        "	mov	r0, #0\n"
        "	strb	r0, [r5, #5]\n"
        "	ldr	r2, .Lp_15dc4\n"
        "	ldrb	r0, [r2, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	ldr	r1, [r7, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r0, #198\n"
        "	ldrb	r1, [r0, #0]\n"
        "	mov	r0, #1\n"
        "	and	r0, r1\n"
        "	mov	r8, r2\n"
        "	cmp	r0, #0\n"
        "	beq	.L_15dd4\n"
        "	mov	r0, #62\n"
        "	and	r0, r1\n"
        "	ldr	r6, .Lp_15dc8\n"
        "	ldr	r1, .Lp_15dcc\n"
        "	mov	r9, r1\n"
        "	ldr	r2, .Lp_15dd0\n"
        "	mov	sl, r2\n"
        "	cmp	r0, #0\n"
        "	bne	.L_15dba\n"
        "	b	.L_15f1a\n"
        ".L_15dba:\n"
        "	mov	r0, #5\n"
        "	strb	r0, [r5, #5]\n"
        "	b	.L_15f1a\n"
        "	.align	2, 0\n"
        ".Lp_15dc0:\n"
        "	.word	gBattleCommunication\n"
        ".Lp_15dc4:\n"
        "	.word	gBattlerAttacker\n"
        ".Lp_15dc8:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15dcc:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15dd0:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15dd4:\n"
        "	ldr	r6, .Lp_15e10\n"
        "	ldr	r0, .Lp_15e14\n"
        "	mov	r9, r0\n"
        "	ldr	r1, .Lp_15e18\n"
        "	mov	sl, r1\n"
        "	mov	r4, r8\n"
        "	add	r3, r7, #0\n"
        "	add	r2, r5, #0\n"
        ".L_15de4:\n"
        "	ldrb	r1, [r4, #0]\n"
        "	lsr	r1, r1, #1\n"
        "	ldr	r0, [r3, #0]\n"
        "	add	r1, r1, r0\n"
        "	add	r1, #198\n"
        "	ldrb	r0, [r1, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	strb	r0, [r1, #0]\n"
        "	ldrb	r0, [r2, #5]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r2, #5]\n"
        "	ldrb	r0, [r4, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	ldr	r1, [r3, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r0, #198\n"
        "	ldrb	r1, [r0, #0]\n"
        "	mov	r0, #1\n"
        "	and	r0, r1\n"
        "	cmp	r0, #0\n"
        "	beq	.L_15de4\n"
        "	b	.L_15f1a\n"
        "	.align	2, 0\n"
        ".Lp_15e10:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15e14:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15e18:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15e1c:\n"
        "	ldr	r3, .Lp_15e50\n"
        "	mov	r0, #4\n"
        "	strb	r0, [r3, #5]\n"
        "	ldr	r2, .Lp_15e54\n"
        "	ldrb	r0, [r2, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	ldr	r1, [r7, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r6, r0, #0\n"
        "	add	r6, #198\n"
        "	ldrb	r1, [r6, #0]\n"
        "	mov	r0, #128\n"
        "	and	r0, r1\n"
        "	lsl	r0, r0, #24\n"
        "	lsr	r5, r0, #24\n"
        "	mov	r8, r2\n"
        "	cmp	r5, #0\n"
        "	beq	.L_15e64\n"
        "	mov	r0, #5\n"
        "	strb	r0, [r3, #5]\n"
        "	ldr	r6, .Lp_15e58\n"
        "	ldr	r2, .Lp_15e5c\n"
        "	mov	r9, r2\n"
        "	ldr	r0, .Lp_15e60\n"
        "	mov	sl, r0\n"
        "	b	.L_15f1a\n"
        "	.align	2, 0\n"
        ".Lp_15e50:\n"
        "	.word	gBattleCommunication\n"
        ".Lp_15e54:\n"
        "	.word	gBattlerAttacker\n"
        ".Lp_15e58:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15e5c:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15e60:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15e64:\n"
        "	ldr	r3, .Lp_15ed8\n"
        "	mov	r4, #253\n"
        "	strb	r4, [r3, #0]\n"
        "	mov	r0, #5\n"
        "	strb	r0, [r3, #1]\n"
        "	mov	r2, #1\n"
        "	strb	r2, [r3, #2]\n"
        "	mov	r0, #255\n"
        "	strb	r0, [r3, #3]\n"
        "	ldr	r1, .Lp_15edc\n"
        "	strb	r4, [r1, #0]\n"
        "	strb	r5, [r1, #1]\n"
        "	mov	r0, #210\n"
        "	strb	r0, [r1, #2]\n"
        "	strb	r5, [r1, #3]\n"
        "	sub	r0, #211\n"
        "	strb	r0, [r1, #4]\n"
        "	ldrb	r0, [r6, #0]\n"
        "	and	r2, r0\n"
        "	ldr	r6, .Lp_15ee0\n"
        "	ldr	r1, .Lp_15ee4\n"
        "	mov	r9, r1\n"
        "	ldr	r0, .Lp_15ee8\n"
        "	mov	sl, r0\n"
        "	cmp	r2, #0\n"
        "	bne	.L_15ec8\n"
        "	mov	r5, r8\n"
        "	add	r4, r7, #0\n"
        "	add	r2, r3, #0\n"
        ".L_15e9e:\n"
        "	ldrb	r1, [r5, #0]\n"
        "	lsr	r1, r1, #1\n"
        "	ldr	r0, [r4, #0]\n"
        "	add	r1, r1, r0\n"
        "	add	r1, #198\n"
        "	ldrb	r0, [r1, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	strb	r0, [r1, #0]\n"
        "	ldrb	r0, [r2, #2]\n"
        "	add	r0, #1\n"
        "	strb	r0, [r2, #2]\n"
        "	ldrb	r0, [r5, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	ldr	r1, [r4, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r0, #198\n"
        "	ldrb	r1, [r0, #0]\n"
        "	mov	r0, #1\n"
        "	and	r0, r1\n"
        "	cmp	r0, #0\n"
        "	beq	.L_15e9e\n"
        ".L_15ec8:\n"
        "	ldrb	r0, [r3, #2]\n"
        "	add	r0, #14\n"
        "	mov	r1, #0\n"
        "	mov	r2, ip\n"
        "	strb	r0, [r2, #16]\n"
        "	strb	r1, [r2, #17]\n"
        "	b	.L_15f1a\n"
        "	.align	2, 0\n"
        ".Lp_15ed8:\n"
        "	.word	gBattleTextBuff1\n"
        ".Lp_15edc:\n"
        "	.word	gBattleTextBuff2\n"
        ".Lp_15ee0:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15ee4:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15ee8:\n"
        "	.word	gCurrentActionFuncId\n"
        ".L_15eec:\n"
        "	ldr	r0, .Lp_15f00\n"
        "	ldr	r1, [r0, #0]\n"
        "	mov	r0, #1\n"
        "	and	r1, r0\n"
        "	cmp	r1, #0\n"
        "	beq	.L_15f08\n"
        "	ldr	r1, .Lp_15f04\n"
        "	mov	r0, #2\n"
        "	strb	r0, [r1, #5]\n"
        "	b	.L_15f0c\n"
        "	.align	2, 0\n"
        ".Lp_15f00:\n"
        "	.word	gBattleTypeFlags\n"
        ".Lp_15f04:\n"
        "	.word	gBattleCommunication\n"
        ".L_15f08:\n"
        "	ldr	r0, .Lp_15f44\n"
        "	strb	r1, [r0, #5]\n"
        ".L_15f0c:\n"
        "	ldr	r0, .Lp_15f48\n"
        "	mov	r8, r0\n"
        "	ldr	r6, .Lp_15f4c\n"
        "	ldr	r1, .Lp_15f50\n"
        "	mov	r9, r1\n"
        "	ldr	r2, .Lp_15f54\n"
        "	mov	sl, r2\n"
        ".L_15f1a:\n"
        "	mov	r1, r8\n"
        "	ldrb	r0, [r1, #0]\n"
        "	lsr	r0, r0, #1\n"
        "	ldr	r1, [r7, #0]\n"
        "	add	r0, r0, r1\n"
        "	add	r0, #196\n"
        "	ldrb	r0, [r0, #0]\n"
        "	lsl	r0, r0, #2\n"
        "	add	r0, r9\n"
        "	ldr	r0, [r0, #0]\n"
        "	str	r0, [r6, #0]\n"
        ".L_15f30:\n"
        "	mov	r0, #10\n"
        "	mov	r2, sl\n"
        "	strb	r0, [r2, #0]\n"
        "	pop	{r3, r4, r5}\n"
        "	mov	r8, r3\n"
        "	mov	r9, r4\n"
        "	mov	sl, r5\n"
        "	pop	{r4, r5, r6, r7}\n"
        "	pop	{r0}\n"
        "	bx	r0\n"
        "	.align	2, 0\n"
        ".Lp_15f44:\n"
        "	.word	gBattleCommunication\n"
        ".Lp_15f48:\n"
        "	.word	gBattlerAttacker\n"
        ".Lp_15f4c:\n"
        "	.word	gBattlescriptCurrInstr\n"
        ".Lp_15f50:\n"
        "	.word	gBattlescriptsForUsingItem\n"
        ".Lp_15f54:\n"
        "	.word	gCurrentActionFuncId\n"
        "	.size	 HandleAction_UseItem, .-HandleAction_UseItem\n");
#else
void HandleAction_UseItem(void)
{
    gBattlerAttacker = gBattlerTarget = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    ClearFuryCutterDestinyBondGrudge(gBattlerAttacker);
    gLastUsedItem = gBattleBufferB[gBattlerAttacker][1] | (gBattleBufferB[gBattlerAttacker][2] << 8);
    if (gLastUsedItem <= ITEM_PREMIER_BALL) // is ball
    {
        gBattlescriptCurrInstr = gBattlescriptsForBallThrow[gLastUsedItem];
    }
    else if (gLastUsedItem == ITEM_POKE_DOLL || gLastUsedItem == ITEM_FLUFFY_TAIL)
    {
        gBattlescriptCurrInstr = gBattlescriptsForRunningByItem[0];
    }
    else if (gLastUsedItem == ITEM_POKE_FLUTE)
    {
        gBattlescriptCurrInstr = gBattlescriptsForRunningByItem[1];
    }
    else if (GetBattlerSide(gBattlerAttacker) == B_SIDE_PLAYER)
    {
        gBattlescriptCurrInstr = gBattlescriptsForUsingItem[0];
    }
    else
    {
        gBattleScripting.battler = gBattlerAttacker;
        switch (*(gBattleStruct->AI_itemType + (gBattlerAttacker >> 1)))
        {
        case AI_ITEM_FULL_RESTORE:
        case AI_ITEM_HEAL_HP:
            break;
        case AI_ITEM_CURE_CONDITION:
            gBattleCommunication[MULTISTRING_CHOOSER] = 0;
            if (*(gBattleStruct->AI_itemFlags + gBattlerAttacker / 2) & 1)
            {
                if (*(gBattleStruct->AI_itemFlags + gBattlerAttacker / 2) & 0x3E)
                    gBattleCommunication[MULTISTRING_CHOOSER] = 5;
            }
            else
            {
                while (!(*(gBattleStruct->AI_itemFlags + gBattlerAttacker / 2) & 1))
                {
                    *(gBattleStruct->AI_itemFlags + gBattlerAttacker / 2) >>= 1;
                    gBattleCommunication[MULTISTRING_CHOOSER]++;
                }
            }
            break;
        case AI_ITEM_X_STAT:
            gBattleCommunication[MULTISTRING_CHOOSER] = 4;
            if (*(gBattleStruct->AI_itemFlags + (gBattlerAttacker >> 1)) & 0x80)
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = 5;
            }
            else
            {
                PREPARE_STAT_BUFFER(gBattleTextBuff1, STAT_ATK);
                PREPARE_STRING_BUFFER(gBattleTextBuff2, CHAR_X);
                while (!((*(gBattleStruct->AI_itemFlags + (gBattlerAttacker >> 1))) & 1))
                {
                    *(gBattleStruct->AI_itemFlags + gBattlerAttacker / 2) >>= 1;
                    ++gBattleTextBuff1[2];
                }
                gBattleScripting.animArg1 = gBattleTextBuff1[2] + 14;
                gBattleScripting.animArg2 = 0;
            }
            break;
        case AI_ITEM_GUARD_SPECS:
            if (gBattleTypeFlags & BATTLE_TYPE_DOUBLE)
                gBattleCommunication[MULTISTRING_CHOOSER] = 2;
            else
                gBattleCommunication[MULTISTRING_CHOOSER] = 0;
            break;
        }

        gBattlescriptCurrInstr = gBattlescriptsForUsingItem[*(gBattleStruct->AI_itemType + gBattlerAttacker / 2)];
    }
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}
#endif

bool8 TryRunFromBattle(u8 battler)
{
    bool8 effect = FALSE;
    u8 holdEffect;
    u8 speedVar;

    if (gBattleMons[battler].item == ITEM_ENIGMA_BERRY)
        holdEffect = gEnigmaBerries[battler].holdEffect;
    else
        holdEffect = ItemId_GetHoldEffect(gBattleMons[battler].item);
    gPotentialItemEffectBattler = battler;
    if (holdEffect == HOLD_EFFECT_CAN_ALWAYS_RUN)
    {
        gLastUsedItem = gBattleMons[battler].item;
        gProtectStructs[battler].fleeType = FLEE_ITEM;
        effect++;
    }
    else if (gBattleMons[battler].ability == ABILITY_RUN_AWAY)
    {
        gLastUsedAbility = ABILITY_RUN_AWAY;
        gProtectStructs[battler].fleeType = FLEE_ABILITY;
        effect++;
    }
    else if (IS_BATTLE_TYPE_GHOST_WITHOUT_SCOPE(gBattleTypeFlags))
    {
        if (GetBattlerSide(battler) == B_SIDE_PLAYER)
            effect++;
    }
    else
    {
        if (!(gBattleTypeFlags & BATTLE_TYPE_DOUBLE))
        {
            if (gBattleMons[battler].speed < gBattleMons[BATTLE_OPPOSITE(battler)].speed)
            {
                speedVar = (gBattleMons[battler].speed * 128) / (gBattleMons[BATTLE_OPPOSITE(battler)].speed) + (gBattleStruct->runTries * 30);
                if (speedVar > (Random() & 0xFF))
                    effect++;
            }
            else // same speed or faster
            {
                effect++;
            }
        }

        ++gBattleStruct->runTries;
    }
    if (effect != 0)
    {
        gCurrentTurnActionNumber = gBattlersCount;
        gBattleOutcome = B_OUTCOME_RAN;
    }
    return effect;
}

static void HandleAction_Run(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];

    if (gBattleTypeFlags & BATTLE_TYPE_LINK)
    {
        gCurrentTurnActionNumber = gBattlersCount;
        for (gActiveBattler = 0; gActiveBattler < gBattlersCount; gActiveBattler++)
        {
            if (GetBattlerSide(gActiveBattler) == B_SIDE_PLAYER)
            {
                if (gChosenActionByBattler[gActiveBattler] == B_ACTION_RUN)
                    gBattleOutcome |= B_OUTCOME_LOST;
            }
            else
            {
                if (gChosenActionByBattler[gActiveBattler] == B_ACTION_RUN)
                    gBattleOutcome |= B_OUTCOME_WON;
            }
        }
        gBattleOutcome |= B_OUTCOME_LINK_BATTLE_RAN;
    }
    else
    {
        if (GetBattlerSide(gBattlerAttacker) == B_SIDE_PLAYER)
        {
            if (!TryRunFromBattle(gBattlerAttacker)) // failed to run away
            {
                ClearFuryCutterDestinyBondGrudge(gBattlerAttacker);
                gBattleCommunication[MULTISTRING_CHOOSER] = 3;
                gBattlescriptCurrInstr = BattleScript_PrintFailedToRunString;
                gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
            }
        }
        else
        {
            if (gBattleMons[gBattlerAttacker].status2 & (STATUS2_WRAPPED | STATUS2_ESCAPE_PREVENTION))
            {
                gBattleCommunication[MULTISTRING_CHOOSER] = 4;
                gBattlescriptCurrInstr = BattleScript_PrintFailedToRunString;
                gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
            }
            else
            {
                gCurrentTurnActionNumber = gBattlersCount;
                gBattleOutcome = B_OUTCOME_MON_FLED;
            }
        }
    }
}

static void HandleAction_WatchesCarefully(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    if (gBattleStruct->safariRockThrowCounter != 0)
    {
        --gBattleStruct->safariRockThrowCounter;
        if (gBattleStruct->safariRockThrowCounter == 0)
        {
            *(&gBattleStruct->safariCatchFactor) = gSpeciesInfo[GetMonData(gEnemyParty, MON_DATA_SPECIES)].catchRate * 100 / 1275;
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
        }
        else
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_ANGRY;
        }
    }
    else
    {
        if (gBattleStruct->safariBaitThrowCounter != 0)
        {
            --gBattleStruct->safariBaitThrowCounter;
            if (gBattleStruct->safariBaitThrowCounter == 0)
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
            else
                gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_EATING;
        }
        else
        {
            gBattleCommunication[MULTISTRING_CHOOSER] = B_MSG_MON_WATCHING;
        }
    }
    gBattlescriptCurrInstr = gBattlescriptsForSafariActions[0];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

static void HandleAction_SafariZoneBallThrow(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    --gNumSafariBalls;
    gLastUsedItem = ITEM_SAFARI_BALL;
    gBattlescriptCurrInstr = gBattlescriptsForBallThrow[ITEM_SAFARI_BALL];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

static void HandleAction_ThrowBait(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattleStruct->safariBaitThrowCounter += Random() % 5 + 2;
    if (gBattleStruct->safariBaitThrowCounter > 6)
        gBattleStruct->safariBaitThrowCounter = 6;
    gBattleStruct->safariRockThrowCounter = 0;
    gBattleStruct->safariCatchFactor >>= 1;
    if (gBattleStruct->safariCatchFactor <= 2)
        gBattleStruct->safariCatchFactor = 3;
    gBattlescriptCurrInstr = gBattlescriptsForSafariActions[2];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

static void HandleAction_ThrowRock(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattleStruct->safariRockThrowCounter += Random() % 5 + 2;
    if (gBattleStruct->safariRockThrowCounter > 6)
        gBattleStruct->safariRockThrowCounter = 6;
    gBattleStruct->safariBaitThrowCounter = 0;
    gBattleStruct->safariCatchFactor <<= 1;
    if (gBattleStruct->safariCatchFactor > 20)
        gBattleStruct->safariCatchFactor = 20;
    gBattlescriptCurrInstr = gBattlescriptsForSafariActions[1];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
}

static void HandleAction_SafariZoneRun(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    PlaySE(SE_FLEE);
    gCurrentTurnActionNumber = gBattlersCount;
    gBattleOutcome = B_OUTCOME_RAN;
}

static void HandleAction_OldManBallThrow(void)
{
    gBattlerAttacker = gBattlerByTurnOrder[gCurrentTurnActionNumber];
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    PREPARE_MON_NICK_BUFFER(gBattleTextBuff1, gBattlerAttacker, gBattlerPartyIndexes[gBattlerAttacker])
    gBattlescriptCurrInstr = gBattlescriptsForSafariActions[3];
    gCurrentActionFuncId = B_ACTION_EXEC_SCRIPT;
    gActionsByTurnOrder[1] = B_ACTION_FINISHED;
}

static void HandleAction_TryFinish(void)
{
    if (!HandleFaintedMonActions())
    {
        gBattleStruct->faintedActionsState = 0;
        gCurrentActionFuncId = B_ACTION_FINISHED;
    }
}

static void HandleAction_NothingIsFainted(void)
{
    ++gCurrentTurnActionNumber;
    gCurrentActionFuncId = gActionsByTurnOrder[gCurrentTurnActionNumber];
    gHitMarker &= ~(HITMARKER_DESTINYBOND | HITMARKER_IGNORE_SUBSTITUTE | HITMARKER_ATTACKSTRING_PRINTED
                    | HITMARKER_NO_PPDEDUCT | HITMARKER_STATUS_ABILITY_EFFECT | HITMARKER_IGNORE_ON_AIR
                    | HITMARKER_IGNORE_UNDERGROUND | HITMARKER_IGNORE_UNDERWATER | HITMARKER_PASSIVE_DAMAGE
                    | HITMARKER_OBEYS | HITMARKER_WAKE_UP_CLEAR | HITMARKER_SYNCHRONISE_EFFECT
                    | HITMARKER_CHARGING | HITMARKER_NEVER_SET);
}

static void HandleAction_ActionFinished(void)
{
    ++gCurrentTurnActionNumber;
    gCurrentActionFuncId = gActionsByTurnOrder[gCurrentTurnActionNumber];
    SpecialStatusesClear();
    gHitMarker &= ~(HITMARKER_DESTINYBOND | HITMARKER_IGNORE_SUBSTITUTE | HITMARKER_ATTACKSTRING_PRINTED
                    | HITMARKER_NO_PPDEDUCT | HITMARKER_STATUS_ABILITY_EFFECT | HITMARKER_IGNORE_ON_AIR
                    | HITMARKER_IGNORE_UNDERGROUND | HITMARKER_IGNORE_UNDERWATER | HITMARKER_PASSIVE_DAMAGE
                    | HITMARKER_OBEYS | HITMARKER_WAKE_UP_CLEAR | HITMARKER_SYNCHRONISE_EFFECT
                    | HITMARKER_CHARGING | HITMARKER_NEVER_SET);
    gCurrentMove = MOVE_NONE;
    gBattleMoveDamage = 0;
    gMoveResultFlags = 0;
    gBattleScripting.animTurn = 0;
    gBattleScripting.animTargetsHit = 0;
    gLastLandedMoves[gBattlerAttacker] = 0;
    gLastHitByType[gBattlerAttacker] = 0;
    gBattleStruct->dynamicMoveType = 0;
    gDynamicBasePower = 0;
    gBattleScripting.moveendState = 0;
    gBattleCommunication[MOVE_EFFECT_BYTE] = 0;
    gBattleCommunication[ACTIONS_CONFIRMED_COUNT] = 0;
    gBattleScripting.multihitMoveEffect = 0;
    gBattleResources->battleScriptsStack->size = 0;
}
