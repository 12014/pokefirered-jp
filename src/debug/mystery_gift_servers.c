#include "global.h"

#if DEBUG
#include "debug.h"
#include "mystery_gift_server.h"

static EWRAM_DATA u32 sUnknown_0203F714[2] = {0xBC, 0xBC};

struct DebugMysteryGiftServer
{
    u32 type;
    bool32 isWonderCard;
    const struct MysteryGiftServerCmd *script;
    const u8 *name;
};

extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderCard[];
extern const struct MysteryGiftServerCmd gMysteryGiftServerScript_SendWonderNews[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp1[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp2[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp3[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp4[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp5[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp6[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp7[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp8[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp9[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Stamp10[];
extern const struct MysteryGiftServerCmd gDebugServerScript_BattleCard[];
extern const struct MysteryGiftServerCmd gDebugServerScript_Trainer[];
extern const struct MysteryGiftServerCmd gDebugServerScript_StampNews[];
extern const struct MysteryGiftServerCmd gDebugServerScript_TrainerNews[];
extern const struct MysteryGiftServerCmd gDebugServerScript_BattleNews[];
extern const struct MysteryGiftServerCmd gDebugServerScript_AuroraTicket[];
extern const struct MysteryGiftServerCmd gDebugServerScript_MysticTicket[];
extern const struct MysteryGiftServerCmd gDebugServerScript_AlteringCave[];
extern const struct MysteryGiftServerCmd gDebugServerScript_RecordNews[];
extern const struct MysteryGiftServerCmd gDebugServerScript_InvalidData[];

static const u8 sText_FriendCard[] = _("ともだちカード はいふ");
static const u8 sText_FriendNews[] = _("ともだちニュース はいふ");
static const u8 sText_Stamp1[] = _("スタンプサーバ1");
static const u8 sText_Stamp2[] = _("スタンプサーバ2");
static const u8 sText_Stamp3[] = _("スタンプサーバ3");
static const u8 sText_Stamp4[] = _("スタンプサーバ4");
static const u8 sText_Stamp5[] = _("スタンプサーバ5");
static const u8 sText_Stamp6[] = _("スタンプサーバ6");
static const u8 sText_Stamp7[] = _("スタンプサーバ7");
static const u8 sText_Stamp8[] = _("スタンプサーバ8");
static const u8 sText_Stamp9[] = _("スタンプサーバ9");
static const u8 sText_Stamp10[] = _("スタンプサーバ10");
static const u8 sText_BattleCard[] = _("つうしんカード サーバ");
static const u8 sText_Trainer[] = _("トレーナーはいふサーバ");
static const u8 sText_StampNews[] = _("スタンプニュース サーバ");
static const u8 sText_TrainerNews[] = _("トレーナーニュース サーバ");
static const u8 sText_BattleNews[] = _("つうしんカードよう ニュースサーバ");
static const u8 sText_AuroraTicket[] = _("オーロラ チケット はいふ サーバ");
static const u8 sText_MysticTicket[] = _("しんぴのチケット はいふ サーバ");
static const u8 sText_AlteringCave[] = _("へんげの どうくつカードはいふ サーバ");
static const u8 sText_RecordNews[] = _("レコード ニュースじっけんサーバ");
static const u8 sText_InvalidData[] = _("だめデータ そうしん サーバ");

static const struct DebugMysteryGiftServer sServers[] =
{
    { MES_TYPE_FRIEND_CARD, TRUE, gMysteryGiftServerScript_SendWonderCard, sText_FriendCard },
    { MES_TYPE_FRIEND_NEWS, FALSE, gMysteryGiftServerScript_SendWonderNews, sText_FriendNews },
    { MES_TYPE_STAMP_1, TRUE, gDebugServerScript_Stamp1, sText_Stamp1 },
    { MES_TYPE_STAMP_2, TRUE, gDebugServerScript_Stamp2, sText_Stamp2 },
    { MES_TYPE_STAMP_3, TRUE, gDebugServerScript_Stamp3, sText_Stamp3 },
    { MES_TYPE_STAMP_4, TRUE, gDebugServerScript_Stamp4, sText_Stamp4 },
    { MES_TYPE_STAMP_5, TRUE, gDebugServerScript_Stamp5, sText_Stamp5 },
    { MES_TYPE_STAMP_6, TRUE, gDebugServerScript_Stamp6, sText_Stamp6 },
    { MES_TYPE_STAMP_7, TRUE, gDebugServerScript_Stamp7, sText_Stamp7 },
    { MES_TYPE_STAMP_8, TRUE, gDebugServerScript_Stamp8, sText_Stamp8 },
    { MES_TYPE_STAMP_9, TRUE, gDebugServerScript_Stamp9, sText_Stamp9 },
    { MES_TYPE_STAMP_10, TRUE, gDebugServerScript_Stamp10, sText_Stamp10 },
    { MES_TYPE_BATTLE_CARD, TRUE, gDebugServerScript_BattleCard, sText_BattleCard },
    { MES_TYPE_TRAINER, TRUE, gDebugServerScript_Trainer, sText_Trainer },
    { MES_TYPE_STAMP_NEWS, FALSE, gDebugServerScript_StampNews, sText_StampNews },
    { MES_TYPE_TRAINER_NEWS, FALSE, gDebugServerScript_TrainerNews, sText_TrainerNews },
    { MES_TYPE_BATTLE_NEWS, FALSE, gDebugServerScript_BattleNews, sText_BattleNews },
    { MES_TYPE_AURORA_TICKET, TRUE, gDebugServerScript_AuroraTicket, sText_AuroraTicket },
    { MES_TYPE_MYSTIC_TICKET, TRUE, gDebugServerScript_MysticTicket, sText_MysticTicket },
    { MES_TYPE_ALTERING_CAVE, TRUE, gDebugServerScript_AlteringCave, sText_AlteringCave },
    { MES_TYPE_RECORD_NEWS, FALSE, gDebugServerScript_RecordNews, sText_RecordNews },
    { MES_TYPE_INVALID_DATA, TRUE, gDebugServerScript_InvalidData, sText_InvalidData },
};

static const struct DebugMysteryGiftServer *GetServer(u32 type)
{
    u32 i;

    AGB_ASSERT_EX(type < MES_TYPE_MAX, "mevent_data.c", 186);
    for (i = 0; i < MES_TYPE_MAX; i++)
    {
        if (sServers[i].type == type)
            return &sServers[i];
    }
    AGB_ASSERT_EX(0, "mevent_data.c", 192);
    return NULL;
}

const struct MysteryGiftServerCmd *Debug_GetMysteryGiftServerScript(u32 type)
{
    return GetServer(type)->script;
}

const u8 *Debug_GetMysteryGiftServerName(u32 type)
{
    return GetServer(type)->name;
}

bool32 Debug_IsWonderCardServer(u32 type)
{
    return GetServer(type)->isWonderCard;
}

bool32 Debug_HasMysteryGiftServerScript(u32 type)
{
    return GetServer(type)->script != NULL;
}
#endif
