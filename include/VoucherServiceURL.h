#pragma once

/** Address of the server that gave out vouchers for the other LittleBigPlanet games. */
struct VoucherServiceURL {
    /** What the address is made of. */
    struct VoucherServiceURLParams {
        const char* region;   /* two letters */
        const char* text2;
        const char* text1;
    };

    static bool GetURLFromRegion(VoucherServiceURLParams& params, char* outURL);
};
