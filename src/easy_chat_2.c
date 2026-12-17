#include "global.h"
#include "gflib.h"
#include "easy_chat.h"
#include "event_data.h"
#include "menu.h"
#include "mystery_gift.h"
#include "overworld.h"
#include "strings.h"
#include "task.h"
#include "constants/songs.h"

extern const u8 gText_EditingWords[];

#define EC_TASK_STATE        0
#define EC_TASK_TYPE         1
#define EC_TASK_WORDS        2
#define EC_TASK_MAINCALLBACK 4
#define EC_TASK_UNK06        6
#define EC_TASK_SIZE         7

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
    EC_STATE_EDIT_PHRASE,
    EC_STATE_MENU,
    EC_STATE_CHOOSE_GROUP,
    EC_STATE_CHOOSE_WORD,
    EC_STATE_CONFIRM_QUIT,
    EC_STATE_CONFIRM_ERASE,
    EC_STATE_CONFIRM_PHRASE,
};

typedef enum {
    EC_KEY_RIGHT,
    EC_KEY_LEFT,
    EC_KEY_UP,
    EC_KEY_DOWN,
    EC_KEY_PAGE_UP,
    EC_KEY_PAGE_DOWN,
} EasyChatKeyCommand;


#define EC_GROUP_COLUMNS            3
#define EC_WORD_COLUMNS             3
#define EC_VISIBLE_GROUP_ROWS       4
#define EC_VISIBLE_WORD_ROWS        4
#define EC_BLUE_BOX_CURSOR_X          0xFF
#define EC_NUM_MENU_OPTIONS         3
#define EC_KANA_ROWS                4
#define EC_MODE_GROUPS              0
#define EC_MODE_ALPHABET            1

struct EasyChatScreenTemplate
{
    u8 type;
    u8 numColumns;
    u8 numRows;
    u8 frameId;
    const u8 *titleText;
    const u8 *instructionsText1;
    const u8 *instructionsText2;
    const u8 *confirmText1;
    const u8 *confirmText2;
};

struct EasyChatScreen
{
    /*0x00*/ u8 type;
    /*0x01*/ u8 templateId;
    /*0x02*/ u8 numColumns;
    /*0x03*/ u8 numRows;
    /*0x04*/ u8 state;
    /*0x05*/ s8 mainCursorColumn;
    /*0x06*/ s8 mainCursorRow;
    /*0x07*/ u8 numWords;
    /*0x08*/ u8 stateBackup;
    /*0x09*/ bool8 isAlphaMode;
    /*0x0A*/ s8 selectGroupCursorX;
    /*0x0B*/ s8 selectGroupCursorY;
    /*0x0C*/ u8 selectGroupRowsAbove;
    /*0x0D*/ u8 selectGroupNumRows;
    /*0x0E*/ u8 selectWordRowsAbove;
    /*0x0F*/ u8 selectWordNumRows;
    /*0x10*/ s8 selectWordCursorX;
    /*0x11*/ s8 selectWordCursorY;
    /*0x14*/ u16 *words;
    /*0x18*/ u16 ecWordBuffer[9];
};

static EWRAM_DATA struct EasyChatScreen * sEasyChatScreen = NULL;

static void CB2_EasyChatScreen(void);
static void Task_InitEasyChat(u8 taskId);
static void Task_RunEasyChat(u8 taskId);
static bool8 Task_InitEasyChatInternal(u8 taskId);
static void DismantleEasyChat(MainCallback cb);
static void CompareProfileResponseWithPassphrase(void);
static void CompareQuestionnaireResponseWithPassphrase(void);
static bool8 EasyChat_AllocateResources(u8 type, u16 *words);
static void EasyChat_FreeResources(void);
static u16 EasyChatScreen_HandleJoypad(void);
static u16 HandleJoypad_SelectField(void);
static u16 HandleJoypad_SelectFooter(void);
static u16 HandleJoypad_SelectGroup(void);
static u16 HandleJoypad_SelectWord(void);
static u16 Cancel_HandleYesNoMenu(void);
static u16 Confirm_HandleYesNoMenu(void);
static u16 DelAll_HandleYesNoMenu(void);
static u16 Cancel_CreateYesNoMenu(void);
static u16 DelAll_CreateYesNoMenu(void);
static u16 Confirm_CreateYesNoMenu(void);
static u16 GetPreviousScreenState(void);
static u16 OpenSelectedGroup(void);
static u16 BackOutFromGroupToFieldSelect(void);
static u16 ToggleGroupAlphaMode(void);
static u16 DeleteSelectedWord(void);
static u16 PlaceSelectedWord(void);
static void CommitECWords(void);
static void DeleteAllECFields(void);
static void SetEasyChatWordToField(u16 easyChatWord);
static bool8 HasECMessageChanged(void);
static u16 SelectGroupCursorAction(EasyChatKeyCommand key);
static u16 UpdateSelectGroupCursorPos_OutsideBlueBox_GroupMode(EasyChatKeyCommand key);
static u16 UpdateSelectGroupCursorPos_OutsideBlueBox_AlphaMode(EasyChatKeyCommand key);
static u16 UpdateSelectGroupCursorPos_InsideBlueBox(EasyChatKeyCommand key);
static void GroupCursorMoveToBlueBox(void);
static void GroupCursorWrapAroundLeft(void);
static u16 SelectWordCursorAction(EasyChatKeyCommand key);
static u16 GetSelectedFieldIndex(void);
static u16 GetSelectedGroupIndex(void);
static u16 GetSelectedKanaIndex(void);
static u16 GetSelectWordCursorPos(void);
static u8 GetMaxGroupCursorXinAlphaMode(u8 cursorY);
static void MoveGroupCursorXToMaxCol(void);
static void MoveWordCursorXToMaxCol(void);
static bool8 GroupSelectCursorXPosTooFarRight(void);
static bool8 WordSelectCursorXPosTooFarRight(void);
static bool8 IsPhraseDifferentThanPlayerInput(const u16 *wordsToCompare, u8 numWords);
static u8 GetEasyChatScreenTemplateId(u8 type);
static bool32 IsEcWordBufferUninitialized(void);

