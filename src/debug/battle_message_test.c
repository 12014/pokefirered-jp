#include "global.h"
#if DEBUG
#include "gflib.h"
#include "battle.h"
#include "battle_bg.h"
#include "battle_message.h"
#include "battle_script_commands.h"
#include "characters.h"
#include "help_system.h"
#include "m4a.h"
#include "scanline_effect.h"
#include "task.h"
#include "constants/moves.h"

static void CB2_BattleMessageTest(void);
static void Task_BattleMessageTest(u8 taskId);
static void BufferTestBattleString(u16 index);
static u32 ExpandTestBattleString(const u8 *src);
static u32 ExpandTestBattlePlaceholders(const u8 *src, u8 *dst);
static void PrintBattleMessageTestText(const u8 *text, u8 style, u8 windowId);

static const u8 sBattleMessageNames[][30] =
{
    _(" TrainerLoseMsg"),
    _(" KeikentiGetMsg"),
    _(" LevelUpMsg"),
    _(" WazaOboeMsg"),
    _(" WazaOboeMsg2"),
    _(" WazaOboeMsg3"),
    _(" WazaWasureMsg"),
    _(" WazaWasureMsg3"),
    _(" WazaAkirameMsg"),
    _(" WazaAkirameMsg2"),
    _(" MonomaneMsg"),
    _(" NoHitMsg"),
    _(" MamoruNoHitMsg"),
    _(" NouryokuNoUpMsg"),
    _(" HushiginamamoriNoHitMsg"),
    _(" KoukanaiMsg"),
    _(" KizetsuMsgA"),
    _(" KizetsuMsgD"),
    _(" OkodukaiMsg"),
    _(" LoseMsg1"),
    _(" LoseMsg2"),
    _(" EscapeNGMsg3"),
    _(" RenzokuHitMsg"),
    _(" SleepBeginMsg"),
    _(" SpeabiSleepBeginMsg"),
    _(" AlreadySleepMsg"),
    _(" AlreadySleepMsgA"),
    _(" SippaiMsg"),
    _(" DokuMsg1"),
    _(" SpeabiDokuMsg"),
    _(" DokuMsg2"),
    _(" DokuMsg3"),
    _(" DokuMsg4"),
    _(" SuckMsg"),
    _(" YakedoMsg1"),
    _(" SpeabiYakedoMsg"),
    _(" YakedoMsg2"),
    _(" KooriMsg1"),
    _(" SpeabiKooriMsg"),
    _(" KooriMsg2"),
    _(" KooriMsg3"),
    _(" MeltMsg"),
    _(" MeltMsg2"),
    _(" MahiMsg1"),
    _(" SpeabiMahiMsg"),
    _(" MahiMsg2"),
    _(" MahiMsg3"),
    _(" NoMahiMsg"),
    _(" YumekuiMsg"),
    _(" KoreijouMsg1"),
    _(" KoreijouMsg2"),
    _(" KoukagireMsg1"),
    _(" KoukagireMsg2"),
    _(" KonranMsg1"),
    _(" KonranMsg3"),
    _(" KonranMsg4"),
    _(" KonranMsg5"),
    _(" MeromeroMsg1"),
    _(" MeromeroMsg2"),
    _(" MeromeroMsg3"),
    _(" FukitobasuMsg"),
    _(" TextureMsg"),
    _(" HirumuMsg"),
    _(" JikosaiseiMsg"),
    _(" MantanMsg"),
    _(" TokusyuGuardMsg"),
    _(" ButsuriGuardMsg"),
    _(" ShinpiMsg"),
    _(" ShinpiGuardMsg"),
    _(" ShinpiEndMsg"),
    _(" NemuruMsg1"),
    _(" NemuruMsg2"),
    _(" KamaitachiMsg"),
    _(" SolarbeamMsg"),
    _(" RocketzutukiMsg"),
    _(" GodbirdMsg"),
    _(" KyuukoukaMsg"),
    _(" AnawohoruMsg"),
    _(" ShimeMsg"),
    _(" UzuMsg"),
    _(" MakitsukiMsg"),
    _(" KaraMsg"),
    _(" ShimeKeizokuMsg"),
    _(" ShimeEndMsg"),
    _(" TobigeriMissMsg"),
    _(" ShiroikiriMsg"),
    _(" ShiroikiriGuardMsg"),
    _(" KiaidameMsg"),
    _(" HanekaeriMsg"),
    _(" MamoruMsg"),
    _(" SunaarashiMsg2"),
    _(" ArareMsg2"),
    _(" YadorigiMsg"),
    _(" KawashitaMsg"),
    _(" YadorigiMsg2"),
    _(" SleepMsg1"),
    _(" SleepMsg2"),
    _(" SleepMsg3"),
    _(" SleepMsg4"),
    _(" SawaguMsg1"),
    _(" SawaguMsg2"),
    _(" OtonashikuMsg"),
    _(" SawaguMsg3"),
    _(" TakuwaeruMsg1"),
    _(" TakuwaeruMsg2"),
    _(" SleepNGMsg1"),
    _(" SleepNGMsg2"),
    _(" SleepNGMsg3"),
    _(" GamanMsg1"),
    _(" GamanMsg2"),
    _(" AbareruEndMsg"),
    _(" NekonikobanMsg2"),
    _(" ZenzenMsg"),
    _(" HenshinMsg"),
    _(" MigawariMsg"),
    _(" MigawariAlreadyMsg"),
    _(" MigawariHitMsg"),
    _(" MigawariEndMsg"),
    _(" HandouMsg"),
    _(" IkariMsg"),
    _(" KanashibariMsg"),
    _(" KanashibariMsg2"),
    _(" KanashibariEndMsg"),
    _(" EncoreMsg"),
    _(" EncoreEndMsg"),
    _(" LockOnMsg"),
    _(" SketchMsg"),
    _(" MichidureMsg1"),
    _(" MichidureMsg2"),
    _(" UramiMsg"),
    _(" DorobouMsg"),
    _(" KuroimanazashiMsg"),
    _(" AkumuMsg1"),
    _(" AkumuMsg2"),
    _(" NoroiMsg1"),
    _(" NoroiMsg2"),
    _(" MakibishiMsg1"),
    _(" MakibishiMsg2"),
    _(" MiyaburuMsg"),
    _(" HorobinoutaMsg2"),
    _(" KoraeruMsg"),
    _(" KoraetaMsg"),
    _(" MagnitudeMsg"),
    _(" HaradaikoMsg"),
    _(" JikoanjiMsg"),
    _(" ShimeEscapeMsg"),
    _(" YadorigiEscapeMsg"),
    _(" MakibishiEscapeMsg"),
    _(" TeleportMsg"),
    _(" MiraiyochiMsg1"),
    _(" MiraiyochiMsg2"),
    _(" HukurodatakiMsg"),
    _(" KonoyubitomareMsg"),
    _(" JuudenMsg"),
    _(" ShizennochikaraMsg"),
    _(" RefleshMsg"),
    _(" WaruagakiMsg"),
    _(" IchamonMsg"),
    _(" IchamonMsg2"),
    _(" KiaiPunchMsg"),
    _(" ChouhatsuMsg"),
    _(" ChouhatsuMsg2"),
    _(" TedasukeMsg"),
    _(" TrickMsg"),
    _(" NarikiriMsg"),
    _(" NegaigotoMsg"),
    _(" NegaigotoMsg2"),
    _(" NewoharuMsg"),
    _(" NewoharuMsg2"),
    _(" NewoharareMsg"),
    _(" AkubiMsg"),
    _(" HatakiotosuMsg"),
    _(" SkillSwapMsg"),
    _(" HuuinMsg"),
    _(" HuuinMsg2"),
    _(" OnnenMsg"),
    _(" OnnenMsg2"),
    _(" MagicCortMsg"),
    _(" MagicCortMsg2"),
    _(" YokodoriMsg"),
    _(" YokodoriMsg2"),
    _(" AmehurashiMsg"),
    _(" KasokusoutiMsg"),
    _(" GanzyouMsg"),
    _(" ShimerikeMsg"),
    _(" HPKaifukuMsg"),
    _(" HensyokuMsg"),
    _(" JuunanMsg"),
    _(" DonkanMsg"),
    _(" MenekiMsg"),
    _(" MypaceMsg"),
    _(" MoraibiMsg"),
    _(" KyuubanMsg"),
    _(" IkakuMsg"),
    _(" ClearBodyMsg"),
    _(" SamehadaMsg"),
    _(" TraceMsg"),
    _(" GuntoMsg"),
    _(" AgattaMsg"),
    _(" GakuttoMsg"),
    _(" SagattaMsg"),
    _(" CondUpMsgA"),
    _(" CondUpMsgD"),
    _(" CondDownMsgA"),
    _(" CondDownMsgD"),
    _(" CriticalMsg"),
    _(" IchigekiMsg"),
    _(" WazaWasureMsg2"),
    _(" WazaWasureMsg4"),
    _(" ImahitotsuMsg"),
    _(" BatsugunMsg"),
    _(" EscapeMsg"),
    _(" EnemyEscapeMsg"),
    _(" TrainerEscapeMsg"),
    _(" EscapeNGMsg1"),
    _(" EscapeNGMsg2"),
    _(" NanimookoranMsg"),
    _(" UmakukimaranMsg"),
    _(" KonranMsg2"),
    _(" OumuNGMsg"),
    _(" AmeMsg"),
    _(" OoAmeMsg"),
    _(" AmagoiKeep1Msg"),
    _(" AmagoiKeep2Msg"),
    _(" AmagoiEndMsg"),
    _(" SunaarashiMsg"),
    _(" SunaarashiKeepMsg"),
    _(" SunaarashiEndMsg"),
    _(" NihonbareMsg"),
    _(" NihonbareKeepMsg"),
    _(" NihonbareEndMsg"),
    _(" ArareMsg"),
    _(" ArareKeepMsg"),
    _(" ArareEndMsg"),
    _(" HakidasuMsg"),
    _(" NomikomuMsg"),
    _(" NeppuuMsg"),
    _(" KuroikiriMsg"),
    _(" NekonikobanMsg1"),
    _(" MigawariNGMsg"),
    _(" ItamiwakeMsg"),
    _(" IyashinosuzuMsg"),
    _(" HorobinoutaMsg1"),
    _(" PPNoneMsg"),
    _(" PPNoneMsg2"),
    _(" ItemUseMsg"),
    _(" DemoItemUseMsg"),
    _(" TrainerMonsMsg1"),
    _(" TrainerMonsMsg2"),
    _(" GetFailMsg1"),
    _(" GetFailMsg2"),
    _(" GetFailMsg3"),
    _(" GetFailMsg4"),
    _(" GetFailMsg5"),
    _(" GetFailMsg6"),
    _(" GetSuccessMsg"),
    _(" DemoGetSuccessMsg"),
    _(" NickNameMsg"),
    _(" PasoTensouMsg"),
    _(" ZukanSaveMsg"),
    _(" WetherRainMsg"),
    _(" WetherStormMsg"),
    _(" EscapeNGMsg4"),
    _(" OrderIgnoreSleepMsg"),
    _(" OrderIgnoreMsg"),
    _(" HiruneMsg"),
    _(" NamaketeiruMsg"),
    _(" IukotowokikanaiMsg"),
    _(" SoppowomuitaMsg"),
    _(" SiranpuriMsg"),
    _(" TorikaeruMsg"),
    _(" StoneThrowMsg"),
    _(" FoodThrowMsg"),
    _(" YousuukagauMsg"),
    _(" AngryMsg"),
    _(" FoodEatMsg"),
    _(" DmyFightMsg"),
    _(" DmyFightMsg"),
    _(" SafariZoneFinishMsg"),
    _(" ItemNoMahiMsg"),
    _(" ItemNoDokuMsg"),
    _(" ItemNoYakedoMsg"),
    _(" ItemNoKooriMsg"),
    _(" ItemNoNemuriMsg"),
    _(" ItemNoKonranMsg"),
    _(" ItemNoJoutaiijouMsg"),
    _(" ItemHPKaifukuMsg"),
    _(" ItemPPKaifukuMsg"),
    _(" ItemAbiKaifukuMsg"),
    _(" ItemHPKaifukuEveryTurnMsg"),
    _(" ItemOnaziWazaOnlyMsg"),
    _(" ItemKoraetaMsg"),
    _(" BlankMsg"),
    _(" MizunobeeruMsg"),
    _(" BouonMsg"),
    _(" AmeukezaraMsg"),
    _(" SunaokosiMsg"),
    _(" NoCondDownMsg"),
    _(" SpeabiMeromeroMsg"),
    _(" TokuseiNoWazaMsg"),
    _(" DappiMsg"),
    _(" HedoroekiMsg"),
    _(" TenkiyaMsg"),
    _(" DoroasobiMsg"),
    _(" MizuasobiMsg"),
    _(" DaibinguMsg"),
    _(" UkabuMsg"),
    _(" NoWazaWasureMsg"),
    _(" RecycleMsg"),
    _(" TrainerWinMsg"),
    _(" AromaMsg"),
    _(" DouguAlertMsg"),
    _(" SeedKonranMsg"),
    _(" ItemCondUpMsg"),
    _(" ItemCriticalUpMsg"),
    _(" NoHPKaifukuMsg"),
    _(" SunazigokuMsg"),
    _(" KeikentiGetNormalMsg"),
    _(" KeikentiGetOomeMsg"),
    _(" HideriMsg"),
    _(" HuyuuNoHitMsg"),
    _(" MitsuruMsg"),
    _(" HiraishinMsg"),
    _(" HametunonegaiMsg"),
    _(" KiaiPunchNoMsg"),
    _(" NextPokeMsg"),
    _(" ItemEscapeMsg"),
    _(" SpeabiEscapeMsg"),
    _(" HikizuriMsg"),
    _(" ClearBodyNoIkakuMsg"),
    _(" ItemNoHukusuuMsg"),
    _(" TrainerItemUseMsg"),
    _(" SafariBallNGMsg"),
    _(" DoubleNoHitMsg"),
    _(" TokusyuUmakukimaranMsg"),
    _(" SeisinryokuMsg"),
    _(" AlreadyYakedoMsg"),
    _(" NouryokuNoDownMsg"),
    _(" BouonMsg2"),
    _(" WazaKoukaEndMsg"),
    _(" ButsuriGuardMsg2vs2"),
    _(" TokusyuGuardMsg2vs2"),
    _(" KawarawariMsg"),
    _(" TokuseiNoTokueiMsg"),
    _(" SpeabiNoJoutaiijouMsg"),
    _(" EscapeNGMsg5"),
    _(" TrickMsg1"),
    _(" TrickMsg2"),
    _(" TrickMsg3"),
    _(" OkimiyageMigawariMsg"),
    _(" TokuseiNoTypeMsg"),
    _(" GuideBattleWinMsg"),
    _(" GuideBattleLoseMsg"),
    _(" LoseMsg3"),
    _(" LoseMsg4"),
    _(" msg-paso-01-p01-tensou"),
    _(" msg-paso-01-p02-tensou"),
    _(" msg-paso-01-p03-tensou"),
    _(" msg-paso-01-p04-tensou"),
    _(" TeachItemUseMsg"),
    _(" PokemonNoHueMsg1"),
    _(" PokemonNoHueMsg2"),
    _(" PokemonNoHueMsg3"),
    _(" GhostFightMsg1"),
    _(" GhostFightMsg2"),
    _(" GhostMiyaburuMsg1"),
    _(" GhostMiyaburuMsg2"),
    _(" EnemyTrainerWinMsg1"),
    _(" EnemyTrainerWinMsg2"),
    _(" EnemyTrainerWinMsg3"),
    _(" EnemyTrainerWinMsg4"),
};

