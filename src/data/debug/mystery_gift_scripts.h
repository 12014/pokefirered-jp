extern const struct WonderCard gDebugCard_StampRally;
extern const struct WonderCard gDebugCard_SurfPichu;
extern const struct WonderCard gDebugCard_VisitingTrainer;
extern const struct WonderCard gDebugCard_BattleCount;
extern const struct WonderCard gDebugCard_Debug;
extern const struct WonderCard gDebugCard_Stamp;
extern const struct WonderCard gDebugCard_Battle;
extern const struct WonderCard gDebugCard_AuroraTicket;
extern const struct WonderCard gDebugCard_MysticTicket;
extern const struct WonderCard gDebugCard_AlteringCave;
extern const struct WonderNews gDebugNews_Sample;
extern const struct WonderNews gDebugNews_Tokyo;
extern const struct WonderNews gDebugNews_OneStamp;
extern const struct WonderNews gDebugNews_TwoStamps;
extern const struct WonderNews gDebugNews_AllStamps;
extern const struct WonderNews gDebugNews_HatchEgg;
extern const struct WonderNews gDebugNews_StampRally;
extern const struct WonderNews gDebugNews_SixOfSeven;
extern const struct WonderNews gDebugNews_TwoOfSeven;
extern const struct WonderNews gDebugNews_FourOfSeven;
extern const struct WonderNews gDebugNews_ThreeOfSeven;
extern const struct WonderNews gDebugNews_TwoOfSeven2;
extern const struct WonderNews gDebugNews_OneOfSeven;
extern const struct WonderNews gDebugNews_Password;
extern const struct WonderNews gDebugNews_SecretPassword;
extern const struct WonderNews gDebugNews_SeviiTrainer;
extern const struct WonderNews gDebugNews_BattleCount;
extern const struct WonderNews gDebugNews_BattleRanking;
extern const struct BattleTowerEReaderTrainer gDebugTrainer_Level80;
extern const struct BattleTowerEReaderTrainer gDebugTrainer_Level10;
extern const u16 gDebugStamps[][2];
extern const u16 gDebugQuestionnaires[][NUM_QUESTIONNAIRE_WORDS];
extern u8 MysteryEventScript_StampCard[];
extern u8 MysteryEventScript_SurfPichu[];
extern u8 MysteryEventScript_VisitingTrainer[];
extern u8 MysteryEventScript_BattleCard[];
extern u8 MysteryEventScript_AuroraTicket[];
extern u8 MysteryEventScript_MysticTicket[];
extern u8 MysteryEventScript_AlteringCave[];
extern u8 gDebugMysteryEventLuvdiscGiftScript[];

static const struct MysteryGiftServerCmd sServerScript_CheckStampCard[];
static const struct MysteryGiftServerCmd sServerScript_AskTossForStamp[];
static const struct MysteryGiftServerCmd sServerScript_SendStampCard[];
static const struct MysteryGiftServerCmd sServerScript_SendStamp[];
static const struct MysteryGiftServerCmd sServerScript_HasStamp[];
static const struct MysteryGiftServerCmd sServerScript_AskForReward[];
static const struct MysteryGiftServerCmd sServerScript_AskForRewardOrStamp[];
static const struct MysteryGiftServerCmd sServerScript_SendRewardCard[];
static const struct MysteryGiftServerCmd sServerScript_AllStamps[];
static const struct MysteryGiftServerCmd sServerScript_HatchEgg[];
static const struct MysteryGiftServerCmd sServerScript_StampRally[];
static const struct MysteryGiftServerCmd sServerScript_SixOfSeven[];
static const struct MysteryGiftServerCmd sServerScript_TwoOfSeven[];
static const struct MysteryGiftServerCmd sServerScript_FourOfSeven[];
static const struct MysteryGiftServerCmd sServerScript_ThreeOfSeven[];
static const struct MysteryGiftServerCmd sServerScript_TwoOfSeven2[];
static const struct MysteryGiftServerCmd sServerScript_OneOfSeven[];
static const struct MysteryGiftServerCmd sServerScript_TrainerLevel80[];
static const struct MysteryGiftServerCmd sServerScript_TrainerLevel10[];
static const struct MysteryGiftServerCmd sServerScript_Password[];
static const struct MysteryGiftServerCmd sServerScript_SecretPassword[];
static const struct MysteryGiftServerCmd sServerScript_SeviiTrainer[];
static const struct MysteryGiftServerCmd sServerScript_BattleCount[];
static const struct MysteryGiftServerCmd sServerScript_BattleRanking[];