void DoEasyChatScreen(u8 type, u16 *words, MainCallback callback)
{
    u8 taskId;
    ResetTasks();
    taskId = CreateTask(Task_InitEasyChat, 0);
    gTasks[taskId].data[EC_TASK_TYPE] = type;
    SetWordTaskArg(taskId, EC_TASK_WORDS, (uintptr_t)words);
    SetWordTaskArg(taskId, EC_TASK_MAINCALLBACK, (uintptr_t)callback);
    SetMainCallback2(CB2_EasyChatScreen);
}

static void CB2_EasyChatScreen(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

static void VBlankCallback_EasyChatScreen(void)
{
    TransferPlttBuffer();
    LoadOam();
    ProcessSpriteCopyRequests();
}

static void SetEasyChatTaskFunc(u8 taskId, TaskFunc func)
{
    gTasks[taskId].func = func;
    gTasks[taskId].data[EC_TASK_STATE] = 0;
}

static void Task_InitEasyChat(u8 taskId)
{
    if (!IsUpdateLinkStateCBActive())
    {
        while (Task_InitEasyChatInternal(taskId))
            ;
    }
    else
    {
        if (Task_InitEasyChatInternal(taskId) == TRUE)
            return;
    }
    SetEasyChatTaskFunc(taskId, Task_RunEasyChat);
}

static void Task_RunEasyChat(u8 taskId)
{
    u16 action;
    s16 *data;

    data = gTasks[taskId].data;
    switch (data[EC_TASK_STATE])
    {
    case 0:
        SetVBlankCallback(VBlankCallback_EasyChatScreen);
        BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
        BeginNormalPaletteFade(PALETTES_ALL, -1, 16, 0, RGB_BLACK);
        data[EC_TASK_STATE]++;
        break;
    case 1:
        action = EasyChatScreen_HandleJoypad();
        if (action == EC_CMD_EXIT)
        {
            BeginNormalPaletteFade(PALETTES_ALL, -1, 0, 16, RGB_BLACK);
            data[EC_TASK_STATE] = 3;
        }
        else if (action != EC_CMD_NONE)
        {
            PlaySE(SE_SELECT);
            EasyChatInterfaceCommand_Setup(action);
            data[EC_TASK_STATE]++;
        }
        break;
    case 2:
        if (!EasyChatInterfaceCommand_Run())
            data[EC_TASK_STATE] = 1;
        break;
    case 3:
        if (!gPaletteFade.active)
        {
            if (data[EC_TASK_TYPE] == EASY_CHAT_TYPE_QUESTIONNAIRE)
                CompareQuestionnaireResponseWithPassphrase();
            if (data[EC_TASK_TYPE] == EASY_CHAT_TYPE_PROFILE)
            {
                FlagSet(FLAG_SYS_SET_TRAINER_CARD_PROFILE);
                CompareProfileResponseWithPassphrase();
            }
            DismantleEasyChat((MainCallback)GetWordTaskArg(taskId, EC_TASK_MAINCALLBACK));
        }
        break;
    }
}

static bool8 Task_InitEasyChatInternal(u8 taskId)
{
    s16 *data;

    data = gTasks[taskId].data;
    switch (data[EC_TASK_STATE])
    {
    case 0:
        SetVBlankCallback(NULL);
        ResetSpriteData();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        break;
    case 1:
        if (!InitEasyChatSelection())
            DismantleEasyChat((MainCallback)GetWordTaskArg(taskId, EC_TASK_MAINCALLBACK));
        break;
    case 2:
        if (!EasyChat_AllocateResources(data[EC_TASK_TYPE], (u16 *)GetWordTaskArg(taskId, EC_TASK_WORDS)))
            DismantleEasyChat((MainCallback)GetWordTaskArg(taskId, EC_TASK_MAINCALLBACK));
        break;
    case 3:
        if (!InitEasyChatGraphicsWork())
            DismantleEasyChat((MainCallback)GetWordTaskArg(taskId, EC_TASK_MAINCALLBACK));
        break;
    case 4:
        if (LoadEasyChatGraphics())
            return TRUE;
        break;
    default:
        return FALSE;
    }
    data[EC_TASK_STATE]++;
    return TRUE;
}

static void DismantleEasyChat(MainCallback callback)
{
    DestroyEasyChatSelectionData();
    EasyChat_FreeResources();
    DestroyEasyChatGraphicsResources();
    FreeAllWindowBuffers();
    SetMainCallback2(callback);
}

void ShowEasyChatScreen(void)
{
    u16 *words;
    switch (gSpecialVar_0x8004)
    {
    case EASY_CHAT_TYPE_PROFILE:
        words = gSaveBlock1Ptr->easyChatProfile;
        break;
    case EASY_CHAT_TYPE_BATTLE_START:
        words = gSaveBlock1Ptr->easyChatBattleStart;
        break;
    case EASY_CHAT_TYPE_BATTLE_WON:
        words = gSaveBlock1Ptr->easyChatBattleWon;
        break;
    case EASY_CHAT_TYPE_BATTLE_LOST:
        words = gSaveBlock1Ptr->easyChatBattleLost;
        break;
    case EASY_CHAT_TYPE_QUESTIONNAIRE:
        words = GetQuestionnaireWordsPtr();
        break;
    case EASY_CHAT_TYPE_MAIL:
        words = gSaveBlock1Ptr->mail[gSpecialVar_0x8005].words;
        break;
    default:
        return;
    }
    DoEasyChatScreen(gSpecialVar_0x8004, words, CB2_ReturnToFieldContinueScript);
}

// Mystery event phrase with exciting anticipation
static const u16 sECPhrase_MysteryEventIsExciting[] = {
    EC_WORD_MYSTERY,
    EC_WORD_EVENT,
    EC_WORD_ANTICIPATION,
    EC_WORD_EXCITING
};

static void CompareProfileResponseWithPassphrase(void)
{
    gSpecialVar_0x8004 = IsPhraseDifferentThanPlayerInput(sECPhrase_MysteryEventIsExciting, NELEMS(sECPhrase_MysteryEventIsExciting));
}
// Friend, full, mystery, link
static const u16 sECPhrase_LinkTogetherWithAll[] = {
    EC_WORD_FRIEND,
    EC_WORD_FULL,
    EC_WORD_MYSTERY,
    EC_WORD_LINK
};

static void CompareQuestionnaireResponseWithPassphrase(void)
{
    gSpecialVar_0x8004 = IsPhraseDifferentThanPlayerInput(sECPhrase_LinkTogetherWithAll, NELEMS(sECPhrase_LinkTogetherWithAll));
}

static const struct EasyChatScreenTemplate sEasyChatScreenTemplates[] = {
    {
        .type = EASY_CHAT_TYPE_PROFILE,
        .numColumns = 2,
        .numRows = 2,
        .frameId = 0,
        .titleText =  gText_Profile,
        .instructionsText1 = gText_CombineFourWordsOrPhrases,
        .instructionsText2 = gText_AndMakeYourProfile,
        .confirmText1 = gText_YourProfile,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_BATTLE_START,
        .numColumns = 3,
        .numRows = 2,
        .frameId = 1,
        .titleText =  gText_AtTheBattlesStart,
        .instructionsText1 = gText_MakeMessageSixPhrases,
        .instructionsText2 = gText_MaxTwoTwelveLetterPhrases,
        .confirmText1 = gText_YourFeelingAtTheBattlesStart,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_BATTLE_WON,
        .numColumns = 3,
        .numRows = 2,
        .frameId = 1,
        .titleText =  gText_UponWinningABattle,
        .instructionsText1 = gText_MakeMessageSixPhrases,
        .instructionsText2 = gText_MaxTwoTwelveLetterPhrases,
        .confirmText1 = gText_WhatYouSayIfYouWin,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_BATTLE_LOST,
        .numColumns = 3,
        .numRows = 2,
        .frameId = 1,
        .titleText =  gText_UponLosingABattle,
        .instructionsText1 = gText_MakeMessageSixPhrases,
        .instructionsText2 = gText_MaxTwoTwelveLetterPhrases,
        .confirmText1 = gText_WhatYouSayIfYouLose,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_MAIL,
        .numColumns = 3,
        .numRows = 3,
        .frameId = 2,
        .titleText =  NULL,
        .instructionsText1 = gText_CombineNineWordsOrPhrases,
        .instructionsText2 = gText_AndMakeAMessage,
        .confirmText1 = gText_TheMailMessage,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_MAIL_NO_CONFIRM,
        .numColumns = 2,
        .numRows = 2,
        .frameId = 0,
        .instructionsText1 = gText_CombineNineWordsOrPhrases,
        .instructionsText2 = gText_AndMakeAMessage,
    }, {
        .type = EASY_CHAT_TYPE_BARD_SONG,
        .numColumns = 3,
        .numRows = 2,
        .frameId = 1,
        .titleText =  gText_TheBardsSong,
        .instructionsText1 = gText_ChangeJustOneWordOrPhrase,
        .instructionsText2 = gText_AndImproveTheBardsSong,
        .confirmText1 = gText_TheNewSong,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_INTERVIEW,
        .numColumns = 2,
        .numRows = 2,
        .frameId = 0,
        .titleText =  gText_Interview,
        .instructionsText1 = gText_FindWordsThatDescribeYour,
        .instructionsText2 = gText_FeelingsRightNow,
        .confirmText1 = gText_TheAnswer,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_TRENDY_PHRASE,
        .numColumns = 2,
        .numRows = 1,
        .frameId = 3,
        .titleText =  gText_WhatsHipAndHappening,
        .instructionsText1 = gText_CombineTwoWordsOrPhrases,
        .instructionsText2 = gText_AndMakeATrendySaying,
        .confirmText1 = gText_TheTrendySaying,
        .confirmText2 = gText_IsAsShownOkay
    }, {
        .type = EASY_CHAT_TYPE_QUESTIONNAIRE,
        .numColumns = 2,
        .numRows = 2,
        .frameId = 0,
        .titleText =  gText_Questionnaire,
        .instructionsText1 = gText_CombineFourWordsOrPhrases,
        .instructionsText2 = gText_AndFillOutTheQuestionnaire,
        .confirmText1 = gText_TheAnswer,
        .confirmText2 = gText_IsAsShownOkay
    }
};

static bool8 EasyChat_AllocateResources(u8 type, u16 *words)
{
    u8 templateId;

    sEasyChatScreen = Alloc(sizeof(*sEasyChatScreen));
    if (sEasyChatScreen == NULL)
        return FALSE;

    sEasyChatScreen->type = type;
    sEasyChatScreen->words = words;
    sEasyChatScreen->state = EC_STATE_EDIT_PHRASE;
    sEasyChatScreen->mainCursorColumn = 0;
    sEasyChatScreen->mainCursorRow = 0;
    sEasyChatScreen->isAlphaMode = EC_MODE_GROUPS;
    templateId = GetEasyChatScreenTemplateId(type);

    sEasyChatScreen->numColumns = sEasyChatScreenTemplates[templateId].numColumns;
    sEasyChatScreen->numRows = sEasyChatScreenTemplates[templateId].numRows;
    sEasyChatScreen->numWords = sEasyChatScreen->numColumns * sEasyChatScreen->numRows;
    sEasyChatScreen->templateId = templateId;

    CpuCopy16(words, sEasyChatScreen->ecWordBuffer, sEasyChatScreen->numWords * sizeof(u16));
    sEasyChatScreen->selectGroupNumRows = 1 + (GetNumDisplayableGroups() - 1) / EC_GROUP_COLUMNS;
    return TRUE;
}

static void EasyChat_FreeResources(void)
{
    if (sEasyChatScreen != NULL)
        Free(sEasyChatScreen);
}

static u16 EasyChatScreen_HandleJoypad(void)
{
    switch (sEasyChatScreen->state)
    {
    case EC_STATE_EDIT_PHRASE:
        return HandleJoypad_SelectField();
    case EC_STATE_MENU:
        return HandleJoypad_SelectFooter();
    case EC_STATE_CHOOSE_GROUP:
        return HandleJoypad_SelectGroup();
    case EC_STATE_CHOOSE_WORD:
        return HandleJoypad_SelectWord();
    case EC_STATE_CONFIRM_QUIT:
        return Cancel_HandleYesNoMenu();
    case EC_STATE_CONFIRM_ERASE:
        return DelAll_HandleYesNoMenu();
    case EC_STATE_CONFIRM_PHRASE:
        return Confirm_HandleYesNoMenu();
    }
    return EC_CMD_NONE;
}

static u16 HandleJoypad_SelectField(void)
{
    do
    {
        if (JOY_NEW(A_BUTTON))
        {
            sEasyChatScreen->state = EC_STATE_CHOOSE_GROUP;
            sEasyChatScreen->selectGroupCursorX = 0;
            sEasyChatScreen->selectGroupCursorY = 0;
            sEasyChatScreen->selectGroupRowsAbove = 0;
            return EC_CMD_OPEN_CATEGORY_WINDOW;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            return Cancel_CreateYesNoMenu();
        }
        else if (JOY_NEW(START_BUTTON))
        {
            return Confirm_CreateYesNoMenu();
        }
        else if (JOY_NEW(DPAD_UP))
        {
            sEasyChatScreen->mainCursorRow--;
            break;
        }
        else if (JOY_NEW(DPAD_LEFT))
        {
            sEasyChatScreen->mainCursorColumn--;
            break;
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            sEasyChatScreen->mainCursorRow++;
            break;
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            sEasyChatScreen->mainCursorColumn++;
            break;
        }

        return EC_CMD_NONE;
    } while (0);

    if (sEasyChatScreen->mainCursorRow < 0)
        sEasyChatScreen->mainCursorRow = sEasyChatScreenTemplates[sEasyChatScreen->templateId].numRows;
    if (sEasyChatScreen->mainCursorRow > sEasyChatScreenTemplates[sEasyChatScreen->templateId].numRows)
        sEasyChatScreen->mainCursorRow = 0;

    if (sEasyChatScreen->mainCursorRow == sEasyChatScreenTemplates[sEasyChatScreen->templateId].numRows)
    {
        if (sEasyChatScreen->mainCursorColumn >= EC_NUM_MENU_OPTIONS)
            sEasyChatScreen->mainCursorColumn = EC_NUM_MENU_OPTIONS - 1;
        sEasyChatScreen->state = EC_STATE_MENU;
        return EC_CMD_POSITION_MENU_CURSOR;
    }
    else
    {
        if (sEasyChatScreen->mainCursorColumn < 0)
            sEasyChatScreen->mainCursorColumn = sEasyChatScreenTemplates[sEasyChatScreen->templateId].numColumns - 1;
        if (sEasyChatScreen->mainCursorColumn >= sEasyChatScreenTemplates[sEasyChatScreen->templateId].numColumns)
            sEasyChatScreen->mainCursorColumn = 0;
        return EC_CMD_POSITION_PHRASE_CURSOR;
    }
}

static u16 HandleJoypad_SelectFooter(void)
{
    do
    {
        if (JOY_NEW(A_BUTTON))
        {
            switch (sEasyChatScreen->mainCursorColumn)
            {
            case 0:
                return DelAll_CreateYesNoMenu();
            case 1:
                return Cancel_CreateYesNoMenu();
            case 2:
                return Confirm_CreateYesNoMenu();
            }
        }

        if (JOY_NEW(B_BUTTON))
        {
            return Cancel_CreateYesNoMenu();
        }
        else if (JOY_NEW(START_BUTTON))
        {
            return Confirm_CreateYesNoMenu();
        }
        else if (JOY_NEW(DPAD_UP))
        {
            sEasyChatScreen->mainCursorRow--;
            break;
        }
        else if (JOY_NEW(DPAD_LEFT))
        {
            sEasyChatScreen->mainCursorColumn--;
            break;
        }
        else if (JOY_NEW(DPAD_DOWN))
        {
            sEasyChatScreen->mainCursorRow = 0;
            break;
        }
        else if (JOY_NEW(DPAD_RIGHT))
        {
            sEasyChatScreen->mainCursorColumn++;
            break;
        }

        return EC_CMD_NONE;
    } while (0);

    if (sEasyChatScreen->mainCursorRow == sEasyChatScreenTemplates[sEasyChatScreen->templateId].numRows)
    {
        if (sEasyChatScreen->mainCursorColumn < 0)
            sEasyChatScreen->mainCursorColumn = EC_NUM_MENU_OPTIONS - 1;
        if (sEasyChatScreen->mainCursorColumn >= EC_NUM_MENU_OPTIONS)
            sEasyChatScreen->mainCursorColumn = 0;
        return EC_CMD_POSITION_MENU_CURSOR;
    }
    else
    {
        if (sEasyChatScreen->mainCursorColumn >= sEasyChatScreenTemplates[sEasyChatScreen->templateId].numColumns)
            sEasyChatScreen->mainCursorColumn = sEasyChatScreenTemplates[sEasyChatScreen->templateId].numColumns - 1;
        sEasyChatScreen->state = EC_STATE_EDIT_PHRASE;
        return EC_CMD_POSITION_PHRASE_CURSOR;
    }
}

static u16 HandleJoypad_SelectGroup(void)
{
    if (JOY_NEW(B_BUTTON))
        return BackOutFromGroupToFieldSelect();

    if (JOY_NEW(A_BUTTON))
    {
        if (sEasyChatScreen->selectGroupCursorX != (s8)EC_BLUE_BOX_CURSOR_X)
        {
            return OpenSelectedGroup();
        }
        else
        {
            switch (sEasyChatScreen->selectGroupCursorY)
            {
            case 0:
                return ToggleGroupAlphaMode();
            case 1:
                return DeleteSelectedWord();
            case 2:
                return BackOutFromGroupToFieldSelect();
            }
        }
    }

    if (JOY_NEW(SELECT_BUTTON))
        return ToggleGroupAlphaMode();
    if (JOY_REPT(DPAD_UP))
        return SelectGroupCursorAction(EC_KEY_UP);
    if (JOY_REPT(DPAD_DOWN))
        return SelectGroupCursorAction(EC_KEY_DOWN);
    if (JOY_REPT(DPAD_LEFT))
        return SelectGroupCursorAction(EC_KEY_LEFT);
    if (JOY_REPT(DPAD_RIGHT))
        return SelectGroupCursorAction(EC_KEY_RIGHT);

    return EC_CMD_NONE;
}

static u16 HandleJoypad_SelectWord(void)
{
    if (JOY_NEW(B_BUTTON))
    {
        sEasyChatScreen->state = EC_STATE_CHOOSE_GROUP;
        return EC_CMD_RETURN_CATEGORY_WINDOW;
    }

    if (JOY_NEW(A_BUTTON))
        return PlaceSelectedWord();
    if (JOY_NEW(START_BUTTON))
        return SelectWordCursorAction(EC_KEY_PAGE_UP);
    if (JOY_NEW(SELECT_BUTTON))
        return SelectWordCursorAction(EC_KEY_PAGE_DOWN);

    if (JOY_REPT(DPAD_UP))
        return SelectWordCursorAction(EC_KEY_UP);
    if (JOY_REPT(DPAD_DOWN))
        return SelectWordCursorAction(EC_KEY_DOWN);
    if (JOY_REPT(DPAD_LEFT))
        return SelectWordCursorAction(EC_KEY_LEFT);
    if (JOY_REPT(DPAD_RIGHT))
        return SelectWordCursorAction(EC_KEY_RIGHT);

    return EC_CMD_NONE;
}

static u16 Cancel_HandleYesNoMenu(void)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case MENU_B_PRESSED:
    case 1:
        sEasyChatScreen->state = GetPreviousScreenState();
        return EC_CMD_RESUME_EDITING;
    case 0:
        gSpecialVar_Result = 0;
        return EC_CMD_EXIT;
    default:
        return EC_CMD_NONE;
    }
}

