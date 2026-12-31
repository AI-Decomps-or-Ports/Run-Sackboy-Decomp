#include "Leaderboard.h"

#include <string.h>

#include "PlayerState.h"

const char* GetLoc(int stringId, int locale);
namespace AppMain { PlayerState* GetPlayerState(); }

LeaderboardMain::LeaderboardMain() {
    mainCharacters = new LeaderboardEntry[8];
    mainFriends = new LeaderboardEntry[50];
    mainEntries = new LeaderboardEntry[109];
    for (int i = 0; i < 109; i++)
        mainEntries[i].name = new char[128];
    LeaderboardMain::resetLeaderboard();
    for (int i = 0; i < 50; i++) {
        mainFriends[i].name = new char[128];
        mainFriends[i].score = 0;
        mainFriends[i].picture = 0;
        mainFriends[i].isMe = false;
        mainFriends[i].avatar = 0;
        mainFriends[i].type = 1;
    }
    for (int i = 0; i < 8; i++) {
        mainCharacters[i].name = new char[32];
        mainCharacters[i].score = 0;
        mainCharacters[i].picture = 0;
        mainCharacters[i].isMe = false;
        mainCharacters[i].avatar = 0;
        mainCharacters[i].type = 0;
    }
    strcpy(mainCharacters[0].name, GetLoc(0x27f, Resource::GetLocale()));
    mainCharacters[0].score = 2500000;
    mainCharacters[0].pictureId = 393;
    strcpy(mainCharacters[1].name, GetLoc(0x280, Resource::GetLocale()));
    mainCharacters[1].score = 1250000;
    mainCharacters[1].pictureId = 394;
    strcpy(mainCharacters[2].name, GetLoc(0x281, Resource::GetLocale()));
    mainCharacters[2].score = 625000;
    mainCharacters[2].pictureId = 395;
    strcpy(mainCharacters[3].name, GetLoc(0x282, Resource::GetLocale()));
    mainCharacters[3].score = 300000;
    mainCharacters[3].pictureId = 396;
    strcpy(mainCharacters[4].name, GetLoc(0x283, Resource::GetLocale()));
    mainCharacters[4].score = 100000;
    mainCharacters[4].pictureId = 397;
    strcpy(mainCharacters[5].name, GetLoc(0x284, Resource::GetLocale()));
    mainCharacters[5].score = 50000;
    mainCharacters[5].pictureId = 398;
    strcpy(mainCharacters[6].name, GetLoc(0x285, Resource::GetLocale()));
    mainCharacters[6].score = 25000;
    mainCharacters[6].pictureId = 399;
    strcpy(mainCharacters[7].name, GetLoc(0x286, Resource::GetLocale()));
    mainCharacters[7].score = 10000;
    mainCharacters[7].pictureId = 400;
    mainUpdating = false;
    mainHasData = false;
    unknown69 = true;
    mainWaitingForFacebook = true;
    mainMyPosition = -1;
    mainMyScore = 0;
    mainEntryCount = 0;
    mainOnlineCount = 0;
    mainFriendCount = 0;
    mainFacebookRequested = Resource::IsInternetAvailable();
    mainNeedsSort = true;
    status = 4;
    updateOnlineLeaderboard();
    sortLeaderboard();
}

LeaderboardMain::~LeaderboardMain() {
    if (mainEntries) {
        delete[] mainEntries;
        mainEntries = 0;
    }
}

void LeaderboardMain::postScore(u32 score) {
    mainPostedScore = score;
    if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true) {
        postFacebookScore(score);
        mainWaitingForFacebook = true;
    }
    updateOnlineLeaderboard();
    sortLeaderboard();
}

/** ORIGINAL BEHAVIOR: new names are made each time and the old ones are lost, 14 KB for every sort. */
void LeaderboardMain::resetLeaderboard() {
    for (int i = 0; i < 109; i++) {
        mainEntries[i].name = new char[128];
        mainEntries[i].picture = 0;
        mainEntries[i].pictureId = 0;
        mainEntries[i].score = 0;
        mainEntries[i].isMe = false;
        mainEntries[i].avatar = 0;
        mainEntries[i].type = 0;
    }
}

void LeaderboardMain::removeFacebookLeaderboards() {
    for (int i = 0; i < 50; i++) {
        mainFriends[i].name[0] = 0;
        mainFriends[i].score = 0;
        mainFriends[i].picture = 0;
        mainFriends[i].pictureId = 0;
        mainFriends[i].isMe = false;
        mainFriends[i].avatar = 0;
    }
    mainFriendCount = 0;
    status = 4;
}

/** Looks after the friends' scores, about every ten frames. */
void LeaderboardMain::checkLeaderboardStatus() {
    mainTimer += 0.1f;
    if (mainTimer > 1.0f) {
        mainTimer = 0;
        if (!mainFacebookRequested) {
            status = 4;
            if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true) {
                Resource::FacebookUpdateLeaderboard();
                mainWaitingForFacebook = true;
                mainFacebookRequested = true;
            }
        } else {
            status = Resource::FacebookGotLeaderboard();
            if (status == 1 && mainWaitingForFacebook)
                updateOnlineLeaderboard();
            if (!mainWaitingForFacebook && mainNeedsSort)
                sortLeaderboard();
            mainUpdating = status == 0;
            if (!mainUpdating && mainWaitingForFacebook) {
                if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true)
                    Resource::FacebookUpdateLeaderboard();
            } else if (!Resource::FacebookHasPublishPermissions()) {
                if (mainFriendCount > 0) {
                    removeFacebookLeaderboards();
                    sortLeaderboard();
                }
                mainFacebookRequested = false;
            }
        }
    }
}

