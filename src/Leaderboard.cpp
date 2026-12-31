#include "Leaderboard.h"

#include <string.h>

#include "PlayerState.h"

const char* GetLoc(int stringId, int locale);
namespace AppMain { PlayerState* GetPlayerState(); }

Leaderboard::Leaderboard() {
    characters = new LeaderboardEntry[8];
    friends = new LeaderboardEntry[50];
    entries = new LeaderboardEntry[109];
    for (int i = 0; i < 109; i++)
        entries[i].name = new char[128];
    Leaderboard::resetLeaderboard();
    for (int i = 0; i < 50; i++) {
        friends[i].name = new char[128];
        friends[i].score = 0;
        friends[i].picture = 0;
        friends[i].isMe = false;
        friends[i].avatar = 0;
        friends[i].type = 1;
    }
    for (int i = 0; i < 8; i++) {
        characters[i].name = new char[128];
        characters[i].score = 0;
        characters[i].picture = 0;
        characters[i].isMe = false;
        characters[i].avatar = 0;
        characters[i].type = 0;
    }
    strcpy(characters[0].name, GetLoc(0x27f, Resource::GetLocale()));
    characters[0].score = 2500000;
    characters[0].pictureId = 393;
    strcpy(characters[1].name, GetLoc(0x280, Resource::GetLocale()));
    characters[1].score = 1250000;
    characters[1].pictureId = 394;
    strcpy(characters[2].name, GetLoc(0x281, Resource::GetLocale()));
    characters[2].score = 625000;
    characters[2].pictureId = 395;
    strcpy(characters[3].name, GetLoc(0x282, Resource::GetLocale()));
    characters[3].score = 300000;
    characters[3].pictureId = 396;
    strcpy(characters[4].name, GetLoc(0x283, Resource::GetLocale()));
    characters[4].score = 100000;
    characters[4].pictureId = 397;
    strcpy(characters[5].name, GetLoc(0x284, Resource::GetLocale()));
    characters[5].score = 50000;
    characters[5].pictureId = 398;
    strcpy(characters[6].name, GetLoc(0x285, Resource::GetLocale()));
    characters[6].score = 25000;
    characters[6].pictureId = 399;
    strcpy(characters[7].name, GetLoc(0x286, Resource::GetLocale()));
    characters[7].score = 10000;
    characters[7].pictureId = 400;
    updating = false;
    hasData = false;
    unknown25 = true;
    waitingForFacebook = true;
    myPosition = -1;
    myScore = 0;
    entryCount = 0;
    onlineCount = 0;
    friendCount = 0;
    facebookRequested = Resource::IsInternetAvailable();
    needsSort = true;
    updateOnlineLeaderboard();
    sortLeaderboard();
}

Leaderboard::~Leaderboard() {
    if (entries) {
        delete[] entries;
        entries = 0;
    }
    if (characters) {
        delete[] characters;
        characters = 0;
    }
    if (friends) {
        delete[] friends;
        friends = 0;
    }
}

void Leaderboard::postScore(u32 score) {
    postedScore = score;
    if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true) {
        postFacebookScore(score);
        waitingForFacebook = true;
    }
    updateOnlineLeaderboard();
    sortLeaderboard();
}

void Leaderboard::resetLeaderboard() {
    for (int i = 0; i < 109; i++) {
        entries[i].name[0] = 0;
        entries[i].picture = 0;
        entries[i].pictureId = 0;
        entries[i].score = 0;
        entries[i].isMe = false;
        entries[i].avatar = 0;
        entries[i].type = 0;
    }
}

void Leaderboard::removeFacebookLeaderboards() {
    for (int i = 0; i < 50; i++) {
        friends[i].name[0] = 0;
        friends[i].score = 0;
        friends[i].picture = 0;
        friends[i].pictureId = 0;
        friends[i].isMe = false;
        friends[i].avatar = 0;
    }
    friendCount = 0;
}

/** Looks after the friends' scores.
 *  ORIGINAL BEHAVIOR: the timer never starts again, so after ten calls every call does the whole work. */
void Leaderboard::checkLeaderboardStatus() {
    timer += 0.1f;
    if (timer > 1.0f) {
        if (!facebookRequested) {
            if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true) {
                Resource::FacebookUpdateLeaderboard();
                waitingForFacebook = true;
                facebookRequested = true;
            }
        } else {
            updating = !Resource::FacebookGotLeaderboard();
            if (!updating && waitingForFacebook) {
                if (Resource::FacebookHasPublishPermissions() == true && Resource::IsInternetAvailable() == true)
                    Resource::FacebookUpdateLeaderboard();
            } else if (!Resource::FacebookHasPublishPermissions()) {
                facebookRequested = false;
            }
            if (Resource::FacebookGotLeaderboard() == true && waitingForFacebook)
                updateOnlineLeaderboard();
            if (!waitingForFacebook && needsSort)
                sortLeaderboard();
        }
    }
}

