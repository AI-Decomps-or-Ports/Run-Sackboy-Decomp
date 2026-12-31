#pragma once
#include "FrontEnd.h"
#include "Game.h"

/* The settings and prices with their names in the files, and the values that count when a file is missing. Inline because the
 * constructors of Game and FrontEnd call them as functions that they can see. */

inline Game::Config::Config()
    : ambient(0.6f), diffuse(1.2f), cameraPos(0.0f, 2.0f, 7.0f), cameraFocus(2.4f, 2.5f, 0.0f), cameraFovY(45.0f),
      cameraDistRunStart(7.5f), cameraDistRunMax(10.0f), cameraDistFly(14.0f), cameraDistFrameIncrement(0.0007f),
      cameraPickupPauseTime(0.75f), cameraPickupPauseSpeed(0.2f), cameraPickupPauseDist(5.0f),
      headstartPositionX(32.0f), headStartSpeedAvalonia(0.12f), headStartDistanceAvalonia(700.0f),
      headStartScoreAvalonia(800), headStartSpeedCanyons(0.16f), headStartDistanceCanyons(1450.0f),
      headStartScoreCanyons(1750), shieldTime(10.0f), shieldTimeHeart(10.0f), shieldTimePickup(5.0f),
      shieldTimePerLevel(10.0f), shieldCooldown(3.0f), shieldOffset(0.1f, 0.4f, 0.0f), jumpVelocityPerLevel(0.006f),
      dashVelocityScalar(2.5f), dashVelocityScalarPerLevel(0.3f), bubblePromoteDuration(1.0f),
      bubblePromoteScalarPerLevel(1.0f), goodyPromoteDuration(150.0f), goodyPromoteScalarPerLevel(0.377f),
      goodyPromoteDefault(0.133f), pickupPromoteDuration(300.0f), pickupPromoteScalarPerLevel(0.1f),
      pickupPromoteDefault(0.525f), pickupPromoteDistance(200.0f), startPrefabOffsetX(-12.0f), dashTicks(20),
      dashTicksPerLevel(2), magnetDistMax(2.25f), magnetAttract(0.25f), magnetDistPerUpgradeLevel(0.5f),
      magnetRotateAccel(0.001f), magnetRotateIdle(0.01f), magnetRotateIdle2(0.0f), magnetRotateActive(0.1f),
      magnetRotateActive2(0.0f), magnetPulseIdle(0.5f), magnetPulseIdle2(1.0f), magnetPulseActive(0.5f),
      magnetPulseActive2(2.3f), missileJammedExplodeDist(5.5f), resetPrefabOffset(1.0f), bubbleSequenceTimeSecs(2.5f),
      bubbleSequenceCount(10), bubbleSequenceTicks(50), guideArrowFade(0.05f), guideArrowMinDist(2.0f),
      guideArrowMaxDist(5.0f), guideArrowSafeRange(1.0f), tutorialTickNum(1), tutorialTapJumpTickNum(1),
      tutorialHoldJumpTickNum(1), tutorialSpikesTickNum(1), tutorialTrundleTickNum(1), tutorialDashTickNum(1),
      adTextProbability(30), advertMinPlayerLevel(4), advertDisplayDelaySuccess(420), advertDisplayDelay(600),
      advertDisplayShopTriggers(2), heartProbability(50), freeBoostProbability(50), specialStickerProbability(200),
      specialSticker2Probability(125), specialSticker3Probability(75), specialSticker4Probability(50),
      saveMeHeartAdverts(0) {
    pickupTime[0][0] = 10.0f;
    pickupTime[0][1] = 12.0f;
    pickupTime[0][2] = 14.0f;
    pickupTime[0][3] = 16.0f;
    pickupTime[0][4] = 18.0f;
    pickupTime[0][5] = 20.0f;
    pickupTime[1][0] = 10.0f;
    pickupTime[1][1] = 12.0f;
    pickupTime[1][2] = 14.0f;
    pickupTime[1][3] = 16.0f;
    pickupTime[1][4] = 18.0f;
    pickupTime[1][5] = 20.0f;
    pickupTime[2][0] = 10.0f;
    pickupTime[2][1] = 12.0f;
    pickupTime[2][2] = 14.0f;
    pickupTime[2][3] = 16.0f;
    pickupTime[2][4] = 18.0f;
    pickupTime[2][5] = 20.0f;
    pickupTime[3][0] = 11.0f;
    pickupTime[3][1] = 13.0f;
    pickupTime[3][2] = 15.0f;
    pickupTime[3][3] = 17.0f;
    pickupTime[3][4] = 19.0f;
    pickupTime[3][5] = 21.0f;
    costumeBoost[0] = 0;
    costumeBoost[1] = 1;
    costumeBoost[2] = 1;
    costumeBoost[3] = 2;
    costumeBoost[4] = 3;
    costumeBoost[5] = 4;
    costumeBoost[6] = 6;
    costumeBoost[7] = 8;
    costumeBoost[8] = 10;
    costumeBoost[9] = 12;
    costumeBoost[10] = 0;
    costumeBoost[11] = 5;
    costumeBoost[12] = 6;

    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&ambient, "Ambient", "Default ambient level");
    Add(&diffuse, "Diffuse", "Default diffuse level");
    Add(&cameraPos, "CameraPos", "Camera position for results scene");
    Add(&cameraFocus, "CameraFocus", "Camera focus position for results scene");
    Add(&cameraFovY, "CameraFovY", "Camera field of view Y for results scene");
    Add(&cameraDistRunStart, "CameraDistRunStart", "Initial camera distance when running");
    Add(&cameraDistRunMax, "CameraDistRunMax", "Max camera distance when running");
    Add(&cameraDistFly, "CameraDistFly", "Camera distance when flying");
    Add(&cameraDistFrameIncrement, "CameraDistFrameIncrement", "Camera distance increment per frame");
    Add(&cameraPickupPauseTime, "CameraPickupPauseTime", "Duration of camera zoom effect when collecting a pickup");
    Add(&cameraPickupPauseSpeed, "CameraPickupPauseSpeed", "Speed per frame of zoom camera interpolation - 1.0 is instant");
    Add(&cameraPickupPauseDist, "CameraPickupPauseDist", "Distance from player for zoom camera on pickup");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&resetPrefabOffset, "ResetPrefactOffset", "Distance to prefab when using a continue");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&shieldTime, "ShieldTime", "Default shield time in seconds");
    Add(&shieldTimePerLevel, "ShieldTimePerLevel", "Shield time in seconds per level of boost");
    Add(&shieldCooldown, "ShieldCooldown", "Cooldown time in seconds");
    Add(&shieldOffset, "ShieldOffset", "Shield model offset relative to sackboy centre");
    Add(&pickupTime[0][0], "PickupTimeGliderLevel1", "Default pickup time in seconds for glider Level 1");
    Add(&pickupTime[0][1], "PickupTimeGliderLevel2", "Default pickup time in seconds for glider Level 2");
    Add(&pickupTime[0][2], "PickupTimeGliderLevel3", "Default pickup time in seconds for glider Level 3");
    Add(&pickupTime[0][3], "PickupTimeGliderLevel4", "Default pickup time in seconds for glider Level 4");
    Add(&pickupTime[0][4], "PickupTimeGliderLevel5", "Default pickup time in seconds for glider Level 5");
    Add(&pickupTime[0][5], "PickupTimeGliderLevel6", "Default pickup time in seconds for glider Level 6");
    Add(&pickupTime[1][0], "PickupTimeMagnetLevel1", "Default pickup time in seconds for magnet Level 1");
    Add(&pickupTime[1][1], "PickupTimeMagnetLevel2", "Default pickup time in seconds for magnet Level 2");
    Add(&pickupTime[1][2], "PickupTimeMagnetLevel3", "Default pickup time in seconds for magnet Level 3");
    Add(&pickupTime[1][3], "PickupTimeMagnetLevel4", "Default pickup time in seconds for magnet Level 4");
    Add(&pickupTime[1][4], "PickupTimeMagnetLevel5", "Default pickup time in seconds for magnet Level 5");
    Add(&pickupTime[1][5], "PickupTimeMagnetLevel6", "Default pickup time in seconds for magnet Level 6");
    Add(&pickupTime[2][0], "PickupTimeZapperLevel1", "Default pickup time in seconds for zapper Level 1");
    Add(&pickupTime[2][1], "PickupTimeZapperLevel2", "Default pickup time in seconds for zapper Level 2");
    Add(&pickupTime[2][2], "PickupTimeZapperLevel3", "Default pickup time in seconds for zapper Level 3");
    Add(&pickupTime[2][3], "PickupTimeZapperLevel4", "Default pickup time in seconds for zapper Level 4");
    Add(&pickupTime[2][4], "PickupTimeZapperLevel5", "Default pickup time in seconds for zapper Level 5");
    Add(&pickupTime[2][5], "PickupTimeZapperLevel6", "Default pickup time in seconds for zapper Level 6");
    Add(&pickupTime[3][0], "PickupTimeJetpackLevel1", "Default pickup time in seconds for jetpack Level 1");
    Add(&pickupTime[3][1], "PickupTimeJetpackLevel2", "Default pickup time in seconds for jetpack Level 2");
    Add(&pickupTime[3][2], "PickupTimeJetpackLevel3", "Default pickup time in seconds for jetpack Level 3");
    Add(&pickupTime[3][3], "PickupTimeJetpackLevel4", "Default pickup time in seconds for jetpack Level 4");
    Add(&pickupTime[3][4], "PickupTimeJetpackLevel5", "Default pickup time in seconds for jetpack Level 5");
    Add(&pickupTime[3][5], "PickupTimeJetpackLevel6", "Default pickup time in seconds for jetpack Level 6");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&costumeBoost[0], "CostumeBoost0", "default costume boost");
    Add(&costumeBoost[1], "CostumeBoost1", "kangaroo costume boost");
    Add(&costumeBoost[2], "CostumeBoost2", "YETI costume boost");
    Add(&costumeBoost[3], "CostumeBoost3", "Damsel / Princess costume boost");
    Add(&costumeBoost[4], "CostumeBoost4", "footballer costume boost");
    Add(&costumeBoost[5], "CostumeBoost5", "horse rider costume boost");
    Add(&costumeBoost[6], "CostumeBoost6", "Croc costume boost");
    Add(&costumeBoost[7], "CostumeBoost7", "MAYAN costume boost");
    Add(&costumeBoost[8], "CostumeBoost8", "Sackicorn costume boost");
    Add(&costumeBoost[9], "CostumeBoost9", "AVIATOR costume boost");
    Add(&costumeBoost[10], "CostumeBoost10", "SANTA costume boost");
    Add(&costumeBoost[11], "CostumeBoost11", "OWL costume boost");
    Add(&costumeBoost[12], "CostumeBoost12", "WOLF costume boost");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&jumpVelocityPerLevel, "JumpVelocityPerLevel", "Additional velocity for each level of jump upgrade");
    Add(&dashTicks, "DashTicks", "Number of frame ticks dash acceleration is active for");
    Add(&dashTicksPerLevel, "DashTicksPerLevel", "Number of additional frame ticks for each level of dash upgrade");
    Add(&dashVelocityScalar, "DashVelocityScalar", "Dash velocity scalar");
    Add(&dashVelocityScalarPerLevel, "DashVelocityScalarPerLevel", "Dash velocity scalar per level");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&bubblePromoteDuration, "BubblePromoteDuration", "Gameplay duration before bubbles reach their maximum promotion probability");
    Add(&bubblePromoteScalarPerLevel, "BubblePromoteScalarPerLevel", "Scalar per level of bubble boost");
    Add(&goodyPromoteDuration, "GoodyPromoteDuration", "Gameplay duration before prize bubbles reach their maximum appearance probability");
    Add(&goodyPromoteScalarPerLevel, "GoodyPromoteScalarPerLevel", "Scalar per level of prize bubble boost");
    Add(&goodyPromoteDefault, "GoodyPromoteDefault", "Baseline chance of a goody (without any boost)");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&pickupPromoteDuration, "PickupPromoteDuration", "Gameplay duration before pickups reach their maximum appearance probability");
    Add(&pickupPromoteScalarPerLevel, "PickupPromoteScalarPerLevel", "Scalar per level of pickups boost");
    Add(&pickupPromoteDefault, "PickupPromoteDefault", "Baseline chance of a pickup (without any boost)");
    Add(&pickupPromoteDistance, "PickupPromoteDistance", "Minimum distance between random pickups");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&startPrefabOffsetX, "StartPrefabOffsetX", "X offset applied to the starting prefab");
    Add(&headstartPositionX, "HeadstartPositionX", "X position where the headstart is triggered");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&magnetDistMax, "MagnetDistMax", "Distance at which magnet is ineffective");
    Add(&magnetAttract, "MagnetAttract", "Strength of magnetic attraction");
    Add(&magnetDistPerUpgradeLevel, "MagnetDistPerUpgradeLevel", "Additional distance per upgrade level ");
    Add(&magnetRotateAccel, "MagnetRotateAccel", "Rate of speed change per frame when switching idle/active");
    Add(&magnetRotateIdle, "MagnetRotateIdle", "Speed of magnet effect rotation per frame when idle");
    Add(&magnetRotateIdle2, "MagnetRotateIdle2", "Speed of magnet effect rotation per frame when idle (layer2)");
    Add(&magnetRotateActive, "MagnetRotateActive", "Speed of magnet effect rotation per frame when active");
    Add(&magnetRotateActive2, "MagnetRotateActive2", "Speed of magnet effect rotation per frame when active (layer2)");
    Add(&magnetPulseIdle, "MagnetPulseIdle", "Speed of magnet pulse scaling per frame when idle");
    Add(&magnetPulseIdle2, "MagnetPulseIdle2", "Speed of magnet pulse scaling per frame when idle (layer2)");
    Add(&magnetPulseActive, "MagnetPulseActive", "Speed of magnet pulse scaling per frame when active");
    Add(&magnetPulseActive2, "MagnetPulseActive2", "Speed of magnet pulse scaling per frame when active (layer2)");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&missileJammedExplodeDist, "MissileJammedExplodeDist", "Distance from player at which jammed missiles explode");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&bubbleSequenceTimeSecs, "BubbleSequenceTimeSecs", "Time for the bubble sequence display");
    Add(&bubbleSequenceCount, "BubbleSequenceCount", "Count of bubbles before the display triggers");
    Add(&bubbleSequenceTicks, "BubbleSequenceTicks", "No. of Ticks between bubble Sequences");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&headStartSpeedAvalonia, "HeadStartSpeedAvalonia", "Start speed for avalonia headstart");
    Add(&headStartDistanceAvalonia, "HeadStartDistanceAvalonia", "Start distance for avalonia headstart");
    Add(&headStartScoreAvalonia, "HeadStartScoreAvalonia", "Bonus score for avalonia headstart");
    Add(&headStartSpeedCanyons, "HeadStartSpeedCanyons", "Start speed for canyons headstart");
    Add(&headStartDistanceCanyons, "HeadStartDistanceCanyons", "Start distance for canyons headstart");
    Add(&headStartScoreCanyons, "HeadStartScoreCanyons", "Bonus score for canyons headstart");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&guideArrowFade, "GuideArrowFade", "Fade in/out rate for jetpack guide arrow");
    Add(&guideArrowMinDist, "GuideArrowMinDist", "Minimum bubble search distance from sackboy for guide arrows");
    Add(&guideArrowMaxDist, "GuideArrowMaxDist", "Maximum bubble search distance from sackboy for guide arrows");
    Add(&guideArrowSafeRange, "GuideArrowSafeRange", "Allowable distance before guide arrows are displayed");
    Add(&tutorialTickNum, "TutorialTickNum", "Number of Tutorial Ticks needed");
    Add(&tutorialTapJumpTickNum, "TutorialTapJumpTickNum", "Number of Tutorial Tap Ticks needed");
    Add(&tutorialHoldJumpTickNum, "TutorialHoldJumpTickNum", "Number of Tutorial Hold Ticks needed");
    Add(&tutorialSpikesTickNum, "TutorialSpikesTickNum", "Number of Tutorial Spike Ticks needed");
    Add(&tutorialTrundleTickNum, "TutorialTrundleTickNum", "Number of Tutorial Trundle Ticks needed");
    Add(&tutorialDashTickNum, "TutorialDashTickNum", "Number of Tutorial Dash Ticks needed");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&adTextProbability, "AdTextProbability", "Probability of displaying an adtext on loading");
    Add(&advertMinPlayerLevel, "AdvertMinPlayerLevel", "Minumum player level before adverts are displayed");
    Add(&advertDisplayDelaySuccess, "AdvertDisplayDelaySuccess", "Minimum delay before an advert can be displayed after a game success event");
    Add(&advertDisplayDelay, "AdvertDisplayDelay", "Minimum delay before an advert can be displayed arbitrarily");
    Add(&advertDisplayShopTriggers, "AdvertDisplayShopTriggers", "Number of purchases required to trigger a game success event");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&heartProbability, "HeartProbability", "Probability of a heart spawning, default 50 (in 1000)");
    Add(&freeBoostProbability, "FreeBoostProbability", "Probability of a free boost spawning, default 50 (in 1000)");
    Add(&specialStickerProbability, "SpecialStickerProbability", "Probability of a special sticker default 40/1000");
    Add(&specialSticker2Probability, "SpecialSticker2Probability", "Probability of a special sticker 5/1000");
    Add(&specialSticker3Probability, "SpecialSticker3Probability", "Probability of a special sticker 2/1000");
    Add(&specialSticker4Probability, "SpecialSticker4Probability", "Probability of a special sticker 1/1000");
    Add(&saveMeHeartAdverts, "SaveMeHeartAdverts", "Are Save me hearts enabled or not");
}

