#ifndef GUARD_CEREADER_TOOL_H
#define GUARD_CEREADER_TOOL_H

#include "global.h"
#include "constants/trainer_tower.h"

struct TrainerTowerTrainer
{
    /* 0x000 */ u8 name[8];
    /* 0x008 */ u8 facilityClass;
    /* 0x009 */ u8 textColor;
    /* 0x00A */ u16 dummy;
    /* 0x00C */ u16 speechBefore[6];
    /* 0x018 */ u16 speechWin[6];
    /* 0x024 */ u16 speechLose[6];
    /* 0x030 */ u16 speechAfter[6];
    /* 0x03C */ struct BattleTowerPokemon mons[PARTY_SIZE];
};

struct TrainerTowerFloor
{
    /* 0x000 */ u8 id;
    /* 0x001 */ u8 floorIdx;
    /* 0x002 */ u8 challengeType;
    /* 0x003 */ u8 prize;
    /* 0x004 */ struct TrainerTowerTrainer trainers[MAX_TRAINERS_PER_FLOOR];
    /* 0x3D0 */ u32 checksum;
};

struct EReaderTrainerTowerSetSubstruct
{
    /* 0x000 */ u8 numFloors;
    /* 0x001 */ u8 id;
    /* 0x002 */ u16 dummy;
    /* 0x004 */ u32 checksum;
};

struct EReaderTrainerTowerSet
{
    /* 0x000 */ u8 numFloors;
    /* 0x001 */ u8 id;
    /* 0x002 */ u16 dummy;
    /* 0x004 */ u32 checksum;
    /* 0x008 */ struct TrainerTowerFloor floors[MAX_TRAINER_TOWER_FLOORS];
};

bool32 ValidateTrainerTowerData(struct EReaderTrainerTowerSet * ttdata);
bool32 CEReaderTool_SaveTrainerTower(struct EReaderTrainerTowerSet * ttdata);
bool32 CEReaderTool_LoadTrainerTower(struct EReaderTrainerTowerSet * ttdata);
bool32 ReadTrainerTowerAndValidate(void);

#endif //GUARD_CEREADER_TOOL_H
