#include "global.h"

#if DEBUG
#include "debug.h"
#include "new_game.h"
#include "pokemon.h"
#include "string_util.h"
#include "constants/easy_chat.h"

void Debug_CreateEReaderTrainer(struct BattleTowerEReaderTrainer *trainer, const u8 *name, u32 trainerId)
{
    s32 i;

    trainer->trainerClass = trainerId % 150;
    SetTrainerId(trainerId, trainer->trainerId);
    StringCopy_PlayerName(trainer->name, name);
    for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
        trainer->greeting[i] = gSaveBlock1Ptr->easyChatBattleStart[i];

    trainer->farewellPlayerLost[0] = EC_WORD_MATCH_UP;
    trainer->farewellPlayerLost[1] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerLost[2] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerLost[3] = EC_WORD_MATCH_UP;
    trainer->farewellPlayerLost[4] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerLost[5] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerWon[0] = EC_WORD_MATCH_UP;
    trainer->farewellPlayerWon[1] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerWon[2] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerWon[3] = EC_WORD_MATCH_UP;
    trainer->farewellPlayerWon[4] = EC_WORD_YES_SIR_EXCL;
    trainer->farewellPlayerWon[5] = EC_WORD_YES_SIR_EXCL;

    for (i = 0; i < 3; i++)
        ConvertPokemonToBattleTowerPokemon(&gPlayerParty[i], &trainer->party[i]);

    SetEReaderTrainerChecksum(trainer);
}
#endif