static u16 Confirm_HandleYesNoMenu(void)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case MENU_B_PRESSED:
    case 1:
        sEasyChatScreen->state = GetPreviousScreenState();
        return EC_CMD_RESUME_EDITING;
    case 0:
        gSpecialVar_Result = HasECMessageChanged();
        CommitECWords();
        return EC_CMD_EXIT;
    default:
        return EC_CMD_NONE;
    }
}

static u16 DelAll_HandleYesNoMenu(void)
{
    switch (Menu_ProcessInputNoWrapClearOnChoose())
    {
    case MENU_B_PRESSED:
    case 1:
        sEasyChatScreen->state = EC_STATE_MENU;
        return EC_CMD_RESUME_EDITING;
    case 0:
        DeleteAllECFields();
        sEasyChatScreen->state = EC_STATE_MENU;
        return EC_CMD_DELETE_WORD;
    default:
        return EC_CMD_NONE;
    }
}

static u16 Cancel_CreateYesNoMenu(void)
{
    sEasyChatScreen->stateBackup = sEasyChatScreen->state;
    sEasyChatScreen->state = EC_STATE_CONFIRM_QUIT;
    return EC_CMD_ASK_QUIT;
}

static u16 DelAll_CreateYesNoMenu(void)
{
    sEasyChatScreen->stateBackup = sEasyChatScreen->state;
    sEasyChatScreen->state = EC_STATE_CONFIRM_ERASE;
    return EC_CMD_ASK_ERASE;
}