static const u8 sText_AskForStampReward[] = _("スタンプが すべて あつまりました！\nごほうびの カードを よみこみますか？");

static const struct MysteryGiftClientCmd sClientScript_SaveStampCard[] = {
    {CLI_RECV, MG_LINKID_CARD},
    {CLI_SAVE_CARD},
    {CLI_RECV, MG_LINKID_RAM_SCRIPT},
    {CLI_SAVE_RAM_SCRIPT},
    {CLI_RECV, MG_LINKID_STAMP},
    {CLI_SAVE_STAMP},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_CARD_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_SaveStamp[] = {
    {CLI_RECV, MG_LINKID_STAMP},
    {CLI_SAVE_STAMP},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_STAMP_RECEIVED}
};

static const struct MysteryGiftClientCmd sClientScript_HasStamp[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_HAD_STAMP}
};

static const struct MysteryGiftClientCmd sClientScript_NoRoomStamps[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_NO_ROOM_STAMPS}
};

static const struct MysteryGiftClientCmd sClientScript_AskForReward[] = {
    {CLI_RECV, MG_LINKID_DYNAMIC_MSG},
    {CLI_YES_NO},
    {CLI_LOAD_TOSS_RESPONSE},
    {CLI_SEND_LOADED},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp1[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[0]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp2[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[1]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp3[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[2]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp4[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[3]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp5[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[4]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp6[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[5]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp7[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[6]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp8[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[7]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp9[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[8]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_Stamp10[] = {
    {SVR_COPY_STAMP, .ptr = gDebugStamps[9]},
    {SVR_GOTO, .ptr = sServerScript_CheckStampCard}
};

static const struct MysteryGiftServerCmd sServerScript_CheckStampCard[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_StampRally},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_AskTossForStamp},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendStampCard},
    {SVR_CHECK_EXISTING_STAMPS},
    {SVR_GOTO_IF_EQ, 2, sServerScript_SendStamp},
    {SVR_GOTO_IF_EQ, 4, sServerScript_AskForRewardOrStamp},
    {SVR_GOTO_IF_EQ, 3, sServerScript_HasStamp},
    {SVR_GOTO_IF_EQ, 1, sServerScript_AskForReward},
    {SVR_GOTO, .ptr = sServerScript_CantSend}
};

static const struct MysteryGiftServerCmd sServerScript_AskTossForStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_AskToss)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, 0, sServerScript_SendStampCard},
    {SVR_GOTO, .ptr = sServerScript_CantSend2}
};

static const struct MysteryGiftServerCmd sServerScript_SendStampCard[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SaveStampCard)},
    {SVR_SEND},
    {SVR_LOAD_CARD, .ptr = &gDebugCard_StampRally},
    {SVR_SEND},
    {SVR_LOAD_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_StampCard},
    {SVR_SEND},
    {SVR_LOAD_STAMP},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_CARD_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_SendStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SaveStamp)},
    {SVR_SEND},
    {SVR_LOAD_STAMP},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_STAMP_SENT}
};

static const struct MysteryGiftServerCmd sServerScript_HasStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_HasStamp)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_HAS_STAMP}
};

static const struct MysteryGiftServerCmd sServerScript_NoRoomStamps[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_NoRoomStamps)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_NO_ROOM_STAMPS}
};

static const struct MysteryGiftServerCmd sServerScript_AskForReward[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_AskForReward)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sText_AskForStampReward)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, 0, sServerScript_SendRewardCard},
    {SVR_GOTO, .ptr = sServerScript_CantSend2}
};

static const struct MysteryGiftServerCmd sServerScript_AskForRewardOrStamp[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_AskForReward)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sText_AskForStampReward)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, 0, sServerScript_SendRewardCard},
    {SVR_GOTO, .ptr = sServerScript_SendStamp}
};

static const struct MysteryGiftServerCmd sServerScript_SendRewardCard[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_SurfPichu},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_SurfPichu},
    {SVR_GOTO, .ptr = sServerScript_SendCard}
};

