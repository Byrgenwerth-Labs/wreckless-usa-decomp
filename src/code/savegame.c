// savegame.c -- the saved game on the memory card: checks the card, loads, saves and formats, and answers
// with the number of the message to show (SAVEGAME_..., the places in SAVEGAME_MemoryCardMessages)

#include "common.h"

Wreckless_SaveGameStruct Wreckless_SaveGame;
unsigned char Wreckless_MemoryCardSlotState[15];
char SAVEGAME_ExtraMsg[SAVEGAME_MAX_EXTRA_MSG][6];
char SAVEGAME_MemoryCardMessages[SAVEGAME_MAX_MESSAGES][250];

/*
================
SAVEGAME_Init

Starts nu2's memory card library for this game and copies its messages, and yes and no in small and capital
letters, out of the language's texts.

unicodename is a list of bytes because the original copies all 68 of them; a text would copy only its own 19
and clear the rest.
================
*/
void SAVEGAME_Init(void)
{
    // the title in the memory card browser: full-width letters in Shift-JIS, two bytes each
    char unicodename[68] = {
        0x82, 0x76,    // W
        0x82, 0x71,    // R
        0x82, 0x64,    // E
        0x82, 0x62,    // C
        0x82, 0x6A,    // K
        0x82, 0x6B,    // L
        0x82, 0x64,    // E
        0x82, 0x72,    // S
        0x82, 0x72,    // S
    };

    saveloadInit("BASLUS-20431", "icon.ico", unicodename, 9);

    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_PREVIOUS_SAVEGAME], text_ptrs[TEXT_SAVEGAME_PREVIOUS_SAVEGAME].ptr);

    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_CHECKING_MEMORY_CARD],
            text_ptrs[TEXT_SAVEGAME_CHECKING_MEMORY_CARD].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_DO_YOU_WANT_TO_SAVE_GAME], text_ptrs[TEXT_SAVEGAME_SAVEYN].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_DO_YOU_WANT_TO_LOAD_GAME], text_ptrs[TEXT_SAVEGAME_LOADYN].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_STATUS_OK],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_STATUS_OK].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT],
            text_ptrs[TEXT_SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_NO_MEMORY_CARD_PRESENT],
            text_ptrs[TEXT_SAVEGAME_NO_MEMORY_CARD_PRESENT].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD],
            text_ptrs[TEXT_SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD_FOR_LOADING],
            text_ptrs[TEXT_SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD_FOR_LOADING].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_IS_UNFORMATTED],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_IS_UNFORMATTED].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_NO_DATA], text_ptrs[TEXT_SAVEGAME_NO_DATA].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_SAVE_IS_CORRUPT], text_ptrs[TEXT_SAVEGAME_SAVE_IS_CORRUPT].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_LOAD],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_LOAD].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_SAVE],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_SAVE].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_OPERATION_SUCCESS],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_OPERATION_SUCCESS].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_LOAD_SUCCESS],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_LOAD_SUCCESS].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_SAVE_SUCCESS],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_SAVE_SUCCESS].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_FORMAT_SUCCESS],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_FORMAT_SUCCESS].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_LOADING], text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_LOADING].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_SAVING], text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_SAVING].ptr);
    strcpy(SAVEGAME_MemoryCardMessages[SAVEGAME_MEMORY_CARD_FORMATTING],
            text_ptrs[TEXT_SAVEGAME_MEMORY_CARD_FORMATTING].ptr);

    strcpy(SAVEGAME_ExtraMsg[SAVEGAME_yes], text_ptrs[TEXT_PM_YES].ptr);
    strcpy(SAVEGAME_ExtraMsg[SAVEGAME_YES], text_ptrs[TEXT_PM_YES].ptr);
    strcpy(SAVEGAME_ExtraMsg[SAVEGAME_no], text_ptrs[TEXT_PM_NO].ptr);
    strcpy(SAVEGAME_ExtraMsg[SAVEGAME_NO], text_ptrs[TEXT_PM_NO].ptr);
    pause_caps(SAVEGAME_ExtraMsg[SAVEGAME_YES]);
    pause_caps(SAVEGAME_ExtraMsg[SAVEGAME_NO]);
}

/*
================
SAVEGAME_CheckMemoryCardStatus

Checks the card and loads the saved game into Wreckless_SaveGame if there is one. Returns
SAVEGAME_MEMORY_CARD_STATUS_OK, or the message that says what is wrong; during the start of the game some of
them are other messages. The game's own data stay as they are.
================
*/
int SAVEGAME_CheckMemoryCardStatus(void)
{
    int status;

    if (!saveloadCheckCardPresent()) {
        if (SS_game_state == FE_MEMORY_CARD_CHECK || SS_game_state == FE_AFTER_MEMORY_CARD_CHECK) {
            return SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT;
        } else {
            return SAVEGAME_NO_MEMORY_CARD_PRESENT;
        }
    }
    if (!saveloadCheckCardType()) {
        if (SS_game_state == FE_MEMORY_CARD_CHECK || SS_game_state == FE_AFTER_MEMORY_CARD_CHECK) {
            return SAVEGAME_NO_MEMORY_CARD_PRESENT_ON_BOOT;
        } else {
            return SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD;
        }
    }
    if (!saveloadCheckCardFormatted()) {
        return SAVEGAME_NO_DATA;
    }
    status = saveloadCheckSlotsUsed();
    if (status == 0) {
        strcpy(Wreckless_MemoryCardSlotState, "NO DATA");
        // guess: 187 kilobytes, for the saved game (128) and its icon
        if (!saveloadCheckCardFreeSpace(187)) {
            if (SS_game_state == FE_MEMORY_CARD_CHECK || SS_game_state == FE_AFTER_MEMORY_CARD_CHECK) {
                return SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE_ON_BOOT;
            } else {
                return SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE;
            }
        } else {
            return SAVEGAME_NO_DATA;
        }
    } else if (status > 0) {
        if (!saveloadLoadSlot(0, &Wreckless_SaveGame, sizeof(Wreckless_SaveGame))) {
            return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_LOAD;
        }
        if (Wreckless_SaveGame.saved_game != 0x1001001001001001L) {
            strcpy(Wreckless_MemoryCardSlotState, "NO DATA");
            return SAVEGAME_SAVE_IS_CORRUPT;
        } else {
            strcpy(Wreckless_MemoryCardSlotState, Wreckless_SaveGame.SaveGameData);
            return SAVEGAME_MEMORY_CARD_STATUS_OK;
        }
    }
    return SAVEGAME_MEMORY_CARD_STATUS_OK;
}