static u16 Confirm_CreateYesNoMenu(void)
{
    sEasyChatScreen->stateBackup = sEasyChatScreen->state;
    if (IsEcWordBufferUninitialized())
    {
        sEasyChatScreen->state = EC_STATE_CONFIRM_QUIT;
        return EC_CMD_ASK_QUIT;
    }
    else
    {
        sEasyChatScreen->state = EC_STATE_CONFIRM_PHRASE;
        return EC_CMD_CONFIRM_PHRASE;
    }
}

static u16 GetPreviousScreenState(void)
{
    return sEasyChatScreen->stateBackup;
}

static u16 OpenSelectedGroup(void)
{
    u16 numDisplayedWords;

    if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS)
        GetUnlockedECWords(FALSE, GetSelectedGroupByIndex(GetSelectedGroupIndex()));
    else
        GetUnlockedECWords(TRUE, GetSelectedKanaIndex());

    numDisplayedWords = GetNumDisplayedWords();
    if (numDisplayedWords == 0)
        return EC_CMD_NONE;

    sEasyChatScreen->selectWordNumRows = ((numDisplayedWords - 1) / EC_WORD_COLUMNS);
    sEasyChatScreen->selectWordRowsAbove = 0;
    sEasyChatScreen->selectWordCursorX = 0;
    sEasyChatScreen->selectWordCursorY = 0;
    sEasyChatScreen->state = EC_STATE_CHOOSE_WORD;

    return EC_CMD_OPEN_WORD_WINDOW;
}

