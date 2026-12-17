#include "global.h"
#include "link_rfu.h"
#include "mystery_gift_server.h"
#include "mystery_gift_client.h"
#include "union_room_message.h"
#include "constants/union_room.h"

const ALIGNED(4) u8 gText_UR_EmptyString[] = _("");
const ALIGNED(4) u8 gText_UR_Colon[] = _("：");
const ALIGNED(4) u8 gText_UR_ID[] = _("{ID}");
const ALIGNED(4) u8 gText_UR_PleaseStartOver[] = _("もういちど さいしょから\nてつづきを やりなおして ください");
const ALIGNED(4) u8 gText_UR_WirelessSearchCanceled[] = _("ジョイスポットの けんさくを\nちゅうししました");
static const ALIGNED(4) u8 sText_AwaitingCommunucation2[] = _("ともだちからの れんらくを\nまっています");
const ALIGNED(4) u8 gText_UR_AwaitingCommunication[] = _("{STR_VAR_1}！ ともだちからの\nれんらくを まっています");
const ALIGNED(4) u8 gText_UR_AwaitingLinkPressStart[] = _("{STR_VAR_1}！ れんらくまち！\nにんずうが そろったら STARTボタン");

static const ALIGNED(4) u8 sText_SingleBattle[] = _("シングルバトルを かいさいする");
static const ALIGNED(4) u8 sText_DoubleBattle[] = _("ダブルバトルを かいさいする");
static const ALIGNED(4) u8 sText_MultiBattle[] = _("マルチバトルを かいさいする");
static const ALIGNED(4) u8 sText_TradePokemon[] = _("ポケモンこうかんを かいさいする");
static const ALIGNED(4) u8 sText_Chat[] = _("チャットを かいさいする");
static const ALIGNED(4) u8 sText_DistWonderCard[] = _("ふしぎなカードをくばる");
static const ALIGNED(4) u8 sText_DistWonderNews[] = _("ふしぎなニュースをくばる");
static const ALIGNED(4) u8 sText_DistMysteryEvent[] = _("ふしぎなできごとを かいさいする");
static const ALIGNED(4) u8 sText_HoldPokemonJump[] = _("なわとびを かいさいする");
static const ALIGNED(4) u8 sText_HoldBerryCrush[] = _("きのみマッシャーを かいさいする");
static const ALIGNED(4) u8 sText_HoldBerryPicking[] = _("きのみどりを かいさいする");
static const ALIGNED(4) u8 sText_HoldSpinTrade[] = _("ぐるぐるこうかんを かいさいする");
static const ALIGNED(4) u8 sText_HoldSpinShop[] = _("ぐるぐるショップを かいさいする");

// Unused
static const u8 *const sLinkGroupActionTexts[] = {
    sText_SingleBattle,
    sText_DoubleBattle,
    sText_MultiBattle,
    sText_TradePokemon,
    sText_Chat,
    sText_DistWonderCard,
    sText_DistWonderNews,
    sText_DistWonderCard,
    sText_HoldPokemonJump,
    sText_HoldBerryCrush,
    sText_HoldBerryPicking,
    sText_HoldBerryPicking,
    sText_HoldSpinTrade,
    sText_HoldSpinShop
};

static const u8 sText_1PlayerNeeded[] = _("あと1にん\nひつよう");
static const u8 sText_2PlayersNeeded[] = _("あと2にん\nひつよう");
static const u8 sText_3PlayersNeeded[] = _("あと3にん\nひつよう");
static const u8 sText_4PlayersNeeded[] = _("あと4にん\nひつよう");
static const u8 sText_2PlayerMode[] = _("2にん\nプレイ");
static const u8 sText_3PlayerMode[] = _("3にん\nプレイ");
static const u8 sText_4PlayerMode[] = _("4にん\nプレイ");
static const u8 sText_5PlayerMode[] = _("5にん\nプレイ");

const u8 *const gTexts_UR_PlayersNeededOrMode[][5] = {
    { // 2 players required
        sText_1PlayerNeeded,
        sText_2PlayerMode
    },
    { // 4 players required
        sText_3PlayersNeeded,
        sText_2PlayersNeeded,
        sText_1PlayerNeeded,
        sText_4PlayerMode
    },
    { // 2-5 players required
        sText_1PlayerNeeded,
        sText_2PlayerMode,
        sText_3PlayerMode,
        sText_4PlayerMode,
        sText_5PlayerMode
    },
    { // 3-5 players required
        sText_2PlayersNeeded,
        sText_1PlayerNeeded,
        sText_3PlayerMode,
        sText_4PlayerMode,
        sText_5PlayerMode
    }
};

const ALIGNED(4) u8 gText_UR_BButtonCancel[] = _("{B_BUTTON}やめる");
static const ALIGNED(4) u8 sText_SearchingForParticipants[] = _("ため\nさんかしゃ ぼしゅうちゅう です！");
const ALIGNED(4) u8 gText_UR_PlayerContactedYouForXAccept[] = _("{STR_VAR_2}から れんらくあり！\n{STR_VAR_1}を しますか？");
const ALIGNED(4) u8 gText_UR_PlayerContactedYouShareX[] = _("{STR_VAR_2}から れんらくあり！\n{STR_VAR_1}を くばりますか？");
const ALIGNED(4) u8 gText_UR_PlayerContactedYouAddToMembers[] = _("{STR_VAR_2}から れんらくあり！\nメンバーに しますか？");
const ALIGNED(4) u8 gText_UR_AreTheseMembersOK[] = _("{STR_VAR_1}！\nこの メンバーで よろしいですか？");
const ALIGNED(4) u8 gText_UR_CancelModeWithTheseMembers[] = _("この メンバーで {STR_VAR_1}を\nするのは やめますか？");
const ALIGNED(4) u8 gText_UR_AnOKWasSentToPlayer[] = _("{STR_VAR_1}に OKの\nへんじを だしました");

static const ALIGNED(4) u8 sText_OtherTrainerUnavailableNow[] = {
    0x01, 0x02, 0x13, 0x19, 0xFE, 0x12, 0x3B, 0x03, 0x37, 0x00, 0x2C, 0x29,
    0x02, 0x20, 0x10, 0x02, 0xB0, 0xFB, 0xFF
};
static const ALIGNED(4) u8 sText_CantTransmitTrainerTooFar[] = _("まだ とおくの かたとは\nつうしんは できません\p");
static const ALIGNED(4) u8 sText_TrainersNotReadyYet[] = _("あいての じゅんびが\nできていません\p");

const u8 *const gTexts_UR_CantTransmitToTrainer[] = {
    sText_CantTransmitTrainerTooFar,
    sText_TrainersNotReadyYet
};

const ALIGNED(4) u8 gText_UR_ModeWithTheseMembersWillBeCanceled[] = {
    0x0A, 0x19, 0x00, 0x72, 0x7E, 0x96, 0xAE, 0x44, 0x00, 0xFD, 0x02, 0x2D,
    0xFE, 0x0D, 0x29, 0x19, 0x1A, 0x00, 0x24, 0x22, 0x1F, 0x0D, 0xFC, 0x08,
    0x3C, 0xFF
};
static const ALIGNED(4) u8 sText_MemberNoLongerAvailable[] = _("つごうが わるくなってしまった\nメンバーが います\p");