const struct MysteryGiftServerCmd gDebugServerScript_StampNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD, .ptr = &gDebugCard_SurfPichu},
    {SVR_GOTO_IF_EQ, HAS_SAME_CARD, sServerScript_HatchEgg},
    {SVR_CHECK_EXISTING_CARD, .ptr = &gDebugCard_StampRally},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_StampRally},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_StampRally},
    {SVR_GET_CARD_STAT, CARD_STAT_NUM_STAMPS},
    {SVR_GOTO_IF_EQ, 1, sServerScript_OneOfSeven},
    {SVR_GOTO_IF_EQ, 2, sServerScript_TwoOfSeven2},
    {SVR_GOTO_IF_EQ, 3, sServerScript_ThreeOfSeven},
    {SVR_GOTO_IF_EQ, 4, sServerScript_FourOfSeven},
    {SVR_GOTO_IF_EQ, 5, sServerScript_TwoOfSeven},
    {SVR_GOTO_IF_EQ, 6, sServerScript_SixOfSeven},
    {SVR_GOTO_IF_EQ, 7, sServerScript_AllStamps},
    {SVR_GOTO, .ptr = sServerScript_CommError}
};

static const struct MysteryGiftServerCmd sServerScript_OneStamp[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_OneStamp},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_TwoStamps[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_TwoStamps},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_AllStamps[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_AllStamps},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_HatchEgg[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_HatchEgg},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_StampRally[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_StampRally},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_SixOfSeven[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_SixOfSeven},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_TwoOfSeven[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_TwoOfSeven},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_FourOfSeven[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_FourOfSeven},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_ThreeOfSeven[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_ThreeOfSeven},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_TwoOfSeven2[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_TwoOfSeven2},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_OneOfSeven[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_OneOfSeven},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftClientCmd sClientScript_ReceiveTrainer[] = {
    {CLI_RECV, MG_LINKID_EREADER_TRAINER},
    {CLI_RECV_EREADER_TRAINER},
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_TRAINER_RECEIVED}
};

const struct MysteryGiftServerCmd gDebugServerScript_Trainer[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_VisitingTrainer},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_VisitingTrainer},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = gDebugQuestionnaires[0]},
    {SVR_GOTO_IF_EQ, 1, sServerScript_TrainerLevel80},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = gDebugQuestionnaires[1]},
    {SVR_GOTO_IF_EQ, 1, sServerScript_TrainerLevel10},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftServerCmd sServerScript_TrainerLevel80[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_ReceiveTrainer)},
    {SVR_SEND},
    {SVR_LOAD_EREADER_TRAINER, .ptr = &gDebugTrainer_Level80},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_GIFT_SENT_1}
};

static const struct MysteryGiftServerCmd sServerScript_TrainerLevel10[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_ReceiveTrainer)},
    {SVR_SEND},
    {SVR_LOAD_EREADER_TRAINER, .ptr = &gDebugTrainer_Level10},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_GIFT_SENT_1}
};

const struct MysteryGiftServerCmd gDebugServerScript_TrainerNews[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_VisitingTrainer},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_SeviiTrainer},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SeviiTrainer},
    {SVR_CHECK_QUESTIONNAIRE, .ptr = gDebugQuestionnaires[2]},
    {SVR_GOTO_IF_EQ, 1, sServerScript_Password},
    {SVR_GOTO, .ptr = sServerScript_SecretPassword}
};

static const struct MysteryGiftServerCmd sServerScript_Password[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_Password},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_SecretPassword[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_SecretPassword},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_SeviiTrainer[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_SeviiTrainer},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftClientCmd sClientScript_RunMysteryEvent[] = {
    {CLI_RECV, MG_LINKID_UNK_2},
    {CLI_RUN_MEVENT_SCRIPT},
    {CLI_LOAD_TOSS_RESPONSE},
    {CLI_SEND_LOADED},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const u8 sText_ReceivedSomething[] = _("なにか もらったようだ！");

static const struct MysteryGiftServerCmd sServerScript_ReceivedSomething[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_DynamicSuccess)},
    {SVR_SEND},
    {SVR_LOAD_MSG, PTR_ARG(sText_ReceivedSomething)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_GIFT_SENT_2}
};