/** Takes over what Facebook has sent. */
void LeaderboardMain::updateOnlineLeaderboard() {
    bool permitted = Resource::FacebookHasPublishPermissions();
    bool connected = Resource::FacebookHasConnection();
    int received = Resource::FacebookGotLeaderboard();
    if (permitted == true && connected == true && received == 1) {
        mainFriendCount = Resource::FacebookGetNumLeaderBoardResults();
        for (int i = 0; i < mainFriendCount; i++) {
            Resource::FacebookGetLeaderboardName(mainFriends[i].name, i);
            mainFriends[i].score = Resource::FacebookGetLeaderboardScore(i);
            mainFriends[i].picture = Resource::FacebookGetAvatar(i);
            mainFriends[i].avatar = i;
            mainFriends[i].type = 1;
            if (i == Resource::FacebookGetMyLeaderboardPosition()) {
                mainFriends[i].isMe = true;
                if ((u32)AppMain::GetPlayerState()->bestStats[24].i > mainFriends[i].score) {
                    mainFriends[i].score = AppMain::GetPlayerState()->bestStats[24].i;
                    postFacebookScore(AppMain::GetPlayerState()->bestStats[24].i);
                }
                mainMyPosition = i;
                mainMyScore = mainFriends[i].score;
            } else {
                mainFriends[i].isMe = false;
            }
        }
        mainNeedsSort = true;
        mainWaitingForFacebook = false;
    }
    mainHasData = true;
    mainUpdating = false;
}

/** Makes one list of the friends, the game's own characters and the player. */
void LeaderboardMain::combineLeaderboards() {
    resetLeaderboard();
    mainFoundMe = false;
    for (int i = 0; i < mainFriendCount; i++) {
        mainEntries[i] = mainFriends[i];
        if (mainEntries[i].isMe) {
            mainFoundMe = true;
            mainMyPosition = i;
            if (mainEntries[i].score < (u32)AppMain::GetPlayerState()->bestStats[24].i)
                mainEntries[i].score = AppMain::GetPlayerState()->bestStats[24].i;
            mainMyScore = mainEntries[i].score;
        }
    }
    int character = 0;
    for (int i = mainFriendCount + mainOnlineCount; i < mainFriendCount + mainOnlineCount + 8; i++) {
        mainEntries[i] = mainCharacters[character];
        character++;
    }
    mainEntryCount = mainFriendCount + mainOnlineCount + 8;
    if (!mainFoundMe) {
        int me = mainFriendCount + mainOnlineCount + 8;
        strcpy(mainEntries[me].name, "Me");
        mainEntries[me].score = AppMain::GetPlayerState()->bestStats[24].i;
        mainMyScore = mainEntries[me].score;
        mainMyPosition = me;
        mainEntries[me].picture = 0;
        mainEntries[me].isMe = true;
        mainEntryCount++;
    }

    // Keeps only the best of several rows for the player.
    u32 best = 0;
    for (int i = 0; i < mainEntryCount; i++) {
        if (mainEntries[i].isMe) {
            if (best <= mainEntries[i].score) {
                mainMyPosition = i;
                best = mainEntries[i].score;
                mainMyScore = best;
            } else {
                LeaderboardEntry entry = mainEntries[i];
                mainEntries[i] = mainEntries[i - 1];
                mainEntries[i - 1] = entry;
                mainEntries[mainEntryCount - 1].name[0] = 0;
                mainEntries[mainEntryCount - 1].score = 0;
                mainEntries[mainEntryCount - 1].picture = 0;
                mainEntries[mainEntryCount - 1].isMe = false;
                mainEntryCount--;
            }
        }
    }
}

/** A bubble sort, best score first. */
void LeaderboardMain::sortLeaderboard() {
    combineLeaderboards();
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (int i = 0; i < mainEntryCount; i++) {
            if (i < mainEntryCount - 1 && mainEntries[i].score < mainEntries[i + 1].score) {
                LeaderboardEntry entry = mainEntries[i];
                mainEntries[i] = mainEntries[i + 1];
                mainEntries[i + 1] = entry;
                sorted = false;
            }
            if (mainEntries[i].isMe)
                mainMyPosition = i;
        }
    }
    mainNeedsSort = false;
    mainUpdating = false;
}

Texture* LeaderboardMain::getPicture(int index) {
    if (index < mainEntryCount) {
        if (mainEntries[index].type == 1)
            mainEntries[index].picture = Resource::FacebookGetAvatar(mainEntries[index].avatar);
        return mainEntries[index].picture;
    }
    return 0;
}

const char* LeaderboardMain::getName(int index) {
    if (index < mainEntryCount)
        return mainEntries[index].name;
    return "";
}

/** ORIGINAL BEHAVIOR: only knows one character to beat, the fifth (100,000 points). */
int LeaderboardMain::getBeatCharacter(int index) {
    switch (index) {
        case 0:
            if (mainMyScore > mainCharacters[4].score)
                return 1;
    }
    return 0;
}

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