static u16 BackOutFromGroupToFieldSelect(void)
{
    sEasyChatScreen->state = EC_STATE_EDIT_PHRASE;
    return EC_CMD_CLOSE_CATEGORY_WINDOW;
}

static u16 ToggleGroupAlphaMode(void)
{
    sEasyChatScreen->selectGroupCursorX = 0;
    sEasyChatScreen->selectGroupCursorY = 0;
    sEasyChatScreen->selectGroupRowsAbove = 0;

    if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS)
        sEasyChatScreen->isAlphaMode = EC_MODE_ALPHABET;
    else
        sEasyChatScreen->isAlphaMode = EC_MODE_GROUPS;

    return EC_CMD_CHANGE_CATEGORY_MODE;
}

static u16 DeleteSelectedWord(void)
{
    SetEasyChatWordToField(0xFFFF);
    return EC_CMD_REDRAW_PHRASE;
}

static u16 PlaceSelectedWord(void)
{
    SetEasyChatWordToField(GetDisplayedWordByIndex(GetSelectWordCursorPos()));
    sEasyChatScreen->state = EC_STATE_EDIT_PHRASE;
    return EC_CMD_CLOSE_WORD_WINDOW;
}

static void CommitECWords(void)
{
    u16 i;
    for (i = 0; i < sEasyChatScreen->numWords; i++)
        sEasyChatScreen->words[i] = sEasyChatScreen->ecWordBuffer[i];
}