/*
================
SAVEGAME_PreMenuSaveGame

Checks whether the card can take a saved game. Returns SAVEGAME_MEMORY_CARD_STATUS_OK,
SAVEGAME_PREVIOUS_SAVEGAME if there is already one, or what is wrong with the card.
================
*/
int SAVEGAME_PreMenuSaveGame(void)
{
    int status;

    if (!saveloadCheckCardPresent()) {
        return SAVEGAME_NO_MEMORY_CARD_PRESENT;
    }
    if (!saveloadCheckCardType()) {
        return SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD;
    }
    if (!saveloadCheckCardFormatted()) {
        return SAVEGAME_MEMORY_CARD_IS_UNFORMATTED;
    }
    status = saveloadCheckSlotsUsed();
    if (status == 0) {
        if (!saveloadCheckCardFreeSpace(187)) {
            return SAVEGAME_MEMORY_CARD_HAS_INSUFFICIENT_SPACE;
        } else {
            return SAVEGAME_MEMORY_CARD_STATUS_OK;
        }
    } else if (status > 0) {
        return SAVEGAME_PREVIOUS_SAVEGAME;
    }
    return SAVEGAME_MEMORY_CARD_STATUS_OK;
}

/*
================
SAVEGAME_MenuSaveGame

Writes Wreckless_SaveGame to the card, over a game that is there. Returns whether that worked, as a message.
================
*/
int SAVEGAME_MenuSaveGame(void)
{
    if (!saveloadSaveSlot(0, &Wreckless_SaveGame, sizeof(Wreckless_SaveGame))) {
        return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_SAVE;
    }
    return SAVEGAME_MEMORY_CARD_SAVE_SUCCESS;
}

/*
================
SAVE_TEST

Reads the first word of the saved game, its Frame_Count, and returns it. -1 when that fails. With it the menu
finds out whether the card was changed.
================
*/
int SAVE_TEST(void)
{
    int x;

    if (!saveloadLoadSlot(0, &x, sizeof(x))) {
        return -1;
    }
    return x;
}

/*
================
SAVEGAME_PreMenuLoadGame

Checks whether the card has a saved game. Returns SAVEGAME_MEMORY_CARD_STATUS_OK if it has one, or what is
wrong.
================
*/
int SAVEGAME_PreMenuLoadGame(void)
{
    int status;

    if (!saveloadCheckCardPresent()) {
        return SAVEGAME_NO_MEMORY_CARD_PRESENT;
    }
    if (!saveloadCheckCardType()) {
        return SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD_FOR_LOADING;
    }
    if (!saveloadCheckCardFormatted()) {
        return SAVEGAME_NO_DATA;
    }
    status = saveloadCheckSlotsUsed();
    if (status == 0) {
        strcpy(Wreckless_MemoryCardSlotState, "NO DATA");
        return SAVEGAME_NO_DATA;
    }
    return SAVEGAME_MEMORY_CARD_STATUS_OK;
}

/*
================
SAVEGAME_MenuLoadGame

Loads the saved game into Wreckless_SaveGame and checks its mark. Returns SAVEGAME_MEMORY_CARD_LOAD_SUCCESS or
an error; the caller copies the data to their places.
================
*/
int SAVEGAME_MenuLoadGame(void)
{
    int status;

    status = saveloadCheckSlotsUsed();
    if (status > 0) {
        Wreckless_SaveGame.saved_game = 0;
        if (!saveloadLoadSlot(0, &Wreckless_SaveGame, sizeof(Wreckless_SaveGame))) {
            return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_LOAD;
        }
        if (Wreckless_SaveGame.saved_game != 0x1001001001001001L) {
            strcpy(Wreckless_MemoryCardSlotState, "NO DATA");
            return SAVEGAME_SAVE_IS_CORRUPT;
        }
        return SAVEGAME_MEMORY_CARD_LOAD_SUCCESS;
    }
    return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_LOAD;
}

/*
================
SAVEGAME_MenuFormatCard

Formats a card that isn't formatted yet. For one that is, it returns the message that formatting failed.
================
*/
int SAVEGAME_MenuFormatCard(void)
{
    if (!saveloadCheckCardPresent()) {
        return SAVEGAME_NO_MEMORY_CARD_PRESENT;
    }
    if (!saveloadCheckCardType()) {
        return SAVEGAME_INCORRECT_TYPE_OF_MEMORY_CARD;
    }
    if (saveloadCheckCardFormatted()) {
        return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT;
    }
    if (!saveloadFormatCard()) {
        return SAVEGAME_MEMORY_CARD_GENERIC_ERROR_FAILED_TO_FORMAT;
    }
    return SAVEGAME_MEMORY_CARD_FORMAT_SUCCESS;
}
