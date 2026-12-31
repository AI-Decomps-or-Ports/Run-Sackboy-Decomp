#include "Leaderboard.h"

LeaderboardManager* LeaderboardManager::m_LeaderboardManager;

LeaderboardManager* LeaderboardManager::GetLeaderboardManager() {
    if (!m_LeaderboardManager)
        m_LeaderboardManager = new LeaderboardManager();
    return m_LeaderboardManager;
}

LeaderboardManager::LeaderboardManager() {
    boards = new LeaderboardMain[1];
    boards[0].setupLeaderboard();
}

LeaderboardManager::~LeaderboardManager() {}

void LeaderboardManager::removeFacebook() {
    boards->removeFacebookLeaderboards();
    boards->sortLeaderboard();
}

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