inline CommerceConfig::CommerceConfig() {
    costumePrice[0][0] = 0;
    costumePrice[0][1] = 0;
    costumePrice[0][2] = 0;
    costumePrice[1][0] = 250;
    costumePrice[1][1] = 125;
    costumePrice[1][2] = 125;
    costumePrice[2][0] = 250;
    costumePrice[2][1] = 750;
    costumePrice[2][2] = 1500;
    costumePrice[3][0] = 2500;
    costumePrice[3][1] = 250;
    costumePrice[3][2] = 2250;
    costumePrice[4][0] = 2000;
    costumePrice[4][1] = 5000;
    costumePrice[4][2] = 3000;
    costumePrice[5][0] = 3000;
    costumePrice[5][1] = 10000;
    costumePrice[5][2] = 17000;
    costumePrice[6][0] = 40000;
    costumePrice[6][1] = 25000;
    costumePrice[6][2] = 25000;
    costumePrice[7][0] = 50000;
    costumePrice[7][1] = 100000;
    costumePrice[7][2] = 50000;
    costumePrice[8][0] = 100000;
    costumePrice[8][1] = 245000;
    costumePrice[8][2] = 5000;
    costumePrice[9][0] = 1;
    costumePrice[9][1] = 1;
    costumePrice[9][2] = 1;
    costumePrice[10][0] = 1;
    costumePrice[10][1] = 1;
    costumePrice[10][2] = 1;
    costumePrice[11][0] = 1;
    costumePrice[11][1] = 1;
    costumePrice[11][2] = 1;
    costumePrice[12][0] = 1;
    costumePrice[12][1] = 1;
    costumePrice[12][2] = 1;
    specialPrice[0] = 500;
    specialPrice[1] = 500;
    specialPrice[2] = 125;
    specialPrice[3] = 250;
    specialPrice[4] = 1000;
    specialPrice[5] = 750;
    specialPrice[6] = 500;
    upgradePrice[0] = 1000;
    upgradePrice[1] = 3000;
    upgradePrice[2] = 10000;
    upgradePrice[3] = 30000;
    upgradePrice[4] = 75000;
    shieldPriceEasyPrefab = 10;
    shieldPriceNormal = 150;
    skipCostInitial = 1000;
    skipCostMax = 10000;
    skipCostStep = 250;
    followTwitterReward = 500;
    facebookReward = 500;
    websiteReward = 500;
    luckyChestPrice[0] = 500;
    luckyChestPrice[1] = 2500;
    nessieTokensNeeded = 1500;
    wolfTokensNeeded = 50;
    promoHeartsMultiplier = 1.0f;

    AddHeading("////////////  COSTUME COST  //////////////////////////////////////////");
    Add(&costumePrice[0][0], "Costume00Part0Cost", "Costume 0 part 0 cost in bubbles");
    Add(&costumePrice[0][1], "Costume00Part1Cost", "Costume 0 part 1 cost in bubbles");
    Add(&costumePrice[0][2], "Costume00Part2Cost", "Costume 0 part 2 cost in bubbles");
    Add(&costumePrice[1][0], "Costume01Part0Cost", "Costume 1 part 0 cost in bubbles");
    Add(&costumePrice[1][1], "Costume01Part1Cost", "Costume 1 part 1 cost in bubbles");
    Add(&costumePrice[1][2], "Costume01Part2Cost", "Costume 1 part 2 cost in bubbles");
    Add(&costumePrice[2][0], "Costume02Part0Cost", "Costume 2 part 0 cost in bubbles");
    Add(&costumePrice[2][1], "Costume02Part1Cost", "Costume 2 part 1 cost in bubbles");
    Add(&costumePrice[2][2], "Costume02Part2Cost", "Costume 2 part 2 cost in bubbles");
    Add(&costumePrice[3][0], "Costume03Part0Cost", "Costume 3 part 0 cost in bubbles");
    Add(&costumePrice[3][1], "Costume03Part1Cost", "Costume 3 part 1 cost in bubbles");
    Add(&costumePrice[3][2], "Costume03Part2Cost", "Costume 3 part 2 cost in bubbles");
    Add(&costumePrice[4][0], "Costume04Part0Cost", "Costume 4 part 0 cost in bubbles");
    Add(&costumePrice[4][1], "Costume04Part1Cost", "Costume 4 part 1 cost in bubbles");
    Add(&costumePrice[4][2], "Costume04Part2Cost", "Costume 4 part 2 cost in bubbles");
    Add(&costumePrice[5][0], "Costume05Part0Cost", "Costume 5 part 0 cost in bubbles");
    Add(&costumePrice[5][1], "Costume05Part1Cost", "Costume 5 part 1 cost in bubbles");
    Add(&costumePrice[5][2], "Costume05Part2Cost", "Costume 5 part 2 cost in bubbles");
    Add(&costumePrice[6][0], "Costume06Part0Cost", "Costume 6 part 0 cost in bubbles");
    Add(&costumePrice[6][1], "Costume06Part1Cost", "Costume 6 part 1 cost in bubbles");
    Add(&costumePrice[6][2], "Costume06Part2Cost", "Costume 6 part 2 cost in bubbles");
    Add(&costumePrice[7][0], "Costume07Part0Cost", "Costume 7 part 0 cost in bubbles");
    Add(&costumePrice[7][1], "Costume07Part1Cost", "Costume 7 part 1 cost in bubbles");
    Add(&costumePrice[7][2], "Costume07Part2Cost", "Costume 7 part 2 cost in bubbles");
    Add(&costumePrice[8][0], "Costume08Part0Cost", "Costume 8 part 0 cost in bubbles");
    Add(&costumePrice[8][1], "Costume08Part1Cost", "Costume 8 part 1 cost in bubbles");
    Add(&costumePrice[8][2], "Costume08Part2Cost", "Costume 8 part 2 cost in bubbles");
    AddHeading("////////////  SPECIALS COST  /////////////////////////////////////////");
    Add(&specialPrice[0], "SpecialCostMultiplier", "Cost in bubbles for multiplier");
    Add(&specialPrice[1], "SpecialCostShield", "Cost in bubbles for auto shield");
    Add(&specialPrice[2], "SpecialCostHeadStart", "Cost in bubbles for headstart (avalonia)");
    Add(&specialPrice[3], "SpecialCostMegaHeadStart", "Cost in bubbles for headstart (canyons)");
    Add(&specialPrice[4], "SpecialCostBlueBubbles", "Cost in bubbles for blue bubble boost");
    Add(&specialPrice[5], "SpecialCostMorePrizes", "Cost in bubbles for prize bubble boost");
    Add(&specialPrice[6], "SpecialCostMissileJammer", "Cost in bubbles for missile jammer");
    AddHeading("///////////  UPGRADE COST  ///////////////////////////////////////////");
    Add(&upgradePrice[0], "UpgradeCost1", "Cost in bubbles for 1st Upgrade");
    Add(&upgradePrice[1], "UpgradeCost2", "Cost in bubbles for 2nd Upgrade");
    Add(&upgradePrice[2], "UpgradeCost3", "Cost in bubbles for 3rd Upgrade");
    Add(&upgradePrice[3], "UpgradeCost4", "Cost in bubbles for 4th Upgrade");
    Add(&upgradePrice[4], "UpgradeCost5", "Cost in bubbles for 5th Upgrade");
    AddHeading("///////////  FREE REWARD  ///////////////////////////////////////////");
    Add(&followTwitterReward, "FollowTwitterReward", "Free Stuff: Twitter Reward in bubbles");
    Add(&facebookReward, "FacebookReward", "Free Stuff: Facebook like rewrd in bubbles");
    Add(&websiteReward, "WebsiteReward", "Free Stuff: website visit");
    AddHeading("///////////   SHIELD COST   //////////////////////////////////////////");
    Add(&shieldPriceEasyPrefab, "SpecialCostShieldEasyPrefab", "Cost in bubbles for 1st shield in easy prefab");
    Add(&shieldPriceNormal, "SpecialCostShieldNormal", "Cost in bubbles for normal shield");
    AddHeading("//////////    SKIP COST     //////////////////////////////////////////");
    Add(&skipCostInitial, "SkipCostInitial", "Initial cost to skip mission");
    Add(&skipCostMax, "SkipCostMax", "Maximum cost to skip mission");
    Add(&skipCostStep, "SkipCostStep", "Skip cost increase step");
    AddHeading("//////////    LUCKY CHEST BUBBLE COST     ////////////////////////////");
    Add(&luckyChestPrice[0], "LuckyChest01Cost", "Cost of first lucky chest in shop");
    Add(&luckyChestPrice[1], "LuckyChest02Cost", "Cost of 2nd lucky chest in shop");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&nessieTokensNeeded, "NessieTokensNeeded", "Number of Aviator tokens needed");
    Add(&wolfTokensNeeded, "WolfTokensNeeded", "Number of Wolf tokens needed");
    AddHeading("//////////////////////////////////////////////////////////////////////");
    Add(&promoHeartsMultiplier, "PromoHeartsMultiplier", "Promotional heart multiplier, default 1.0 (e.g. 1.2 = 20% increase)");
    AddHeading("//////////////////////////////////////////////////////////////////////");
}