static void DeleteAllECFields(void)
{
    u16 i;
    for (i = 0; i < sEasyChatScreen->numWords; i++)
        sEasyChatScreen->ecWordBuffer[i] = 0xFFFF;
}

static void SetEasyChatWordToField(u16 easyChatWord)
{
    u16 index = GetSelectedFieldIndex();
    sEasyChatScreen->ecWordBuffer[index] = easyChatWord;
}

static bool8 HasECMessageChanged(void)
{
    u16 i;
    for (i = 0; i < sEasyChatScreen->numWords; i++)
    {
        if (sEasyChatScreen->ecWordBuffer[i] != sEasyChatScreen->words[i])
            return TRUE;
    }
    return FALSE;
}

static u16 SelectGroupCursorAction(EasyChatKeyCommand key)
{
    if (sEasyChatScreen->selectGroupCursorX != (s8)EC_BLUE_BOX_CURSOR_X)
    {
        if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS)
            return UpdateSelectGroupCursorPos_OutsideBlueBox_GroupMode(key);
        else
            return UpdateSelectGroupCursorPos_OutsideBlueBox_AlphaMode(key);
    }
    else
    {
        return UpdateSelectGroupCursorPos_InsideBlueBox(key);
    }
}

static u16 UpdateSelectGroupCursorPos_OutsideBlueBox_GroupMode(EasyChatKeyCommand key)
{
    switch (key)
    {
    case EC_KEY_UP:
        if (sEasyChatScreen->selectGroupCursorY != -sEasyChatScreen->selectGroupRowsAbove)
        {
            if (sEasyChatScreen->selectGroupCursorY)
            {
                sEasyChatScreen->selectGroupCursorY--;
                return EC_CMD_POSITION_GROUP_CURSOR;
            }
            else
            {
                sEasyChatScreen->selectGroupRowsAbove--;
                return EC_CMD_SCROLL_LINE_UP;
            }
        }
        break;

    case EC_KEY_DOWN:
        if ((sEasyChatScreen->selectGroupCursorY + sEasyChatScreen->selectGroupRowsAbove) < (sEasyChatScreen->selectGroupNumRows - 1))
        {
            u16 cursorAction;
            if (sEasyChatScreen->selectGroupCursorY < (EC_VISIBLE_GROUP_ROWS - 1))
            {
                sEasyChatScreen->selectGroupCursorY++;
                cursorAction = EC_CMD_POSITION_GROUP_CURSOR;
            }
            else
            {
                sEasyChatScreen->selectGroupRowsAbove++;
                cursorAction = EC_CMD_SCROLL_LINE_DOWN;
            }
            MoveGroupCursorXToMaxCol();
            return cursorAction;
        }
        break;

    case EC_KEY_LEFT:
        if (sEasyChatScreen->selectGroupCursorX)
            sEasyChatScreen->selectGroupCursorX--;
        else
            GroupCursorMoveToBlueBox();
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_RIGHT:
        if (sEasyChatScreen->selectGroupCursorX < (EC_GROUP_COLUMNS - 1))
        {
            sEasyChatScreen->selectGroupCursorX++;
            if (GroupSelectCursorXPosTooFarRight())
                GroupCursorMoveToBlueBox();
        }
        else
        {
            GroupCursorMoveToBlueBox();
        }
        return EC_CMD_POSITION_GROUP_CURSOR;
    default:
        break;
    }
    return EC_CMD_NONE;
}

static u16 UpdateSelectGroupCursorPos_OutsideBlueBox_AlphaMode(EasyChatKeyCommand key)
{
    switch (key)
    {
    case EC_KEY_UP:
        if (sEasyChatScreen->selectGroupCursorY > 0)
            sEasyChatScreen->selectGroupCursorY--;
        else
            sEasyChatScreen->selectGroupCursorY = (EC_KANA_ROWS - 1);
        MoveGroupCursorXToMaxCol();
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_DOWN:
        if (sEasyChatScreen->selectGroupCursorY < (EC_KANA_ROWS - 1))
            sEasyChatScreen->selectGroupCursorY++;
        else
            sEasyChatScreen->selectGroupCursorY = 0;
        MoveGroupCursorXToMaxCol();
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_RIGHT:
        sEasyChatScreen->selectGroupCursorX++;
        if (GroupSelectCursorXPosTooFarRight())
            GroupCursorMoveToBlueBox();
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_LEFT:
        sEasyChatScreen->selectGroupCursorX--;
        if (sEasyChatScreen->selectGroupCursorX < 0)
            GroupCursorMoveToBlueBox();
        return EC_CMD_POSITION_GROUP_CURSOR;
    default:
        break;
    }
    return EC_CMD_NONE;
}

static u16 UpdateSelectGroupCursorPos_InsideBlueBox(EasyChatKeyCommand key)
{
    switch (key)
    {
    case EC_KEY_UP:
        if (sEasyChatScreen->selectGroupCursorY)
            sEasyChatScreen->selectGroupCursorY--;
        else
            sEasyChatScreen->selectGroupCursorY = EC_NUM_MENU_OPTIONS - 1;
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_DOWN:
        if (sEasyChatScreen->selectGroupCursorY < (EC_NUM_MENU_OPTIONS - 1))
            sEasyChatScreen->selectGroupCursorY++;
        else
            sEasyChatScreen->selectGroupCursorY = 0;
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_LEFT:
        sEasyChatScreen->selectGroupCursorY++;
        GroupCursorWrapAroundLeft();
        return EC_CMD_POSITION_GROUP_CURSOR;

    case EC_KEY_RIGHT:
        sEasyChatScreen->selectGroupCursorX = 0;
        sEasyChatScreen->selectGroupCursorY++;
        return EC_CMD_POSITION_GROUP_CURSOR;
    default:
        break;
    }
    return EC_CMD_NONE;
}

