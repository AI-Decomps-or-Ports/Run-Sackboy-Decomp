#include "Leaderboard.h"

/** Asks Facebook for the friends' scores. */
void Leaderboard::setupLeaderboard() {
    if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true)
        Resource::FacebookUpdateLeaderboard();
}

void Leaderboard::postFacebookScore(u32 score) { Resource::FacebookSendScore(score); }
void Leaderboard::postOnlineScore(u32 score) {}

u32 Leaderboard::getPictureID(int index) {
    if (index < entryCount)
        return entries[index].pictureId;
    return 0;
}

u32 Leaderboard::getScore(int index) {
    if (index < entryCount)
        return entries[index].score;
    return 0;
}

int Leaderboard::getMyPosition() { return myPosition; }
int Leaderboard::getNumEntries() { return entryCount; }

int Leaderboard::getEntryType(int index) {
    if (index < entryCount)
        return entries[index].type;
    return 0;
}

/** ORIGINAL BEHAVIOR: only knows one character to beat, the fifth (100,000 points). */
int Leaderboard::getScoreToBeatCharacter(int index) {
    if (index == 0)
        return characters[4].score;
    return -1;
}

bool Leaderboard::getLeaderboardUpdating() { return false; }
bool Leaderboard::hasAvatar(int index) { return Resource::HasAvatar(entries[index].avatar); }
bool Leaderboard::getHasData() { return hasData; }

/** Asks Facebook for the friends' scores. */
void LeaderboardMain::setupLeaderboard() {
    if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true)
        Resource::FacebookUpdateLeaderboard();
}

void LeaderboardMain::postFacebookScore(u32 score) { Resource::FacebookSendScore(score); }
void LeaderboardMain::postOnlineScore(u32 score) {}

u32 LeaderboardMain::getPictureID(int index) {
    if (index < mainEntryCount)
        return mainEntries[index].pictureId;
    return 0;
}

u32 LeaderboardMain::getScore(int index) {
    if (index < mainEntryCount)
        return mainEntries[index].score;
    return 0;
}

int LeaderboardMain::getMyPosition() { return mainMyPosition; }
int LeaderboardMain::getNumEntries() { return mainEntryCount; }

int LeaderboardMain::getEntryType(int index) {
    if (index < mainEntryCount)
        return mainEntries[index].type;
    return 0;
}

/** ORIGINAL BEHAVIOR: only knows one character to beat, the fifth (100,000 points). */
int LeaderboardMain::getScoreToBeatCharacter(int index) {
    if (index == 0)
        return mainCharacters[4].score;
    return -1;
}

bool LeaderboardMain::getLeaderboardUpdating() { return status == 0; }
bool LeaderboardMain::hasAvatar(int index) { return Resource::HasAvatar(mainEntries[index].avatar); }
bool LeaderboardMain::getHasData() { return mainHasData; }

LeaderboardManager::~LeaderboardManager() {}
void LeaderboardManager::updateLeaderboards() { boards->checkLeaderboardStatus(); }

u32 LeaderboardManager::getLeaderboardScore(int board, int index) { return boards[board].getScore(index); }
const char* LeaderboardManager::getLeaderboardName(int board, int index) { return boards[board].getName(index); }
Texture* LeaderboardManager::getLeaderboardAvatar(int board, int index) { return boards[board].getPicture(index); }
u32 LeaderboardManager::getLeaderboardAvatarID(int board, int index) { return boards[board].getPictureID(index); }
int LeaderboardManager::getLeaderboardEntryType(int board, int index) { return boards[board].getEntryType(index); }
int LeaderboardManager::getLeaderboardNumEntries(int board) { return boards[board].getNumEntries(); }
int LeaderboardManager::getMyLeaderboardPositon(int board) { return boards[board].getMyPosition(); }
void LeaderboardManager::postLeaderboardScore(int board, int score) { boards[board].postScore(score); }
int LeaderboardManager::getBeatCharacter(int board, int index) { return boards[board].getBeatCharacter(index); }
int LeaderboardManager::getScoreToBeatCharacter(int board, int index) { return boards[board].getScoreToBeatCharacter(index); }
bool LeaderboardManager::getLeaderboardUpdating(int board) { return boards[board].getLeaderboardUpdating(); }
bool LeaderboardManager::hasAvatar(int board, int index) { return boards[board].hasAvatar(index); }
