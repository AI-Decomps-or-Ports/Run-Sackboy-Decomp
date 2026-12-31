#include "VoucherServiceURL.h"

#include <stdio.h>
#include <string.h>

/** Each of Sony's five regions had its own address. Without a known region, the output gets a message instead. */
bool VoucherServiceURL::GetURLFromRegion(VoucherServiceURLParams& params, char* outURL) {
    const char* region = params.region;
    const char* text2 = params.text2;
    const char* text1 = params.text1;
    if (!region) {
        sprintf(outURL, "szRegion was null");
        return false;
    }
    if (strlen(region) != 2) {
        sprintf(outURL, "region wasn't 2 chars - szRegion: %s", region);
        return false;
    }
    if (strcmp(region, "kr") == 0) {
        sprintf(outURL, "https://rsbr.voucherservice.online.scee.com/service/vouchers/RunSackboyRun/%s/scek/%s", text2,
                text1);
    } else if (strcmp(region, "hk") == 0 || strcmp(region, "id") == 0 || strcmp(region, "my") == 0 ||
               strcmp(region, "sg") == 0 || strcmp(region, "th") == 0 || strcmp(region, "tw") == 0) {
        sprintf(outURL, "https://rsbr.voucherservice.online.scee.com/service/vouchers/RunSackboyRun/%s/sceh/%s", text2,
                text1);
    } else if (strcmp(region, "jp") == 0) {
        sprintf(outURL, "https://rsbr.voucherservice.online.scee.com/service/vouchers/RunSackboyRun/%s/scej/%s", text2,
                text1);
    } else if (strcmp(region, "ar") == 0 || strcmp(region, "br") == 0 || strcmp(region, "ca") == 0 ||
               strcmp(region, "cl") == 0 || strcmp(region, "co") == 0 || strcmp(region, "mx") == 0 ||
               strcmp(region, "pe") == 0 || strcmp(region, "us") == 0) {
        sprintf(outURL, "https://rsbr.voucherservice.online.scee.com/service/vouchers/RunSackboyRun/%s/scea/%s", text2,
                text1);
    } else if (strcmp(region, "ae") == 0 || strcmp(region, "at") == 0 || strcmp(region, "au") == 0 ||
               strcmp(region, "be") == 0 || strcmp(region, "bg") == 0 || strcmp(region, "bh") == 0 ||
               strcmp(region, "ch") == 0 || strcmp(region, "cy") == 0 || strcmp(region, "cz") == 0 ||
               strcmp(region, "de") == 0 || strcmp(region, "dk") == 0 || strcmp(region, "es") == 0 ||
               strcmp(region, "fi") == 0 || strcmp(region, "fr") == 0 || strcmp(region, "gb") == 0 ||
               strcmp(region, "gr") == 0 || strcmp(region, "hr") == 0 || strcmp(region, "hu") == 0 ||
               strcmp(region, "ie") == 0 || strcmp(region, "il") == 0 || strcmp(region, "in") == 0 ||
               strcmp(region, "is") == 0 || strcmp(region, "it") == 0 || strcmp(region, "kw") == 0 ||
               strcmp(region, "lb") == 0 || strcmp(region, "lu") == 0 || strcmp(region, "mt") == 0 ||
               strcmp(region, "nl") == 0 || strcmp(region, "no") == 0 || strcmp(region, "nz") == 0 ||
               strcmp(region, "om") == 0 || strcmp(region, "pl") == 0 || strcmp(region, "pt") == 0 ||
               strcmp(region, "qa") == 0 || strcmp(region, "ro") == 0 || strcmp(region, "ru") == 0 ||
               strcmp(region, "sa") == 0 || strcmp(region, "se") == 0 || strcmp(region, "si") == 0 ||
               strcmp(region, "sk") == 0 || strcmp(region, "tr") == 0 || strcmp(region, "ua") == 0 ||
               strcmp(region, "za") == 0) {
        sprintf(outURL, "https://rsbr.voucherservice.online.scee.com/service/vouchers/RunSackboyRun/%s/scee/%s", text2,
                text1);
    } else {
        sprintf(outURL, "unknown region - szRegion: %s", region);
        return false;
    }
    return true;
}