static void GroupCursorMoveToBlueBox(void)
{
    sEasyChatScreen->selectGroupCursorX = (s8)EC_BLUE_BOX_CURSOR_X;
    if (sEasyChatScreen->selectGroupCursorY != 0)
        sEasyChatScreen->selectGroupCursorY--;
}

static void GroupCursorWrapAroundLeft(void)
{
    if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS)
    {
        sEasyChatScreen->selectGroupCursorX = EC_GROUP_COLUMNS - 1;
        MoveGroupCursorXToMaxCol();
    }
    else
    {
        sEasyChatScreen->selectGroupCursorX = GetMaxGroupCursorXinAlphaMode(sEasyChatScreen->selectGroupCursorY);
    }
}

static u16 SelectWordCursorAction(EasyChatKeyCommand key)
{
    u16 result;

    switch (key)
    {
    case EC_KEY_UP:
        if (sEasyChatScreen->selectWordCursorY + sEasyChatScreen->selectWordRowsAbove > 0)
        {
            if (sEasyChatScreen->selectWordCursorY > 0)
            {
                sEasyChatScreen->selectWordCursorY--;
                result = EC_CMD_MOVE_WORD_CURSOR;
            }
            else
            {
                sEasyChatScreen->selectWordRowsAbove--;
                result = EC_CMD_SCROLL_WORDS_UP;
            }
            MoveWordCursorXToMaxCol();
            return result;
        }
        break;

    case EC_KEY_DOWN:
        if (sEasyChatScreen->selectWordCursorY + sEasyChatScreen->selectWordRowsAbove < sEasyChatScreen->selectWordNumRows)
        {
            if (sEasyChatScreen->selectWordCursorY < (EC_VISIBLE_WORD_ROWS - 1))
            {
                sEasyChatScreen->selectWordCursorY++;
                result = EC_CMD_MOVE_WORD_CURSOR;
            }
            else
            {
                sEasyChatScreen->selectWordRowsAbove++;
                result = EC_CMD_SCROLL_WORDS_DOWN;
            }
            MoveWordCursorXToMaxCol();
            return result;
        }
        break;

    case EC_KEY_LEFT:
        if (sEasyChatScreen->selectWordCursorX > 0)
            sEasyChatScreen->selectWordCursorX--;
        else
            sEasyChatScreen->selectWordCursorX = EC_WORD_COLUMNS - 1;
        MoveWordCursorXToMaxCol();
        return EC_CMD_MOVE_WORD_CURSOR;

    case EC_KEY_RIGHT:
        if (sEasyChatScreen->selectWordCursorX < (EC_WORD_COLUMNS - 1))
        {
            sEasyChatScreen->selectWordCursorX++;
            if (WordSelectCursorXPosTooFarRight())
                sEasyChatScreen->selectWordCursorX = 0;
        }
        else
        {
            sEasyChatScreen->selectWordCursorX = 0;
        }
        return EC_CMD_MOVE_WORD_CURSOR;

    case EC_KEY_PAGE_UP:
        if (sEasyChatScreen->selectWordRowsAbove)
        {
            if (sEasyChatScreen->selectWordRowsAbove >= EC_VISIBLE_WORD_ROWS)
                sEasyChatScreen->selectWordRowsAbove -= EC_VISIBLE_WORD_ROWS;
            else
                sEasyChatScreen->selectWordRowsAbove = 0;
            return EC_CMD_PAGE_WORDS_UP;
        }
        break;

    case EC_KEY_PAGE_DOWN:
        if (sEasyChatScreen->selectWordRowsAbove <= (sEasyChatScreen->selectWordNumRows - EC_VISIBLE_WORD_ROWS))
        {
            sEasyChatScreen->selectWordRowsAbove += EC_VISIBLE_WORD_ROWS;
            if (sEasyChatScreen->selectWordRowsAbove > (sEasyChatScreen->selectWordNumRows - EC_VISIBLE_WORD_ROWS + 1))
                sEasyChatScreen->selectWordRowsAbove = (sEasyChatScreen->selectWordNumRows - EC_VISIBLE_WORD_ROWS + 1);
            MoveWordCursorXToMaxCol();
            return EC_CMD_PAGE_WORDS_DOWN;
        }
        break;
    default:
        break;
    }

    return EC_CMD_NONE;
}

static u16 GetSelectedFieldIndex(void)
{
    return (sEasyChatScreen->mainCursorRow * sEasyChatScreen->numColumns) + sEasyChatScreen->mainCursorColumn;
}

static u16 GetSelectedGroupIndex(void)
{
    return (sEasyChatScreen->selectGroupCursorY + sEasyChatScreen->selectGroupRowsAbove) * EC_GROUP_COLUMNS + sEasyChatScreen->selectGroupCursorX;
}

static u16 GetSelectedKanaIndex(void)
{
    if (sEasyChatScreen->selectGroupCursorX < 5)
    {
        return 1 + sEasyChatScreen->selectGroupCursorY * 5 + sEasyChatScreen->selectGroupCursorX;
    }
    else if (sEasyChatScreen->selectGroupCursorX < 10)
    {
        if (sEasyChatScreen->selectGroupCursorY < 3)
            return 21 + (sEasyChatScreen->selectGroupCursorY * 5) + sEasyChatScreen->selectGroupCursorX - 5;
        else
            return 39 + (sEasyChatScreen->selectGroupCursorX - 5);
    }
    else if (sEasyChatScreen->selectGroupCursorX < 13)
    {
        if (sEasyChatScreen->selectGroupCursorY == 0)
            return 36 + sEasyChatScreen->selectGroupCursorX - 10;
        else
            return 0;
    }
    else
    {
        return 44;
    }
}

static u16 GetSelectWordCursorPos(void)
{
    return (sEasyChatScreen->selectWordCursorY + sEasyChatScreen->selectWordRowsAbove) * EC_WORD_COLUMNS + sEasyChatScreen->selectWordCursorX;
}