static const struct MysteryGiftServerCmd sServerScript_Luvdisc[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_RunMysteryEvent)},
    {SVR_SEND},
    {SVR_LOAD_UNK_2, MG_LINK_BUFFER_SIZE, gDebugMysteryEventLuvdiscGiftScript},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_RESPONSE},
    {SVR_READ_RESPONSE},
    {SVR_GOTO_IF_EQ, 0, sServerScript_ReceivedSomething},
    {SVR_GOTO_IF_EQ, 2, sServerScript_ReceivedSomething},
    {SVR_GOTO_IF_EQ, 1, sServerScript_CommError},
    {SVR_GOTO_IF_EQ, 3, sServerScript_CommError},
    {SVR_GOTO, .ptr = sServerScript_CommError}
};

const struct MysteryGiftServerCmd gDebugServerScript_BattleCard[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_BattleCount},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_BattleCard},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

const struct MysteryGiftServerCmd gDebugServerScript_BattleNews[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_BattleCount},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_BattleCount},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_BattleCount},
    {SVR_GOTO, .ptr = sServerScript_BattleRanking}
};

static const struct MysteryGiftServerCmd sServerScript_BattleCount[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_BattleCount},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

static const struct MysteryGiftServerCmd sServerScript_BattleRanking[] = {
    {SVR_COPY_NEWS, .ptr = &gDebugNews_BattleRanking},
    {SVR_GOTO, .ptr = sServerScript_SendNews}
};

const struct MysteryGiftServerCmd gDebugServerScript_AuroraTicket[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_AuroraTicket},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_AuroraTicket},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

const struct MysteryGiftServerCmd gDebugServerScript_MysticTicket[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_MysticTicket},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_MysticTicket},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

const struct MysteryGiftServerCmd gDebugServerScript_AlteringCave[] = {
    {SVR_COPY_CARD, .ptr = &gDebugCard_AlteringCave},
    {SVR_SET_RAM_SCRIPT, MG_LINK_BUFFER_SIZE, MysteryEventScript_AlteringCave},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_CHECK_EXISTING_CARD},
    {SVR_GOTO_IF_EQ, HAS_DIFF_CARD, sServerScript_TossPrompt},
    {SVR_GOTO_IF_EQ, HAS_NO_CARD, sServerScript_SendCard},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};

static const struct MysteryGiftClientCmd sClientScript_SendRecord[] = {
    {CLI_SEND_STAT, 8},
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

static const struct MysteryGiftClientCmd sClientScript_RecordUploaded[] = {
    {CLI_SEND_READY_END},
    {CLI_RETURN, CLI_MSG_RECORD_UPLOADED}
};

static const struct MysteryGiftServerCmd sServerScript_RecordUploaded[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_RecordUploaded)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_READY_END},
    {SVR_RETURN, SVR_MSG_RECORD_UPLOADED}
};

const struct MysteryGiftServerCmd gDebugServerScript_RecordNews[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendRecord)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_STAT},
    {SVR_COMPARE, .ptr = (const void *)1},
    {SVR_GOTO_IF_EQ, 0, sServerScript_OneStamp},
    {SVR_GOTO_IF_EQ, 1, sServerScript_TwoStamps},
    {SVR_GOTO, .ptr = sServerScript_RecordUploaded}
};

static const struct MysteryGiftClientCmd sClientScript_InvalidData[] = {
    {CLI_RECV, MG_LINKID_CLIENT_SCRIPT},
    {CLI_COPY_RECV}
};

const struct MysteryGiftServerCmd gDebugServerScript_InvalidData[] = {
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_SendGameData)},
    {SVR_SEND},
    {SVR_RECV, MG_LINKID_GAME_DATA},
    {SVR_COPY_GAME_DATA},
    {SVR_CHECK_GAME_DATA},
    {SVR_GOTO_IF_EQ, 0, sServerScript_CantSend},
    {SVR_LOAD_CLIENT_SCRIPT, PTR_ARG(sClientScript_InvalidData)},
    {SVR_SEND},
    {SVR_LOAD_CARD, .ptr = &gDebugCard_StampRally},
    {SVR_SEND},
    {SVR_GOTO, .ptr = sServerScript_NothingSent}
};
