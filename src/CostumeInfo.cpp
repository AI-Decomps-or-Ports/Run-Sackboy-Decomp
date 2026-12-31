#include "CostumeInfo.h"

/** Copies the boosts of the three parts and adds them up for the whole costume. */
CostumeBoostInfo::CostumeBoostInfo(CostumePartBoost part1, CostumePartBoost part2, CostumePartBoost part3) {
    memset(this, 0, sizeof(*this));
    for (int i = 0; i < part1.count; i++) {
        kinds[i] = part1.kinds[i];
        amounts[i] = part1.amounts[i];
    }
    for (int i = 0; i < part2.count; i++) {
        otherParts[0].kinds[i] = part2.kinds[i];
        otherParts[0].amounts[i] = part2.amounts[i];
    }
    for (int i = 0; i < part3.count; i++) {
        otherParts[1].kinds[i] = part3.kinds[i];
        otherParts[1].amounts[i] = part3.amounts[i];
    }

    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (kinds[i] != BOOST_NONE) {
            bool found = false;
            for (int j = 0; j < count; j++) {
                if (whole.kinds[j] == kinds[i]) {
                    whole.amounts[j] += amounts[i];
                    found = true;
                }
            }
            if (!found && count < 4) {
                whole.kinds[count] = kinds[i];
                whole.amounts[count] = amounts[i];
                count++;
            }
        }
        if (otherParts[0].kinds[i] != BOOST_NONE) {
            bool found = false;
            for (int j = 0; j < count; j++) {
                if (whole.kinds[j] == otherParts[0].kinds[i]) {
                    whole.amounts[j] += otherParts[0].amounts[i];
                    found = true;
                }
            }
            if (!found && count < 4) {
                whole.kinds[count] = otherParts[0].kinds[i];
                whole.amounts[count] = otherParts[0].amounts[i];
                count++;
            }
        }
        if (otherParts[1].kinds[i] != BOOST_NONE) {
            bool found = false;
            for (int j = 0; j < count; j++) {
                if (whole.kinds[j] == otherParts[1].kinds[i]) {
                    whole.amounts[j] += otherParts[1].amounts[i];
                    found = true;
                }
            }
            if (!found && count < 4) {
                whole.kinds[count] = otherParts[1].kinds[i];
                whole.amounts[count] = otherParts[1].amounts[i];
                count++;
            }
        }
    }
}

/** What each costume does. All of them only add to the score multiplier; the default one and Santa do nothing.
    The original has this function in a header. */
__attribute__((used)) inline CostumeBoostInfo* GetCostumeInfo(Costume costume) {
    typedef CostumePartBoost Part;
    static CostumeBoostInfo sBoostInfo[COSTUME_COUNT + 1] = {
        CostumeBoostInfo(Part(), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 4), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 2), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 3), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 1), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 10), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 1), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 8), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 6), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 12), Part(), Part()),
        CostumeBoostInfo(Part(), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 5), Part(), Part()),
        CostumeBoostInfo(Part(BOOST_MULTIPLIER, 6), Part(), Part()),
        CostumeBoostInfo(Part(), Part(), Part()),
    };
    return &sBoostInfo[costume];
}
