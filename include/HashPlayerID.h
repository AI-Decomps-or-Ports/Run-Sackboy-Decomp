#pragma once
#include "types.h"

namespace Resource {
/** Identifies the account that the player signed in with. All zero for nobody. */
struct HashPlayerID {
    u32 words[4];

    bool IsSet() const { return words[0] != 0 || words[1] != 0 || words[2] != 0 || words[3] != 0; }
    bool operator!=(const HashPlayerID& other) const {
        return words[0] != other.words[0] || words[1] != other.words[1] || words[2] != other.words[2] ||
               words[3] != other.words[3];
    }
};

HashPlayerID GetHashPlayerID();
}