/** Takes over what Facebook has sent. */
void Leaderboard::updateOnlineLeaderboard() {
    bool permitted = Resource::FacebookHasPublishPermissions();
    bool connected = Resource::FacebookHasConnection();
    int received = Resource::FacebookGotLeaderboard();
    if (permitted == true && connected == true && received == 1) {
        friendCount = Resource::FacebookGetNumLeaderBoardResults();
        for (int i = 0; i < friendCount; i++) {
            Resource::FacebookGetLeaderboardName(friends[i].name, i);
            friends[i].score = Resource::FacebookGetLeaderboardScore(i);
            friends[i].picture = Resource::FacebookGetAvatar(i);
            friends[i].avatar = i;
            friends[i].type = 1;
            if (i == Resource::FacebookGetMyLeaderboardPosition()) {
                friends[i].isMe = true;
                if ((u32)AppMain::GetPlayerState()->bestStats[24].i > friends[i].score) {
                    friends[i].score = AppMain::GetPlayerState()->bestStats[24].i;
                    postFacebookScore(AppMain::GetPlayerState()->bestStats[24].i);
                }
                myPosition = i;
                myScore = friends[i].score;
            } else {
                friends[i].isMe = false;
            }
        }
        needsSort = true;
        waitingForFacebook = false;
    }
    hasData = true;
    updating = false;
}

/** Makes one list of the friends, the game's own characters and the player. */
void Leaderboard::combineLeaderboards() {
    resetLeaderboard();
    foundMe = false;
    for (int i = 0; i < friendCount; i++) {
        entries[i] = friends[i];
        if (entries[i].isMe) {
            foundMe = true;
            myPosition = i;
            if (entries[i].score < (u32)AppMain::GetPlayerState()->stats[24])
                entries[i].score = AppMain::GetPlayerState()->stats[24];
            myScore = entries[i].score;
        }
    }
    int character = 0;
    for (int i = friendCount + onlineCount; i < friendCount + onlineCount + 8; i++) {
        entries[i] = characters[character];
        character++;
    }
    entryCount = friendCount + onlineCount + 8;
    if (!foundMe) {
        int me = friendCount + onlineCount + 8;
        strcpy(entries[me].name, "Me");
        entries[me].score = AppMain::GetPlayerState()->stats[24];
        myScore = entries[me].score;
        myPosition = me;
        entries[me].picture = 0;
        entries[me].isMe = true;
        entryCount++;
    }

    // Keeps only the best of several rows for the player.
    u32 best = 0;
    for (int i = 0; i < entryCount; i++) {
        if (entries[i].isMe) {
            if (best < entries[i].score) {
                myPosition = i;
                best = entries[i].score;
                myScore = best;
            } else {
                LeaderboardEntry entry = entries[i];
                entries[i] = entries[i - 1];
                entries[i - 1] = entry;
                entries[entryCount - 1].name[0] = 0;
                entries[entryCount - 1].score = 0;
                entries[entryCount - 1].picture = 0;
                entries[entryCount - 1].isMe = false;
                entryCount--;
            }
        }
    }
}

/** A bubble sort, best score first. */
void Leaderboard::sortLeaderboard() {
    combineLeaderboards();
    bool sorted = false;
    while (!sorted) {
        sorted = true;
        for (int i = 0; i < entryCount - 1; i++) {
            if (entries[i].score < entries[i + 1].score) {
                LeaderboardEntry entry = entries[i];
                entries[i] = entries[i + 1];
                entries[i + 1] = entry;
                sorted = false;
            }
            if (entries[i].isMe)
                myPosition = i;
        }
    }
    needsSort = false;
    updating = false;
}

Texture* Leaderboard::getPicture(int index) {
    if (index < entryCount) {
        if (entries[index].type == 1)
            entries[index].picture = Resource::FacebookGetAvatar(entries[index].avatar);
        return entries[index].picture;
    }
    return 0;
}

const char* Leaderboard::getName(int index) {
    if (index < entryCount)
        return entries[index].name;
    return "";
}

/** ORIGINAL BEHAVIOR: only knows one character to beat, the fifth (100,000 points). */
int Leaderboard::getBeatCharacter(int index) {
    switch (index) {
        case 0:
            if (myScore > characters[4].score)
                return 1;
    }
    return 0;
}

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