#define LAST_MESSAGE_INDEX (ARRAY_COUNT(sBattleMessageNames) - 1)

static const struct WindowTemplate sMessageNameWindow[] =
{
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 11,
        .width = 28,
        .height = 2,
        .paletteNum = 5,
        .baseBlock = 0x100,
    },
    DUMMY_WIN_TEMPLATE
};

static const struct BattleWindowText sMessageWindowStyles[] =
{
    { PIXEL_FILL(15), FONT_NORMAL, 0, 2, 0, 4, 1, 1, 15, 6 },
    { PIXEL_FILL(14), FONT_NORMAL_COPY_1, 0, 2, 0, 4, 0, 13, 14, 15 },
};

static void VBlankCB_BattleMessageTest(void)
{
    SetGpuReg(REG_OFFSET_BG0CNT, BGCNT_SCREENBASE(24) | BGCNT_PRIORITY(3) | BGCNT_TXT256x512);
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

#define tState    data[0]
#define tWindowId data[1]
#define tIndex    data[2]

void CB2_InitBattleMessageTest(void)
{
    u8 taskId;

    SetHBlankCallback(NULL);
    SetVBlankCallback(NULL);
    DmaFill32(3, 0, (void *)VRAM, VRAM_SIZE);
    SetGpuReg(REG_OFFSET_MOSAIC, 0);
    SetGpuReg(REG_OFFSET_WIN0H, 0);
    SetGpuReg(REG_OFFSET_WIN0V, 0);
    SetGpuReg(REG_OFFSET_WIN1H, 0);
    SetGpuReg(REG_OFFSET_WIN1V, 0);
    SetGpuReg(REG_OFFSET_WININ, 0);
    SetGpuReg(REG_OFFSET_WINOUT, 0);
    ResetPaletteFade();
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    gBattle_BG1_X = 0;
    gBattle_BG1_Y = 0;
    gBattle_BG2_X = 0;
    gBattle_BG2_Y = 0;
    gBattle_BG3_X = 0;
    gBattle_BG3_Y = 0;
    gBattleTerrain = BATTLE_TERRAIN_PLAIN;
    InitBattleBgsVideo();
    LoadBattleTextboxAndBackground();
    ResetSpriteData();
    ResetTasks();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 4;
    gCurrentMove = MOVE_POUND;
    taskId = CreateTask(Task_BattleMessageTest, 0);
    gTasks[taskId].tState = 0;
    gTasks[taskId].tWindowId = AddWindow(sMessageNameWindow);
    gMain.inBattle = TRUE;
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    SetVBlankCallback(VBlankCB_BattleMessageTest);
    m4aMPlayAllStop();
    SetMainCallback2(CB2_BattleMessageTest);
    gHelpSystemEnabled = FALSE;
}

static void CB2_BattleMessageTest(void)
{
    AnimateSprites();
    BuildOamBuffer();
    RunTextPrinters();
    UpdatePaletteFade();
    RunTasks();
}

static void Task_BattleMessageTest(u8 taskId)
{
    s32 windowId = gTasks[taskId].tWindowId;
    s32 index = gTasks[taskId].tIndex;

    switch (gTasks[taskId].tState)
    {
    case 0:
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        ShowBg(3);
        HandleBattleWindow(0, 10, 29, 13, 0);
        CopyBgTilemapBufferToVram(0);
        ConvertIntToDecimalStringN(gStringVar4, index, STR_CONV_MODE_LEADING_ZEROS, 3);
        StringAppend(gStringVar4, sBattleMessageNames[index]);
        PrintBattleMessageTestText(gStringVar4, 1, windowId);
        gTasks[taskId].tState++;
        break;
    case 1:
        if (JOY_NEW(A_BUTTON))
        {
            BufferTestBattleString(index);
            PrintBattleMessageTestText(gDisplayedStringBattle, 0, B_WIN_MSG);
            gTasks[taskId].tState = 2;
        }
        if (JOY_REPT(DPAD_UP))
        {
            if (index > 0)
                index--;
            else
                index = LAST_MESSAGE_INDEX;
        }
        if (JOY_REPT(DPAD_DOWN))
        {
            if (index + 1 <= (u32)LAST_MESSAGE_INDEX)
                index++;
            else
                index = 0;
        }
        if (JOY_REPT(L_BUTTON))
        {
            if (index - 10 >= 0)
                index -= 10;
            else
                index += LAST_MESSAGE_INDEX + 1 - 10;
        }
        if (JOY_REPT(R_BUTTON))
        {
            if (index + 10 <= (u32)LAST_MESSAGE_INDEX)
                index += 10;
            else
                index -= LAST_MESSAGE_INDEX + 1 - 10;
        }
        if (index != gTasks[taskId].tIndex)
        {
            gTasks[taskId].tIndex = index;
            ConvertIntToDecimalStringN(gStringVar4, index, STR_CONV_MODE_LEADING_ZEROS, 3);
            StringAppend(gStringVar4, sBattleMessageNames[index]);
            PrintBattleMessageTestText(gStringVar4, 1, windowId);
        }
        break;
    case 2:
        if (!IsTextPrinterActive(B_WIN_MSG))
            gTasks[taskId].tState = 1;
        break;
    }
}

#undef tState
#undef tWindowId
#undef tIndex

static void BufferTestBattleString(u16 index)
{
    ExpandTestBattleString(gBattleStringsTable[index]);
}

static u32 ExpandTestBattleString(const u8 *src)
{
    return ExpandTestBattlePlaceholders(src, gDisplayedStringBattle);
}

static u32 ExpandTestBattlePlaceholders(const u8 *src, u8 *dst)
{
    u8 text[80];
    s32 i;
    u32 dstId = 0;
    const u8 *toCpy = NULL;

    while (*src != EOS)
    {
        if (*src == PLACEHOLDER_BEGIN)
        {
            src++;
            switch (*src)
            {
            case B_TXT_BUFF1:
            case B_TXT_BUFF2:
            case B_TXT_COPY_VAR_1:
            case B_TXT_COPY_VAR_2:
            case B_TXT_COPY_VAR_3:
                text[0] = CHAR_DBL_QUOTE_LEFT;
                text[1] = EOS;
                toCpy = text;
                break;
            case B_TXT_PLAYER_MON1_NAME:
            case B_TXT_OPPONENT_MON1_NAME:
            case B_TXT_PLAYER_MON2_NAME:
            case B_TXT_OPPONENT_MON2_NAME:
            case B_TXT_LINK_PLAYER_MON1_NAME:
            case B_TXT_LINK_OPPONENT_MON1_NAME:
            case B_TXT_LINK_PLAYER_MON2_NAME:
            case B_TXT_LINK_OPPONENT_MON2_NAME:
            case B_TXT_ATK_PARTNER_NAME:
                for (i = 0; i < POKEMON_NAME_LENGTH; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                StringGet_Nickname(text);
                toCpy = text;
                break;
            case B_TXT_ATK_NAME_WITH_PREFIX_MON1:
            case B_TXT_ATK_NAME_WITH_PREFIX:
            case B_TXT_DEF_NAME_WITH_PREFIX:
            case B_TXT_EFF_NAME_WITH_PREFIX:
            case B_TXT_ACTIVE_NAME_WITH_PREFIX:
            case B_TXT_SCR_ACTIVE_NAME_WITH_PREFIX:
            case B_TXT_26:
                toCpy = sText_FoePkmnPrefix;
                while (*toCpy != EOS)
                {
                    dst[dstId++] = *toCpy;
                    toCpy++;
                }
                for (i = 0; i < POKEMON_NAME_LENGTH; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                StringGet_Nickname(text);
                toCpy = text;
                break;
            case B_TXT_CURRENT_MOVE:
            case B_TXT_LAST_MOVE:
                for (i = 0; i < MOVE_NAME_LENGTH; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                toCpy = text;
                break;
            case B_TXT_LAST_ITEM:
                for (i = 0; i < 8; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                toCpy = text;
                break;
            case B_TXT_LAST_ABILITY:
            case B_TXT_ATK_ABILITY:
            case B_TXT_DEF_ABILITY:
            case B_TXT_SCR_ACTIVE_ABILITY:
            case B_TXT_EFF_ABILITY:
                for (i = 0; i < 7; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                toCpy = text;
                break;
            case B_TXT_TRAINER1_CLASS:
                for (i = 0; i < 10; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                toCpy = text;
                break;
            case B_TXT_TRAINER1_NAME:
            case B_TXT_LINK_PLAYER_NAME:
            case B_TXT_LINK_PARTNER_NAME:
            case B_TXT_LINK_OPPONENT1_NAME:
            case B_TXT_LINK_OPPONENT2_NAME:
            case B_TXT_LINK_SCR_TRAINER_NAME:
            case B_TXT_PLAYER_NAME:
                for (i = 0; i < 5; i++)
                    text[i] = CHAR_QUESTION_MARK;
                text[i] = EOS;
                toCpy = text;
                break;
            case B_TXT_TRAINER1_LOSE_TEXT:
            case B_TXT_TRAINER1_WIN_TEXT:
                text[0] = EOS;
                toCpy = text;
                break;
            case B_TXT_PC_CREATOR_NAME:
                toCpy = sText_Someones;
                break;
            case B_TXT_ATK_PREFIX2:
            case B_TXT_DEF_PREFIX2:
                toCpy = sText_AllyPkmnPrefix2;
                break;
            case B_TXT_ATK_PREFIX1:
            case B_TXT_DEF_PREFIX1:
                toCpy = sText_AllyPkmnPrefix;
                break;
            case B_TXT_ATK_PREFIX3:
            case B_TXT_DEF_PREFIX3:
                toCpy = sText_AllyPkmnPrefix3;
                break;
            }
            while (*toCpy != EOS)
            {
                dst[dstId++] = *toCpy;
                toCpy++;
            }
            if (*src == B_TXT_TRAINER1_LOSE_TEXT || *src == B_TXT_TRAINER1_WIN_TEXT)
            {
                dst[dstId++] = EXT_CTRL_CODE_BEGIN;
                dst[dstId++] = EXT_CTRL_CODE_PAUSE_UNTIL_PRESS;
            }
        }
        else
        {
            dst[dstId++] = *src;
        }
        src++;
    }
    dst[dstId++] = *src;
    return dstId;
}

static void PrintBattleMessageTestText(const u8 *text, u8 style, u8 windowId)
{
    struct TextPrinterTemplate printerTemplate;

    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    FillWindowPixelBuffer(windowId, sMessageWindowStyles[style].fillValue);
    printerTemplate.currentChar = text;
    printerTemplate.windowId = windowId;
    printerTemplate.fontId = sMessageWindowStyles[style].fontId;
    printerTemplate.x = sMessageWindowStyles[style].x;
    printerTemplate.y = sMessageWindowStyles[style].y;
    printerTemplate.currentX = printerTemplate.x;
    printerTemplate.currentY = printerTemplate.y;
    printerTemplate.letterSpacing = sMessageWindowStyles[style].letterSpacing;
    printerTemplate.lineSpacing = sMessageWindowStyles[style].lineSpacing;
    printerTemplate.unk = 0;
    printerTemplate.fgColor = sMessageWindowStyles[style].fgColor;
    printerTemplate.bgColor = sMessageWindowStyles[style].bgColor;
    printerTemplate.shadowColor = sMessageWindowStyles[style].shadowColor;
    gTextFlags.useAlternateDownArrow = TRUE;
    gTextFlags.autoScroll = FALSE;
    AddTextPrinter(&printerTemplate, sMessageWindowStyles[style].speed, NULL);
}
#endif