const u8 *const gTexts_UR_PlayerUnavailable[] = {
    sText_OtherTrainerUnavailableNow,
    sText_MemberNoLongerAvailable
};

static const ALIGNED(4) u8 sText_TrainerAppearsUnavailable[] = {
    0x12, 0x3B, 0x03, 0x37, 0x00, 0x2C, 0x29, 0x02, 0x20, 0x10, 0x02, 0xB0,
    0xFB, 0xFF
};
const ALIGNED(4) u8 gText_UR_PlayerSentBackOK[] = _("{STR_VAR_1}から OKとの\nへんじが ありました！");
const ALIGNED(4) u8 gText_UR_PlayerOKdRegistration[] = _("{STR_VAR_1}から メンバー とうろく\nOKとの れんらくが きました！");
static const ALIGNED(4) u8 sText_PlayerRepliedNo[] = {
    0xFD, 0x02, 0x06, 0x27, 0x00, 0xC8, 0xC1, 0x14, 0x19, 0xFE, 0x1D, 0x2E,
    0x3D, 0x37, 0x00, 0x07, 0x13, 0x0C, 0x1F, 0x02, 0x1F, 0x0C, 0x10, 0xB0,
    0xFB, 0xFF
};
const ALIGNED(4) u8 gText_UR_AwaitingOtherMembers[] = _("{STR_VAR_1}！\nほかの メンバーを まっています！");
const ALIGNED(4) u8 gText_UR_QuitBeingMember[] = _("メンバーから ぬけますか？");
static const ALIGNED(4) u8 sText_StoppedBeingMember[] = _("メンバーから ぬけました\p");

const u8 *const gTexts_UR_PlayerDisconnected[] = {
    [RFU_STATUS_OK]                  = NULL,
    [RFU_STATUS_FATAL_ERROR]         = sText_MemberNoLongerAvailable,
    [RFU_STATUS_CONNECTION_ERROR]    = sText_TrainerAppearsUnavailable,
    [RFU_STATUS_CHILD_SEND_COMPLETE] = NULL,
    [RFU_STATUS_NEW_CHILD_DETECTED]  = NULL,
    [RFU_STATUS_JOIN_GROUP_OK]       = NULL,
    [RFU_STATUS_JOIN_GROUP_NO]       = sText_PlayerRepliedNo,
    [RFU_STATUS_WAIT_ACK_JOIN_GROUP] = NULL,
    [RFU_STATUS_LEAVE_GROUP_NOTICE]  = NULL,
    [RFU_STATUS_LEAVE_GROUP]         = sText_StoppedBeingMember
};

const ALIGNED(4) u8 gText_UR_WirelessLinkEstablished[] = _("ジョイスポットとの せつぞくに\nせいこう しました！");
const ALIGNED(4) u8 gText_UR_WirelessLinkDropped[] = {
    0x8D, 0x86, 0x52, 0x5D, 0x9F, 0xA0, 0x64, 0x06, 0x27, 0x00, 0x0E, 0x12,
    0x40, 0x08, 0x2D, 0xFE, 0x0E, 0x12, 0x41, 0x2E, 0x00, 0x0B, 0x2A, 0x1F,
    0x0C, 0x10, 0xB0, 0xFF
};
const ALIGNED(4) u8 gText_UR_LinkWithFriendDropped[] = {
    0x05, 0x14, 0x23, 0x41, 0x11, 0x14, 0x19, 0x00, 0x12, 0x03, 0x0C, 0x2E,
    0x37, 0xFE, 0x0E, 0x12, 0x41, 0x2E, 0x00, 0x0B, 0x2A, 0x1F, 0x0C, 0x10,
    0xB0, 0xFF
};
static const ALIGNED(4) u8 sText_PlayerRepliedNo2[] = {
    0xFD, 0x02, 0x06, 0x27, 0x00, 0xC8, 0xC1, 0x14, 0x19, 0xFE, 0x1D, 0x2E,
    0x3D, 0x37, 0x00, 0x07, 0x13, 0x0C, 0x1F, 0x02, 0x1F, 0x0C, 0x10, 0xB0,
    0xFF
};

const u8 *const gTexts_UR_LinkDropped[] = {
    [RFU_STATUS_OK]                  = NULL,
    [RFU_STATUS_FATAL_ERROR]         = gText_UR_LinkWithFriendDropped,
    [RFU_STATUS_CONNECTION_ERROR]    = gText_UR_LinkWithFriendDropped,
    [RFU_STATUS_CHILD_SEND_COMPLETE] = NULL,
    [RFU_STATUS_NEW_CHILD_DETECTED]  = NULL,
    [RFU_STATUS_JOIN_GROUP_OK]       = NULL,
    [RFU_STATUS_JOIN_GROUP_NO]       = sText_PlayerRepliedNo2,
    [RFU_STATUS_WAIT_ACK_JOIN_GROUP] = NULL,
    [RFU_STATUS_LEAVE_GROUP_NOTICE]  = NULL,
    [RFU_STATUS_LEAVE_GROUP]         = NULL
};