static u8 GetMaxGroupCursorXinAlphaMode(u8 cursorY)
{
    switch (cursorY)
    {
    case 0:
        return 13;
    case 1:
        return 10;
    default:
        return 9;
    }
}

static void MoveGroupCursorXToMaxCol(void)
{
    while (GroupSelectCursorXPosTooFarRight())
    {
        if (sEasyChatScreen->selectGroupCursorX)
            sEasyChatScreen->selectGroupCursorX--;
        else
            break;
    }
}

static void MoveWordCursorXToMaxCol(void)
{
    while (WordSelectCursorXPosTooFarRight())
    {
        if (sEasyChatScreen->selectWordCursorX)
            sEasyChatScreen->selectWordCursorX--;
        else
            break;
    }
}

static bool8 GroupSelectCursorXPosTooFarRight(void)
{
    if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS)
        return GetSelectedGroupIndex() >= GetNumDisplayableGroups();
    else
        return sEasyChatScreen->selectGroupCursorX > GetMaxGroupCursorXinAlphaMode(sEasyChatScreen->selectGroupCursorY);
}

static bool8 WordSelectCursorXPosTooFarRight(void)
{
    return GetSelectWordCursorPos() >= GetNumDisplayedWords();
}

u8 GetEasyChatScreenFrameId(void)
{
    return sEasyChatScreenTemplates[sEasyChatScreen->templateId].frameId;
}

const u8 *GetTitleText(void)
{
    return sEasyChatScreenTemplates[sEasyChatScreen->templateId].titleText;
}

const u16 *GetEasyChatWordBuffer(void)
{
    return sEasyChatScreen->ecWordBuffer;
}

u8 GetNumRows(void)
{
    return sEasyChatScreen->numRows;
}

u8 GetNumColumns(void)
{
    return sEasyChatScreen->numColumns;
}

u8 GetMainCursorColumn(void)
{
    return sEasyChatScreen->mainCursorColumn;
}

u8 GetMainCursorRow(void)
{
    return sEasyChatScreen->mainCursorRow;
}

void GetEasyChatInstructionsText(const u8 **str1, const u8 **str2)
{
    *str1 = sEasyChatScreenTemplates[sEasyChatScreen->templateId].instructionsText1;
    *str2 = sEasyChatScreenTemplates[sEasyChatScreen->templateId].instructionsText2;
}

void GetEasyChatConfirmText(const u8 **str1, const u8 **str2)
{
    *str1 = sEasyChatScreenTemplates[sEasyChatScreen->templateId].confirmText1;
    *str2 = sEasyChatScreenTemplates[sEasyChatScreen->templateId].confirmText2;
}

void GetEasyChatConfirmCancelText(const u8 **str1, const u8 **str2)
{
    switch (sEasyChatScreen->type)
    {
    case EASY_CHAT_TYPE_MAIL:
        *str1 = gText_StopGivingPkmnMail;
        *str2 = NULL;
        break;
    default:
        *str1 = gText_QuitEditing;
        *str2 = NULL;
        break;
    }
}

void GetEasyChatConfirmDeletionText(const u8 **str1, const u8 **str2)
{
    *str1 = gText_EditingWords;
    *str2 = gText_BeDeletedThatOkay;
}

void GetECSelectGroupCursorCoords(s8 *Xp, s8 *Yp)
{
    *Xp = sEasyChatScreen->selectGroupCursorX;
    *Yp = sEasyChatScreen->selectGroupCursorY;
}

bool8 IsEasyChatAlphaMode(void)
{
    return sEasyChatScreen->isAlphaMode;
}

u8 GetECSelectGroupRowsAbove(void)
{
    return sEasyChatScreen->selectGroupRowsAbove;
}

void GetECSelectWordCursorCoords(s8 *Xp, s8 *Yp)
{
    *Xp = sEasyChatScreen->selectWordCursorX;
    *Yp = sEasyChatScreen->selectWordCursorY;
}

u8 GetECSelectWordRowsAbove(void)
{
    return sEasyChatScreen->selectWordRowsAbove;
}

u8 GetECSelectWordNumRows(void)
{
    return sEasyChatScreen->selectWordNumRows;
}

u8 UnusedDummy(void)
{
    return 0;
}

bool32 ShouldDrawECUpArrow(void)
{
    switch (sEasyChatScreen->state)
    {
    case EC_STATE_CHOOSE_GROUP:
        if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS && sEasyChatScreen->selectGroupRowsAbove != 0)
            return TRUE;
        break;
    case EC_STATE_CHOOSE_WORD:
        if (sEasyChatScreen->selectWordRowsAbove != 0)
            return TRUE;
        break;
    }
    return FALSE;
}

bool32 ShouldDrawECDownArrow(void)
{
    switch (sEasyChatScreen->state)
    {
    case EC_STATE_CHOOSE_GROUP:
        if (sEasyChatScreen->isAlphaMode == EC_MODE_GROUPS && (sEasyChatScreen->selectGroupRowsAbove + 4) <= (sEasyChatScreen->selectGroupNumRows - 1))
            return TRUE;
        break;
    case EC_STATE_CHOOSE_WORD:
        if ((sEasyChatScreen->selectWordRowsAbove + 4) <= sEasyChatScreen->selectWordNumRows)
            return TRUE;
        break;
    }
    return FALSE;
}

static bool8 IsPhraseDifferentThanPlayerInput(const u16 *phrase, u8 phraseLength)
{
    u8 i;
    for (i = 0; i < phraseLength; i++)
    {
        if (phrase[i] != sEasyChatScreen->ecWordBuffer[i])
            return TRUE;
    }
    return FALSE;
}

static u8 GetEasyChatScreenTemplateId(u8 type)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sEasyChatScreenTemplates); i++)
    {
        if (sEasyChatScreenTemplates[i].type == type)
            return i;
    }
    return 0;
}

static bool32 IsEcWordBufferUninitialized(void)
{
    int i;
    for (i = 0; i < sEasyChatScreen->numWords; i++)
    {
        if (sEasyChatScreen->ecWordBuffer[i] != 0xFFFF)
            return FALSE;
    }
    return TRUE;
}

