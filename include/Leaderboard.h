#pragma once
#include "types.h"

class Texture;

/** A row of a leaderboard: a Facebook friend, the player, or one of the game's own characters. */
struct LeaderboardEntry {
    UNKNOWN(0x0, 0x4);
    u32 pictureId;       /* 0x4 */
    u32 score;           /* 0x8 */
    char* name;          /* 0xc */
    UNKNOWN(0x10, 0x14);
    int avatar;          /* 0x14: index for Resource::HasAvatar */
    int type;            /* 0x18 */
};

class Leaderboard {
public:
    LeaderboardEntry* entries;     /* 0x4 */
    LeaderboardEntry* characters;  /* 0x8: the game's own eight, 2,500,000 points down to 10,000 */
    LeaderboardEntry* friends;     /* 0xc, probably; room for 50 */
    UNKNOWN(0x10, 0x18);
    int myPosition;                /* 0x18 */
    UNKNOWN(0x1c, 0x24);
    bool hasData;                  /* 0x24 */
    UNKNOWN(0x25, 0x3c);
    int entryCount;                /* 0x3c */
    UNKNOWN(0x40, 0x44);

    virtual ~Leaderboard();
    virtual void resetLeaderboard();
    virtual void removeFacebookLeaderboards();
    virtual void setupLeaderboard();
    virtual void updateOnlineLeaderboard();
    virtual void sortLeaderboard();
    virtual void combineLeaderboards();
    virtual void postScore(u32 score);
    virtual Texture* getPicture(int index);
    virtual u32 getPictureID(int index);
    virtual const char* getName(int index);
    virtual u32 getScore(int index);
    virtual int getNumEntries();
    virtual int getEntryType(int index);
    virtual int getMyPosition();
    virtual int getBeatCharacter(int index);
    virtual int getScoreToBeatCharacter(int index);
    virtual bool getLeaderboardUpdating();
    virtual bool getHasData();
    virtual bool hasAvatar(int index);
    virtual void checkLeaderboardStatus();
    virtual void postFacebookScore(u32 score);
    virtual void postOnlineScore(u32 score);
};

/** ORIGINAL BEHAVIOR: has its own copy of every field of Leaderboard and does not use the inherited ones. */
class LeaderboardMain : public Leaderboard {
public:
    UNKNOWN(0x44, 0x48);
    LeaderboardEntry* mainEntries;     /* 0x48 */
    LeaderboardEntry* mainCharacters;  /* 0x4c */
    UNKNOWN(0x50, 0x5c);
    int mainMyPosition;                /* 0x5c */
    UNKNOWN(0x60, 0x68);
    bool mainHasData;                  /* 0x68 */
    UNKNOWN(0x69, 0x80);
    int mainEntryCount;                /* 0x80 */
    UNKNOWN(0x84, 0x88);
    int status;                        /* 0x88: 0 while updating */

    virtual ~LeaderboardMain();
    virtual void setupLeaderboard();
    virtual u32 getPictureID(int index);
    virtual u32 getScore(int index);
    virtual int getNumEntries();
    virtual int getEntryType(int index);
    virtual int getMyPosition();
    virtual int getScoreToBeatCharacter(int index);
    virtual bool getLeaderboardUpdating();
    virtual bool getHasData();
    virtual bool hasAvatar(int index);
    virtual void postFacebookScore(u32 score);
    virtual void postOnlineScore(u32 score);
};

class LeaderboardManager {
public:
    LeaderboardMain* boards;  /* 0x4 */

    virtual ~LeaderboardManager();
    void removeFacebook();
    u32 getLeaderboardScore(int board, int index);
    const char* getLeaderboardName(int board, int index);
    Texture* getLeaderboardAvatar(int board, int index);
    u32 getLeaderboardAvatarID(int board, int index);
    int getLeaderboardEntryType(int board, int index);
    int getLeaderboardNumEntries(int board);
    int getMyLeaderboardPositon(int board);
    void postLeaderboardScore(int board, int score);
    void updateLeaderboards();
    int getBeatCharacter(int board, int index);
    int getScoreToBeatCharacter(int board, int index);
    bool getLeaderboardUpdating(int board);
    bool hasAvatar(int board, int index);
};

namespace Resource {
bool FacebookHasPublishPermissions();
bool IsInternetAvailable();
void FacebookUpdateLeaderboard();
void FacebookSendScore(u32 score);
bool HasAvatar(int index);
}