static const ALIGNED(4) u8 sText_DoYouWantXMode[] = {
    0xFD, 0x03, 0x2D, 0x00, 0x0C, 0x10, 0x02, 0x19, 0x06, 0x02, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_DoYouWantXMode2[] = _("{STR_VAR_2}で いいかしら？");

// Unused
static const u8 *const sDoYouWantModeTexts[] = {
    sText_DoYouWantXMode,
    sText_DoYouWantXMode2
};

static const ALIGNED(4) u8 sText_CommunicatingPleaseWait[] = {
    0x1A, 0x15, 0x0C, 0x06, 0x09, 0x13, 0x02, 0x1F, 0x0D, 0xB0, 0xFE, 0x0C,
    0x36, 0x03, 0x0C, 0x36, 0x03, 0x00, 0x05, 0x1F, 0x11, 0x08, 0x41, 0x0B,
    0x02, 0xFF
}; // Unused
const ALIGNED(4) u8 gText_UR_AwaitingPlayersResponseAboutTrade[] = {
    0xFD, 0x02, 0x06, 0x27, 0x19, 0x00, 0x0A, 0x03, 0x06, 0x2E, 0x19, 0xFE,
    0x1D, 0x2E, 0x3D, 0x2D, 0x00, 0x1F, 0x50, 0x13, 0x02, 0x1F, 0x0D, 0xB0,
    0xFF
};

static const ALIGNED(4) u8 sText_Communicating[] = {
    0x1A, 0x15, 0x0C, 0x06, 0x09, 0x13, 0x02, 0x1F, 0x0D, 0xFC, 0x08, 0x0F,
    0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F,
    0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFE, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFF
};
static const ALIGNED(4) u8 sText_CommunicatingWithPlayer[] = _("{STR_VAR_1}に はなしかけています{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·\n{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·{PAUSE 15}·");
static const ALIGNED(4) u8 sText_PleaseWaitAWhile[] = {
    0x0C, 0x36, 0x03, 0x0C, 0x36, 0x03, 0x05, 0x1F, 0x11, 0x08, 0x41, 0x0B,
    0x02, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F,
    0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F,
    0xAF, 0xFE, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08, 0x0F, 0xAF, 0xFC, 0x08,
    0x0F, 0xAF, 0xFF
};

const u8 *const gTexts_UR_CommunicatingWait[] = {
    sText_Communicating,
    sText_CommunicatingWithPlayer,
    sText_PleaseWaitAWhile
};

static const ALIGNED(4) u8 sText_HiDoSomethingMale[] = _("やあ！\nなにか するかい？");
static const ALIGNED(4) u8 sText_HiDoSomethingFemale[] = _("こんにちは！\nなにか する？");
static const ALIGNED(4) u8 sText_HiDoSomethingAgainMale[] = {
    0xFD, 0x02, 0xB3, 0x24, 0x01, 0x00, 0x1F, 0x10, 0x00, 0x01, 0x50, 0x10,
    0x18, 0xAB, 0xFE, 0x0A, 0x2E, 0x45, 0x1A, 0x00, 0x15, 0x16, 0x2D, 0x0D,
    0x29, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_HiDoSomethingAgainFemale[] = {
    0xFD, 0x02, 0xB3, 0x01, 0xAB, 0x00, 0xFD, 0x01, 0xFE, 0x0A, 0x2E, 0x16,
    0x11, 0x1A, 0xAB, 0x00, 0x1F, 0x10, 0x00, 0x15, 0x16, 0x06, 0x0D, 0x29,
    0xAC, 0xFF
};

const u8 *const gTexts_UR_HiDoSomething[][GENDER_COUNT] = {
    {
        sText_HiDoSomethingMale,
        sText_HiDoSomethingFemale
    }, {
        sText_HiDoSomethingAgainMale,
        sText_HiDoSomethingAgainFemale
    }
};

static const ALIGNED(4) u8 sText_DoSomethingMale[] = {
    0x15, 0x16, 0x06, 0x00, 0x0D, 0x29, 0x06, 0x02, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_DoSomethingFemale[] = _("なにか する？");
static const ALIGNED(4) u8 sText_DoSomethingAgainMale[] = {
    0xFD, 0x02, 0xB3, 0x0A, 0x2E, 0x45, 0x1A, 0x00, 0x15, 0x16, 0x2D, 0x0D,
    0x29, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_DoSomethingAgainFemale[] = {
    0xFD, 0x02, 0xB3, 0x1F, 0x10, 0x00, 0x15, 0x16, 0x06, 0x0D, 0x29, 0xAC,
    0xFF
};

// Unused
static const u8 *const sDoSomethingTexts[][GENDER_COUNT] = {
    {
        sText_DoSomethingMale,
        sText_DoSomethingFemale
    }, {
        sText_DoSomethingAgainMale,
        sText_DoSomethingAgainMale // was probably supposed to be sText_DoSomethingAgainFemale
    }
};

static const ALIGNED(4) u8 sText_SomebodyHasContactedYou[] = _("だれかが\nはなしかけて きました{PAUSE 60}");
static const ALIGNED(4) u8 sText_PlayerHasContactedYou[] = _("{STR_VAR_1}が\nはなしかけて きました{PAUSE 60}");

const u8 *const gTexts_UR_PlayerContactedYou[] = {
    sText_SomebodyHasContactedYou,
    sText_PlayerHasContactedYou
};

static const ALIGNED(4) u8 sText_AwaitingResponseFromTrainer[] = _("あいての へんじを\nまっています");
static const ALIGNED(4) u8 sText_AwaitingResponseFromPlayer[] = _("{STR_VAR_1}の へんじを\nまっています");

const u8 *const gTexts_UR_AwaitingResponse[] = {
    sText_AwaitingResponseFromTrainer,
    sText_AwaitingResponseFromPlayer
};

static const ALIGNED(4) u8 sText_AwaitingResponseCancelBButton[] = {
    0x01, 0x02, 0x13, 0x19, 0x00, 0x13, 0x02, 0x01, 0x2E, 0x2D, 0x00, 0x1F,
    0x50, 0x13, 0x02, 0x1F, 0x0D, 0xFE, 0x97, 0xAE, 0x9A, 0x60, 0x7E, 0x44,
    0x00, 0x57, 0x84, 0x7E, 0x5E, 0x79, 0xFF
};

const ALIGNED(4) u8 gText_UR_ShowTrainerCard[] = _("あいてが トレーナーカードを\nみせて きました\pこちらも トレーナーカードを\nみせますか？");
const ALIGNED(4) u8 gText_UR_BattleChallenge[] = _("あいてが たいせんを\nもうしこんで きました\pたいせん しますか？");
const ALIGNED(4) u8 gText_UR_ChatInvitation[] = _("あいてが チャット に\nさそって きました\pいっしょに チャット\nしますか？");
const ALIGNED(4) u8 gText_UR_OfferToTradeMon[] = {
    0x14, 0x03, 0x2B, 0x08, 0x00, 0x0C, 0x13, 0x02, 0x10, 0xFE, 0xC6, 0xD0,
    0xF7, 0x00, 0x19, 0x00, 0xF7, 0x01, 0x00, 0x14, 0xFB, 0xC6, 0xD0, 0xF7,
    0x02, 0x19, 0x00, 0xF7, 0x03, 0x00, 0x19, 0xFE, 0x0A, 0x03, 0x06, 0x2E,
    0x00, 0x23, 0x03, 0x0C, 0x0A, 0x20, 0x37, 0x00, 0x07, 0x13, 0x02, 0x1F,
    0x0D, 0xFB, 0x0A, 0x03, 0x06, 0x2E, 0x00, 0x0C, 0x1F, 0x0D, 0x06, 0xAC,
    0xFF
};
const ALIGNED(4) u8 gText_UR_OfferToTradeEgg[] = _("とうろく していた タマゴの\nこうかん もうしこみが きています\lこうかん しますか？");
const ALIGNED(4) u8 gText_UR_ChatDropped[] = _("かいわが きれました\p");
const ALIGNED(4) u8 gText_UR_OfferDeclined1[] = _("もうしこみを\nことわり ました\p");
const ALIGNED(4) u8 gText_UR_OfferDeclined2[] = _("おさそいを\nことわり ました\p");
const ALIGNED(4) u8 gText_UR_ChatEnded[] = _("かいわを きりました\p");

// Unused
static const u8 *const sInvitationTexts[] = {
    gText_UR_ShowTrainerCard,
    gText_UR_BattleChallenge,
    gText_UR_ChatInvitation,
    gText_UR_OfferToTradeMon
};

static const ALIGNED(4) u8 sText_JoinChatMale[] = {
    0x05, 0xAB, 0x00, 0x02, 0x1F, 0x00, 0x05, 0x2A, 0x10, 0x11, 0xFE, 0x61,
    0x84, 0xA0, 0x64, 0x11, 0x35, 0x03, 0x00, 0x15, 0x2E, 0x41, 0xAB, 0xFA,
    0x26, 0x06, 0x50, 0x10, 0x27, 0x00, 0x02, 0x50, 0x0C, 0x36, 0x16, 0x00,
    0x1A, 0x02, 0x29, 0x06, 0x02, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_PlayerJoinChatMale[] = {
    0xFD, 0x02, 0xB3, 0x05, 0xAB, 0x00, 0xFD, 0x01, 0xFE, 0x02, 0x1F, 0x00,
    0x61, 0x84, 0xA0, 0x64, 0x11, 0x35, 0x03, 0x00, 0x15, 0x2E, 0x41, 0xAB,
    0xFA, 0x26, 0x06, 0x50, 0x10, 0x27, 0x00, 0x02, 0x50, 0x0C, 0x36, 0x16,
    0x00, 0x1A, 0x02, 0x29, 0x06, 0x02, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_JoinChatFemale[] = {
    0x01, 0xAB, 0x00, 0x02, 0x1F, 0x18, 0x00, 0x2C, 0x10, 0x0C, 0x10, 0x11,
    0xFE, 0x61, 0x84, 0xA0, 0x64, 0x00, 0x0C, 0x13, 0x29, 0x2E, 0x41, 0xFA,
    0x26, 0x06, 0x50, 0x10, 0x27, 0x00, 0x02, 0x50, 0x0C, 0x36, 0x16, 0x00,
    0x0C, 0x15, 0x02, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_PlayerJoinChatFemale[] = {
    0xFD, 0x02, 0xB3, 0x01, 0xAB, 0x00, 0xFD, 0x01, 0xFE, 0x02, 0x1F, 0x18,
    0x00, 0x61, 0x84, 0xA0, 0x64, 0x00, 0x0C, 0x13, 0x29, 0x2E, 0x41, 0xFA,
    0x26, 0x06, 0x50, 0x10, 0x27, 0x00, 0x02, 0x50, 0x0C, 0x36, 0x16, 0x00,
    0x0C, 0x15, 0x02, 0xAC, 0xFF
};

const u8 *const gTexts_UR_JoinChat[][GENDER_COUNT] = {
    {
        sText_JoinChatMale,
        sText_JoinChatFemale
    }, {
        sText_PlayerJoinChatMale,
        sText_PlayerJoinChatFemale
    }
};

const ALIGNED(4) u8 gText_UR_TrainerAppearsBusy[] = _("……\nいまは とりこみちゅうの ようだ\p");
static const ALIGNED(4) u8 sText_WaitForBattleMale[] = {
    0x10, 0x02, 0x0E, 0x2E, 0x41, 0x18, 0xAB, 0xFE, 0x26, 0xAE, 0x0C, 0x00,
    0x11, 0x36, 0x50, 0x14, 0x00, 0x1F, 0x50, 0x13, 0x13, 0xAB, 0xFF
};
static const ALIGNED(4) u8 sText_WaitForChatMale[] = {
    0x61, 0x84, 0xA0, 0x64, 0x41, 0x18, 0xAB, 0xFE, 0x2C, 0x06, 0x50, 0x10,
    0x00, 0x11, 0x36, 0x50, 0x14, 0x00, 0x1F, 0x50, 0x13, 0x13, 0xAB, 0xFF
};
static const ALIGNED(4) u8 sText_ShowTrainerCardMale[] = _("わかった！ じゃあ あいさつがわりに\nトレーナーカードを みせてあげるよ");
static const ALIGNED(4) u8 sText_WaitForBattleFemale[] = {
    0x10, 0x02, 0x0E, 0x2E, 0x18, 0xAB, 0xFE, 0x26, 0xAE, 0x0C, 0x00, 0x11,
    0x36, 0x50, 0x14, 0x00, 0x1F, 0x50, 0x13, 0x13, 0xAB, 0xFF
};
static const ALIGNED(4) u8 sText_WaitForChatFemale[] = {
    0x61, 0x84, 0xA0, 0x64, 0x18, 0xAB, 0xFE, 0x2C, 0x06, 0x50, 0x10, 0x2C,
    0x00, 0x11, 0x36, 0x50, 0x14, 0x00, 0x1F, 0x50, 0x13, 0x13, 0xAB, 0xFF
};
static const ALIGNED(4) u8 sText_ShowTrainerCardFemale[] = _("じゃあ あいさつの かわりに\nトレーナーカードを みせてあげるね");

const u8 *const gTexts_UR_WaitOrShowCard[GENDER_COUNT][4] = {
    {
        sText_WaitForBattleMale,
        sText_WaitForChatMale,
        NULL,
        sText_ShowTrainerCardMale
    }, {
        sText_WaitForBattleFemale,
        sText_WaitForChatFemale,
        NULL,
        sText_ShowTrainerCardFemale
    }
};

static const ALIGNED(4) u8 sText_WaitForChatMale2[] = _("チャットだね！\nわかった ちょっと まってて！");
static const ALIGNED(4) u8 sText_DoneWaitingBattleMale[] = _("またせたね！\nそれじゃあ たいせん しようか！{PAUSE 60}");
static const ALIGNED(4) u8 sText_DoneWaitingChatMale[] = _("よし！ じゃあ いっしょに\nチャット しようぜ！{PAUSE 60}");
static const ALIGNED(4) u8 sText_DoneWaitingBattleFemale[] = _("おまたせ！\nそれじゃあ はじめましょう！{PAUSE 60}");
static const ALIGNED(4) u8 sText_DoneWaitingChatFemale[] = _("おまたせ！ じゃあ いっしょに\nチャット しましょう！{PAUSE 60}");
static const ALIGNED(4) u8 sText_TradeWillBeStarted[] = _("こうかんを\nかいし します{PAUSE 60}");
static const ALIGNED(4) u8 sText_BattleWillBeStarted[] = _("たいせんを\nかいし します！{PAUSE 60}");
static const ALIGNED(4) u8 sText_EnteringChat[] = _("チャットを\nかいし します！{PAUSE 60}");

const u8 *const gTexts_UR_StartActivity[][GENDER_COUNT][3] = {
    {
        {
            sText_BattleWillBeStarted,
            sText_EnteringChat,
            sText_TradeWillBeStarted
        }, {
            sText_BattleWillBeStarted,
            sText_EnteringChat,
            sText_TradeWillBeStarted
        }
    }, {
        {
            sText_DoneWaitingBattleMale,
            sText_DoneWaitingChatMale,
            sText_TradeWillBeStarted
        }, {
            sText_DoneWaitingBattleFemale,
            sText_DoneWaitingChatFemale,
            sText_TradeWillBeStarted
        }
    }
};

static const ALIGNED(4) u8 sText_BattleDeclinedMale[] = _("ごめん！ ちょっと ポケモンの\nちょうしが わるい みたいなんだ\lまた こんど たいせん しよう\p");
static const ALIGNED(4) u8 sText_BattleDeclinedFemale[] = _("ごめんなさい！\nちょっと ポケモンの ちょうしが\lわるい みたいなの……\pまた こんど\nたいせん しようね！\p");

const u8 *const gTexts_UR_BattleDeclined[GENDER_COUNT] = {
    sText_BattleDeclinedMale,
    sText_BattleDeclinedFemale
};

static const ALIGNED(4) u8 sText_ShowTrainerCardDeclinedMale[] = _("あれ！？ トレーナーカードが\nみあたらない なあ\lごめん！ またこんどね\p");
static const ALIGNED(4) u8 sText_ShowTrainerCardDeclinedFemale[] = {
    0x01, 0x2A, 0xAB, 0xAC, 0x00, 0x64, 0x7A, 0xAE, 0x65, 0xAE, 0x56, 0xAE,
    0x95, 0xFE, 0x45, 0x0A, 0x00, 0x02, 0x50, 0x10, 0x06, 0x15, 0xAC, 0xB0,
    0xB0, 0xFA, 0x3B, 0x22, 0x2E, 0xAB, 0x00, 0x1F, 0x10, 0x0A, 0x2E, 0x45,
    0x18, 0xFB, 0xFF
};

const u8 *const gTexts_UR_ShowTrainerCardDeclined[GENDER_COUNT] = {
    sText_ShowTrainerCardDeclinedMale,
    sText_ShowTrainerCardDeclinedFemale
};

static const ALIGNED(4) u8 sText_IfYouWantToDoSomethingMale[] = _("なにか したくなったら\nまた こえを かけてくれよ\p");
static const ALIGNED(4) u8 sText_IfYouWantToDoSomethingFemale[] = _("なにか したくなったら\nまた こえを かけてね！\p");

const u8 *const gTexts_UR_IfYouWantToDoSomething[GENDER_COUNT] = {
    sText_IfYouWantToDoSomethingMale,
    sText_IfYouWantToDoSomethingFemale
};

const ALIGNED(4) u8 gText_UR_TrainerBattleBusy[] = {
    0x01, 0xAB, 0x00, 0x3B, 0x22, 0x2E, 0xFE, 0x1E, 0x06, 0x16, 0x00, 0x26,
    0x03, 0x3D, 0x37, 0x00, 0x01, 0x29, 0x06, 0x27, 0xFA, 0x1F, 0x10, 0x0A,
    0x2E, 0x45, 0x18, 0xFB, 0xFF
};
const ALIGNED(4) u8 gText_UR_NeedTwoMonsOfLevel30OrLower1[] = {
    0x10, 0x02, 0x0E, 0x2E, 0x2D, 0x00, 0x0D, 0x29, 0x10, 0x22, 0x16, 0x1A,
    0xFE, 0x7A, 0x99, 0x79, 0xA4, 0xA1, 0x26, 0x28, 0x00, 0x1B, 0x08, 0x02,
    0x00, 0x9F, 0x59, 0x73, 0x7E, 0x37, 0xFA, 0xA3, 0x1B, 0x07, 0x00, 0x1B,
    0x12, 0x26, 0x03, 0x00, 0x41, 0x26, 0xFB, 0xFF
};
const ALIGNED(4) u8 gText_UR_NeedTwoMonsOfLevel30OrLower2[] = {
    0x10, 0x02, 0x0E, 0x2E, 0x2D, 0x00, 0x0D, 0x29, 0x10, 0x22, 0x16, 0x1A,
    0xFE, 0x7A, 0x99, 0x79, 0xA4, 0xA1, 0x00, 0x26, 0x28, 0x1B, 0x08, 0x02,
    0x00, 0x9F, 0x59, 0x73, 0x7E, 0x37, 0xFA, 0xA3, 0x1B, 0x07, 0x00, 0x1B,
    0x12, 0x26, 0x03, 0x44, 0x0D, 0xFB, 0xFF
};

static const ALIGNED(4) u8 sText_DeclineChatMale[] = _("そうか\nまた いつでも おいでよ！\p");
static const ALIGNED(4) u8 stext_DeclineChatFemale[] = _("そう……\nまた いつでも きてね！\p");

// Response from partner when player declines chat
const u8 *const gTexts_UR_DeclineChat[GENDER_COUNT] = {
    sText_DeclineChatMale,
    stext_DeclineChatFemale
};

static const ALIGNED(4) u8 sText_ChatDeclinedMale[] = _("あっ ごめん！\nやっぱり いま つごうがわるいんだ\lまた こんど チャット しような\p");
static const ALIGNED(4) u8 sText_ChatDeclinedFemale[] = _("ごめん！\nやっぱり いま つごうが わるいの\lまた こんど チャット しようね\p");

// Response from partner when they decline chat
const u8 *const gTexts_UR_ChatDeclined[GENDER_COUNT] = {
    sText_ChatDeclinedMale,
    sText_ChatDeclinedFemale
};

static const ALIGNED(4) u8 sText_YoureToughMale[] = _("おー！\nなかなか てごわいな！\p");
static const ALIGNED(4) u8 sText_UsedGoodMoveMale[] = _("ここで そんな わざを\nだして くるなんて やるな！\p");
static const ALIGNED(4) u8 sText_BattleSurpriseMale[] = _("さすがだ！\nそんな たたかいかたも あるのか！\p");
static const ALIGNED(4) u8 sText_SwitchedMonsMale[] = _("この ポケモンを\nこんな ばめんで だしてくるとは！\p");
static const ALIGNED(4) u8 sText_YoureToughFemale[] = _("その ポケモン\nすごくよく そだてられてるね！\p");
static const ALIGNED(4) u8 sText_UsedGoodMoveFemale[] = _("そうよ！\nそこで このわざよ！！\p");
static const ALIGNED(4) u8 sText_BattleSurpriseFemale[] = _("すごい！\nそんな たたかいかたも あるのね！\p");
static const ALIGNED(4) u8 sText_SwitchedMonsFemale[] = _("ポケモン いれかえの タイミングが\nぜつみょうね！\p");

const u8 *const gTexts_UR_BattleReaction[GENDER_COUNT][4] = {
    {
        sText_YoureToughMale,
        sText_UsedGoodMoveMale,
        sText_BattleSurpriseMale,
        sText_SwitchedMonsMale
    }, {
        sText_YoureToughFemale,
        sText_UsedGoodMoveFemale,
        sText_BattleSurpriseFemale,
        sText_SwitchedMonsFemale
    }
};

static const ALIGNED(4) u8 sText_LearnedSomethingMale[] = _("なるほど！\nへー ふむふむ\p");
static const ALIGNED(4) u8 sText_ThatsFunnyMale[] = _("また へんなこと いって\nあんまり わらわせるなよ！\p");
static const ALIGNED(4) u8 sText_RandomChatMale1[] = _("へー\nそんなことが あったんだ\p");
static const ALIGNED(4) u8 sText_RandomChatMale2[] = _("……ふんふん なに？\nと いうことは こういうことか？\p");
static const ALIGNED(4) u8 sText_LearnedSomethingFemale[] = _("……え？\nそんなこと しらなかったわ！\p");
static const ALIGNED(4) u8 sText_ThatsFunnyFemale[] = _("あはは！\nなにそれ！\p");
static const ALIGNED(4) u8 sText_RandomChatFemale1[] = _("あっ そうそう！\nそのことよ！\p");
static const ALIGNED(4) u8 sText_RandomChatFemale2[] = _("つまりね……\nうん！ それそれ！\p");

const u8 *const gTexts_UR_ChatReaction[GENDER_COUNT][4] = {
    {
        sText_LearnedSomethingMale,
        sText_ThatsFunnyMale,
        sText_RandomChatMale1,
        sText_RandomChatMale2
    }, {
        sText_LearnedSomethingFemale,
        sText_ThatsFunnyFemale,
        sText_RandomChatFemale1,
        sText_RandomChatFemale2
    }
};

static const ALIGNED(4) u8 sText_ShowedTrainerCardMale1[] = _("いま あいさつがわりに\nトレーナーカードを みせてるんだ\p");
static const ALIGNED(4) u8 sText_ShowedTrainerCardMale2[] = _("これからも\nよろしく！\p");
static const ALIGNED(4) u8 sText_ShowedTrainerCardFemale1[] = _("いま あいさつの かわりに\nトレーナーカードを みせあってるの\p");
static const ALIGNED(4) u8 sText_ShowedTrainerCardFemale2[] = _("これからも\nよろしくね！\p");

const u8 *const gTexts_UR_TrainerCardReaction[GENDER_COUNT][2] = {
    {
        sText_ShowedTrainerCardMale1,
        sText_ShowedTrainerCardMale2
    }, {
        sText_ShowedTrainerCardFemale1,
        sText_ShowedTrainerCardFemale2
    }
};

static const ALIGNED(4) u8 sText_MaleTraded1[] = _("やった！\nこのポケモン ほしかったんだ！\p");
static const ALIGNED(4) u8 sText_MaleTraded2[] = {
    0x0B, 0x37, 0x0C, 0x13, 0x10, 0x00, 0x9F, 0x59, 0x73, 0x7E, 0x2D, 0xFE,
    0x24, 0x50, 0x14, 0x00, 0x0A, 0x03, 0x06, 0x2E, 0x0C, 0x13, 0x00, 0x23,
    0x27, 0x50, 0x10, 0x26, 0xFB, 0xFE, 0xFF
};
static const ALIGNED(4) u8 sText_FemaleTraded1[] = _("いまね ポケモンの\nこうかんを してるの！\p");
static const ALIGNED(4) u8 sText_FemaleTraded2[] = _("ほしい ポケモンが\nやっと こうかんして もらえたわ！\p");

const u8 *const gTexts_UR_TradeReaction[GENDER_COUNT][4] = {
    {
        sText_MaleTraded1,
        sText_MaleTraded2
    }, {
        sText_FemaleTraded1,
        sText_FemaleTraded2
    }
};

const u8 gText_UR_XCheckedTradingBoard[] = _("{STR_VAR_1}は\nこうかんけいじばんを みた！\p");
const ALIGNED(4) u8 gText_UR_RegisterMonAtTradingBoard[] = _("いらっしゃいませ\nここでは こうかんけいじばん に\pごじぶんの ポケモンを とうろく\nすることが できます\pとうろく しますか？");
const ALIGNED(4) u8 gText_UR_TradingBoardInfo[] = {
    0x0A, 0x19, 0x00, 0x0A, 0x03, 0x06, 0x2E, 0x09, 0x02, 0x3D, 0x46, 0x2E,
    0x00, 0x16, 0xFE, 0x9F, 0x59, 0x73, 0x7E, 0x2D, 0x00, 0x14, 0x03, 0x2B,
    0x08, 0x00, 0x0C, 0x13, 0x05, 0x08, 0x14, 0xFB, 0x09, 0x02, 0x3D, 0x46,
    0x2E, 0x2D, 0x00, 0x20, 0x10, 0x00, 0x64, 0x7A, 0xAE, 0x65, 0xAE, 0x37,
    0xFE, 0x0F, 0x19, 0x00, 0x14, 0x03, 0x2B, 0x08, 0x0B, 0x2A, 0x10, 0x00,
    0x9F, 0x59, 0x73, 0x7E, 0x14, 0xFB, 0x13, 0x23, 0x11, 0x19, 0x00, 0x9F,
    0x59, 0x73, 0x7E, 0x2D, 0xFE, 0x0A, 0x03, 0x06, 0x2E, 0x00, 0x0D, 0x29,
    0x0A, 0x14, 0x37, 0x00, 0x44, 0x07, 0x1F, 0x0D, 0xFB, 0x3F, 0x1B, 0x9F,
    0x59, 0x73, 0x7E, 0x2D, 0x00, 0x14, 0x03, 0x2B, 0x08, 0x0C, 0x13, 0xFE,
    0x02, 0x2B, 0x02, 0x2B, 0x15, 0x00, 0x64, 0x7A, 0xAE, 0x65, 0xAE, 0x00,
    0x14, 0x19, 0xFA, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x00, 0x10, 0x19, 0x0C,
    0x2E, 0x44, 0x00, 0x08, 0x41, 0x0B, 0x02, 0xFB, 0x14, 0x03, 0x2B, 0x08,
    0x00, 0x0C, 0x1F, 0x0D, 0x06, 0xAC, 0xFF
};
static const ALIGNED(4) u8 sText_ThankYouForRegistering[] = _("こうかんけいじばん の とうろくが\nかんりょう しました\pごりよう ありがとう\nございました！\p");
static const ALIGNED(4) u8 sText_NobodyHasRegistered[] = _("けいじばんに だれも ポケモンを\nとうろく していません\p\n");
const ALIGNED(4) u8 gText_UR_ChooseRequestedMonType[] = _("ほしい ポケモンの タイプを\nえらんで ください\n");
const ALIGNED(4) u8 gText_UR_WhichMonWillYouOffer[] = _("こうかんに だす ポケモンを\nてもちから えらんで ください\p");
const ALIGNED(4) u8 gText_UR_RegistrationCanceled[] = _("とうろくを ちゅうし しました\p");
const ALIGNED(4) u8 gText_UR_RegistraionCompleted[] = _("とうろくが かんりょう しました！\p");
const ALIGNED(4) u8 gText_UR_TradeCanceled[] = _("こうかんを キャンセルしました\p");
const ALIGNED(4) u8 gText_UR_CancelRegistrationOfMon[] = _("とうろく されている {STR_VAR_1}\nレベル{STR_VAR_2}を かいじょ しますか？");
const ALIGNED(4) u8 gText_UR_CancelRegistrationOfEgg[] = _("とうろく されている タマゴを\nかいじょ しますか？");
const ALIGNED(4) u8 gText_UR_RegistrationCanceled2[] = {
    0x14, 0x03, 0x2B, 0x08, 0x2D, 0x00, 0x06, 0x02, 0x3D, 0x36, 0x00, 0x0C,
    0x1F, 0x0C, 0x10, 0xFB, 0xFF
};
static const ALIGNED(4) u8 sText_TradeTrainersWillBeListed[] = _("こうかんを きぼうしているひとを\nひょうじします");
static const ALIGNED(4) u8 sText_ChooseTrainerToTradeWith2[] = _("こうかん したい トレーナーを\nえらんで ください");
const ALIGNED(4) u8 gText_UR_AskTrainerToMakeTrade[] = _("{STR_VAR_1}に こうかんを\nもうしこみ ますか？");
static const ALIGNED(4) u8 sText_AwaitingResponseFromTrainer2[] = _("……\nあいての へんじを まっています");
static const ALIGNED(4) u8 sText_NotRegisteredAMonForTrade[] = _("あなたが こうかんにだす\nポケモンが とうろくされていません\p");
const ALIGNED(4) u8 gText_UR_DontHaveTypeTrainerWants[] = _("てもちに\n{STR_VAR_1}の ほしがっている\l{STR_VAR_2}ポケモンが ありません\p");
const ALIGNED(4) u8 gText_UR_DontHaveEggTrainerWants[] = _("{STR_VAR_1}の ほしがっている\nタマゴを もっていません\p");

static const ALIGNED(4) u8 sText_PlayerCantTradeForYourMon[] = _("いまは {STR_VAR_1}は あなたの\nポケモンと こうかんできません\p");
static const ALIGNED(4) u8 sText_CantTradeForPartnersMon[] = _("{STR_VAR_1}の ポケモンとは\nいまは こうかんできません\p");

// Unused
static const u8 *const sCantTradeMonTexts[] = {
    sText_PlayerCantTradeForYourMon,
    sText_CantTradeForPartnersMon
};

const ALIGNED(4) u8 gText_UR_TradeOfferRejected[] = _("こうかんを\nことわられ ました\p");
const ALIGNED(4) u8 gText_UR_EggTrade[] = _("タマゴのこうかん");
const ALIGNED(4) u8 gText_UR_ChooseJoinCancel[] = {
    0xF8, 0x0A, 0x04, 0x27, 0x48, 0xF0, 0xF8, 0x00, 0x0B, 0x2E, 0x06, 0x0D,
    0x29, 0xF0, 0xF8, 0x01, 0x24, 0x22, 0x29, 0xFF
};
const ALIGNED(4) u8 gText_UR_ChooseTrainer[] = _("ともだちを えらんでください");
static const ALIGNED(4) u8 sText_ChooseTrainerSingleBattle[] = {
    0x5C, 0x7E, 0x89, 0x79, 0x96, 0x64, 0x79, 0x2D, 0x0D, 0x29, 0x00, 0x14,
    0x23, 0x41, 0x11, 0x2D, 0xFE, 0x04, 0x27, 0x2E, 0x44, 0x08, 0x41, 0x0B,
    0x02, 0xFF
};
static const ALIGNED(4) u8 sText_ChooseTrainerDoubleBattle[] = {
    0x91, 0x98, 0x79, 0x96, 0x64, 0x79, 0x2D, 0x0D, 0x29, 0x00, 0x14, 0x23,
    0x41, 0x11, 0x2D, 0xFE, 0x04, 0x27, 0x2E, 0x44, 0x08, 0x41, 0x0B, 0x02,
    0xFF
};
static const ALIGNED(4) u8 sText_ChooseLeaderMultiBattle[] = _("マルチバトル！\nリーダーを えらんでください");
static const ALIGNED(4) u8 sText_ChooseTrainerToTradeWith[] = {
    0x9F, 0x59, 0x73, 0x7E, 0x19, 0x00, 0x0A, 0x03, 0x06, 0x2E, 0x2D, 0x0D,
    0x29, 0xFE, 0x14, 0x23, 0x41, 0x11, 0x2D, 0x00, 0x04, 0x27, 0x2E, 0x44,
    0x08, 0x41, 0x0B, 0x02, 0xFF
};
static const ALIGNED(4) u8 sText_ChooseTrainerToShareWonderCards[] = _("ふしぎなカードを くばっている\nともだちを えらんでください");
static const ALIGNED(4) u8 sText_ChooseTrainerToShareWonderNews[] = _("ふしぎなニュースを くばっている\nともだちを えらんでください");
static const ALIGNED(4) u8 sText_ChooseLeaderPokemonJump[] = _("ミニポケモンでジャンプ！\nリーダーを えらんでください");
static const ALIGNED(4) u8 sText_ChooseLeaderBerryCrush[] = _("きのみクラッシュ！\nリーダーを えらんでください");
static const ALIGNED(4) u8 sText_ChooseLeaderBerryPicking[] = _("ドードリオのきのみどり！\nリーダーを えらんでください");

const u8 *const gTexts_UR_ChooseTrainer[] = {
    [LINK_GROUP_SINGLE_BATTLE] = sText_ChooseTrainerSingleBattle,
    [LINK_GROUP_DOUBLE_BATTLE] = sText_ChooseTrainerDoubleBattle,
    [LINK_GROUP_MULTI_BATTLE]  = sText_ChooseLeaderMultiBattle,
    [LINK_GROUP_TRADE]         = sText_ChooseTrainerToTradeWith,
    [LINK_GROUP_POKEMON_JUMP]  = sText_ChooseLeaderPokemonJump,
    [LINK_GROUP_BERRY_CRUSH]   = sText_ChooseLeaderBerryCrush,
    [LINK_GROUP_BERRY_PICKING] = sText_ChooseLeaderBerryPicking,
    [LINK_GROUP_WONDER_CARD]   = sText_ChooseTrainerToShareWonderCards,
    [LINK_GROUP_WONDER_NEWS]   = sText_ChooseTrainerToShareWonderNews
};

const ALIGNED(4) u8 gText_UR_SearchingForWirelessSystemWait[] = _("ジョイスポットを さがしています\nしばらく おまちください");
static const ALIGNED(4) u8 sText_MustHaveTwoMonsForDoubleBattle[] = _("ダブルバトルでは 2ひき いじょうの\nポケモンが ひつようです\p");
const ALIGNED(4) u8 gText_UR_AwaitingPlayersResponse[] = _("{STR_VAR_1}からの\nへんじを まっています");
const ALIGNED(4) u8 gText_UR_PlayerHasBeenAskedToRegisterYouPleaseWait[] = _("{STR_VAR_1}に メンバー とうろくを\nおねがいしています！ おまちください");
const ALIGNED(4) u8 gText_UR_AwaitingResponseFromWirelessSystem[] = _("ジョイスポットからの\nへんじを まっています");
static const ALIGNED(4) u8 sText_PleaseWaitForOtherTrainersToGather[] = _("ほかの さんかしゃが そろうまで\nしょうしょう おまちください");

static const ALIGNED(4) u8 sText_NoCardsSharedRightNow[] = {
    0x10, 0x41, 0x02, 0x1F, 0x00, 0x56, 0xAE, 0x95, 0x19, 0x00, 0x1A, 0x02,
    0x1C, 0x1A, 0xFE, 0x05, 0x0A, 0x15, 0x2C, 0x2A, 0x13, 0x00, 0x02, 0x15,
    0x02, 0x26, 0x03, 0x44, 0x0D, 0xB0, 0xFF
};
static const ALIGNED(4) u8 sText_NoNewsSharedRightNow[] = {
    0x10, 0x41, 0x02, 0x1F, 0x00, 0x66, 0x85, 0xAE, 0x5D, 0x19, 0x00, 0x1A,
    0x02, 0x1C, 0x1A, 0xFE, 0x05, 0x0A, 0x15, 0x2C, 0x2A, 0x13, 0x00, 0x02,
    0x15, 0x02, 0x26, 0x03, 0x44, 0x0D, 0xB0, 0xFF
};

const u8 *const gTexts_UR_NoWonderShared[] = {
    sText_NoCardsSharedRightNow,
    sText_NoNewsSharedRightNow
};

const ALIGNED(4) u8 gText_UR_Battle[] = _("たいせん");
const ALIGNED(4) u8 gText_UR_Chat2[] = _("チャット");
const ALIGNED(4) u8 gText_UR_Greetings[] = _("あいさつ");
const ALIGNED(4) u8 gText_UR_Exit[] = _("やめる");

const ALIGNED(4) u8 gText_UR_Exit2[] = _("とじる");
const ALIGNED(4) u8 gText_UR_Info[] = _("せつめいをきく");
const ALIGNED(4) u8 gText_UR_NameWantedOfferLv[] = _("なまえ    ほしいタイプ あげるポケモン  レベル");

const ALIGNED(4) u8 gText_UR_SingleBattle[] = _("シングルバトル");
const ALIGNED(4) u8 gText_UR_DoubleBattle[] = _("ダブルバトル");
const ALIGNED(4) u8 gText_UR_MultiBattle[] = _("マルチバトル");
const ALIGNED(4) u8 gText_UR_PokemonTrades[] = _("ポケモンこうかん");
const ALIGNED(4) u8 gText_UR_Chat[] = _("チャット");
const ALIGNED(4) u8 gText_UR_Cards[] = _("カード");
const ALIGNED(4) u8 gText_UR_WonderCards[] = _("ふしぎなカード");
const ALIGNED(4) u8 gText_UR_WonderNews[] = _("ふしぎなニュース");
const ALIGNED(4) u8 gText_UR_PokemonJump[] = _("ポケモンジャンプ");
const ALIGNED(4) u8 gText_UR_BerryCrush[] = _("きのみクラッシュ");
const ALIGNED(4) u8 gText_UR_BerryPicking[] = _("きのみどり");
const ALIGNED(4) u8 gText_UR_Search[] = _("サーチ");
const ALIGNED(4) u8 gText_UR_SpinTrade[] = _("ぐるぐるこうかん");
const ALIGNED(4) u8 gText_UR_ItemTrade[] = _("アイテムトレード");

const u8 *const sLinkGroupActivityNameTexts[] = {
    [ACTIVITY_NONE]            = gText_UR_EmptyString,
    [ACTIVITY_BATTLE_SINGLE]   = gText_UR_SingleBattle,
    [ACTIVITY_BATTLE_DOUBLE]   = gText_UR_DoubleBattle,
    [ACTIVITY_BATTLE_MULTI]    = gText_UR_MultiBattle,
    [ACTIVITY_TRADE]           = gText_UR_PokemonTrades,
    [ACTIVITY_CHAT]            = gText_UR_Chat,
    [ACTIVITY_WONDER_CARD_DUP] = gText_UR_WonderCards,
    [ACTIVITY_WONDER_NEWS_DUP] = gText_UR_WonderNews,
    [ACTIVITY_CARD]            = gText_UR_Cards,
    [ACTIVITY_POKEMON_JUMP]    = gText_UR_PokemonJump,
    [ACTIVITY_BERRY_CRUSH]     = gText_UR_BerryCrush,
    [ACTIVITY_BERRY_PICK]      = gText_UR_BerryPicking,
    [ACTIVITY_SEARCH]          = gText_UR_Search,
    [ACTIVITY_SPIN_TRADE]      = gText_UR_SpinTrade,
    [ACTIVITY_ITEM_TRADE]      = gText_UR_ItemTrade
};

static const ALIGNED(4) u8 sText_ItsNormalCard[] = _("ノーマルカードだ！");
static const ALIGNED(4) u8 sText_ItsBronzeCard[] = _("ブロンズカードだ！");
static const ALIGNED(4) u8 sText_ItsCopperCard[] = _("カッパーカードだ！");
static const ALIGNED(4) u8 sText_ItsSilverCard[] = _("シルバーカードだ！");
static const ALIGNED(4) u8 sText_ItsGoldCard[] = _("ゴールドカードだ！");

const u8 *const gTexts_UR_CardColor[] = {
    sText_ItsNormalCard,
    sText_ItsBronzeCard,
    sText_ItsCopperCard,
    sText_ItsSilverCard,
    sText_ItsGoldCard
};

const ALIGNED(4) u8 gText_UR_TrainerCardInfoPage1[] = _("{DYNAMIC 0}の {DYNAMIC 1}の\nトレーナーカードを みせてもらった\l{DYNAMIC 2}\pポケモンずかん {DYNAMIC 3}\nプレイ じかん {DYNAMIC 4}：{DYNAMIC 5}\p");
const ALIGNED(4) u8 gText_UR_TrainerCardInfoPage2[] = {
    0x10, 0x02, 0x0E, 0x2E, 0x00, 0x06, 0x11, 0xF7, 0x00, 0x00, 0x1F, 0x09,
    0xF7, 0x02, 0xFE, 0x0A, 0x03, 0x06, 0x2E, 0x00, 0xF7, 0x03, 0x06, 0x02,
    0xFB, 0xB3, 0xF7, 0x04, 0x00, 0xF7, 0x05, 0xFE, 0x00, 0xF7, 0x06, 0x00,
    0xF7, 0x07, 0xFB, 0xFF
};
static const ALIGNED(4) u8 sText_GladToMeetYouMale[] = {
    0xF7, 0x01, 0xB3, 0x0A, 0x2A, 0x06, 0x27, 0x23, 0x00, 0x26, 0x2B, 0x0C,
    0x08, 0xAB, 0xFC, 0x08, 0x3C, 0xFF
};
static const ALIGNED(4) u8 sText_GladToMeetYouFemale[] = {
    0xF7, 0x01, 0xB3, 0x0A, 0x2A, 0x06, 0x27, 0x23, 0x00, 0x26, 0x2B, 0x0C,
    0x08, 0x18, 0xAB, 0xFC, 0x08, 0x3C, 0xFF
};

const u8 *const gTexts_UR_GladToMeetYou[GENDER_COUNT] = {
    sText_GladToMeetYouMale,
    sText_GladToMeetYouFemale
};

const ALIGNED(4) u8 gText_UR_FinishedCheckingPlayersTrainerCard[] = {
    0xF7, 0x01, 0x19, 0x00, 0x64, 0x7A, 0xAE, 0x65, 0xAE, 0x56, 0xAE, 0x95,
    0x2D, 0xFE, 0x20, 0x05, 0x2C, 0x50, 0x10, 0xAB, 0xFC, 0x08, 0x3C, 0xFF
};