inline FrontEnd::Config::Config()
    : cameraPos(0.0f, 0.7f, 1.75f), cameraFocus(0.0f, 0.8f, 0.0f), cameraFovY(70.0f),
      cameraMenuPos(0.0f, 0.7f, 1.75f), cameraMenuFocus(0.0f, 0.8f, 0.0f), cameraMenuFovY(70.0f),
      cameraChestPos(0.0f, 0.7f, 1.75f), cameraChestFocus(0.0f, 0.8f, 0.0f), cameraChestFovY(70.0f),
      cameraShoppitPos(0.0f, 0.7f, 1.75f), cameraShoppitFocus(0.0f, 0.8f, 0.0f), cameraShoppitFovY(70.0f),
      cameraIntroTime(5.0f), cameraIntroPos(0.0f, 0.7f, 1.75f), cameraIntroFocus(0.0f, 0.8f, 0.0f),
      cameraIntroFovY(70.0f), podPosition(0.0f, 11.55f, -10.0f), podRotate(-50.0f) {
    Add(&cameraPos, "CameraPos", "Camera position for FE scene");
    Add(&cameraFocus, "CameraFocus", "Camera focus position for FE scene");
    Add(&cameraFovY, "CameraFovY", "Camera field of view Y for FE scene");
    Add(&cameraMenuPos, "CameraMenuPos", "Camera position for FE menu scene");
    Add(&cameraMenuFocus, "CameraMenuFocus", "Camera focus position for FE menu scene");
    Add(&cameraMenuFovY, "CameraMenuFovY", "Camera field of view Y for FE menu scene");
    Add(&cameraChestPos, "CameraChestPos", "Camera position for FE chest scene");
    Add(&cameraChestFocus, "CameraChestFocus", "Camera focus position for FE chest scene");
    Add(&cameraChestFovY, "CameraChestFovY", "Camera field of view Y for FE chest scene");
    Add(&cameraShoppitPos, "CameraShoppitPos", "Camera position for FE shoppit scene");
    Add(&cameraShoppitFocus, "CameraShoppitFocus", "Camera focus position for FE shoppit scene");
    Add(&cameraShoppitFovY, "CameraShoppitFovY", "Camera field of view Y for FE shoppit scene");
    Add(&cameraIntroTime, "CameraIntroTime", "Camera intro lerp time in seconds");
    Add(&cameraIntroPos, "CameraIntroPos", "Camera position at start of intro sequence");
    Add(&cameraIntroFocus, "CameraIntroFocus", "Camera focus at start of intro sequence");
    Add(&cameraIntroFovY, "CameraIntroFovY", "Camera field of view Y at start of intro sequence");
    Add(&podPosition, "PodPosition", "Pod scene position");
    Add(&podRotate, "PodRotate", "Pod scene rotation in degrees");
}
