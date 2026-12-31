#pragma once
#include "types.h"

class Texture;

/** A row of a leaderboard: a Facebook friend, the player, or one of the game's own characters. */
struct LeaderboardEntry {
    Texture* picture;    /* 0x0 */
    u32 pictureId;       /* 0x4 */
    u32 score;           /* 0x8 */
    char* name;          /* 0xc */
    bool isMe;           /* 0x10: the player's own row */
    int avatar;          /* 0x14: index for Resource::HasAvatar */
    int type;            /* 0x18 */
};

class Leaderboard {
public:
    LeaderboardEntry* entries;     /* 0x4: 109 of them */
    LeaderboardEntry* characters;  /* 0x8: the game's own eight, 2,500,000 points down to 10,000 */
    LeaderboardEntry* friends;     /* 0xc: 50 of them, from Facebook */
    int unknown10;                 /* 0x10 */
    bool updating;                 /* 0x14 */
    int myPosition;                /* 0x18 */
    u32 myScore;                   /* 0x1c */
    u32 postedScore;               /* 0x20 */
    bool hasData;                  /* 0x24 */
    bool unknown25;                /* 0x25: only ever set to true */
    int friendCount;               /* 0x28 */
    int onlineCount;               /* 0x2c: always 0; the online leaderboard was never made */
    bool facebookRequested;        /* 0x30 */
    float timer;                   /* 0x34: counts up at each check */
    bool needsSort;                /* 0x38 */
    bool waitingForFacebook;       /* 0x39 */
    int entryCount;                /* 0x3c */
    bool foundMe;                  /* 0x40 */
    int unknown44;                 /* 0x44: never used; stands where LeaderboardMain keeps its status */

    Leaderboard();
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
    LeaderboardEntry* mainEntries; /* 0x48: 109 of them */
    LeaderboardEntry* mainCharacters;  /* 0x4c: the game's own eight, 2,500,000 points down to 10,000 */
    LeaderboardEntry* mainFriends; /* 0x50: 50 of them, from Facebook */
    int unknown54;                 /* 0x54 */
    bool mainUpdating;             /* 0x58 */
    int mainMyPosition;            /* 0x5c */
    u32 mainMyScore;               /* 0x60 */
    u32 mainPostedScore;           /* 0x64 */
    bool mainHasData;              /* 0x68 */
    bool unknown69;                /* 0x69: only ever set to true */
    int mainFriendCount;           /* 0x6c */
    int mainOnlineCount;           /* 0x70: always 0; the online leaderboard was never made */
    bool mainFacebookRequested;    /* 0x74 */
    float mainTimer;               /* 0x78: counts up at each check */
    bool mainNeedsSort;            /* 0x7c */
    bool mainWaitingForFacebook;   /* 0x7d */
    int mainEntryCount;            /* 0x80 */
    bool mainFoundMe;              /* 0x84 */
    int status;                    /* 0x88: what Resource::FacebookGotLeaderboard says: 0 while updating, 1 when it is there; 4 without Facebook */

    LeaderboardMain();
    virtual ~LeaderboardMain();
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

class LeaderboardManager {
public:
    static LeaderboardManager* m_LeaderboardManager;
    LeaderboardMain* boards;  /* 0x4 */

    LeaderboardManager();
    virtual ~LeaderboardManager();
    static LeaderboardManager* GetLeaderboardManager();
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
bool FacebookHasConnection();
int FacebookGotLeaderboard();
int FacebookGetNumLeaderBoardResults();
void FacebookGetLeaderboardName(char* outName, int index);
u32 FacebookGetLeaderboardScore(int index);
int FacebookGetMyLeaderboardPosition();
Texture* FacebookGetAvatar(int index);
int GetLocale();
bool IsInternetAvailable();
void FacebookUpdateLeaderboard();
void FacebookSendScore(u32 score);
bool HasAvatar(int index);
}
