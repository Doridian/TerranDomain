// Rows of dbobjects that the computer player knows by their numbers
// (EEUnitClass::mIndex). The names are ours, after the rows'.
#ifndef EE_UNITCLASSROWS_H
#define EE_UNITCLASSROWS_H

enum {
    kPriest = 1,
    kCitizen = 32,
    kBarracks = 34,
    kTownCenter = 35,
    kDock = 36,
    kHouse = 37,
    kTemple = 39,
    kCapitol = 41,
    kFarm = 42,
    kSettlement = 43,
    kGate = 46,
    kGuardTower = 47,
    kGranary = 52,
    kArcheryRange = 54,
    kUniversity = 60,
    kHospital = 62,
    kSiegeFactory = 63,
    kStable = 64,
    kNavalYard = 65,
    kAirport = 66,
    kMissileBase = 67,
    kTankFactory = 68,
    kCyberFactory = 69,
    kFishingBoatStone = 108,
    kFishingBoatBronze = 109,
    kTransportCopper = 110,
    kTransportBronze = 111,
    kTransportImperial = 112,
    kTransportAtomic = 113,
    kTransportGargantua = 114,
    kAircraftCarrier1 = 126,
    kAircraftCarrier2 = 127,
    kAntiAirGun = 145,
    kAntiAirMissile = 147,
    kCruiser = 163,
    kHeroStone = 165,
    kHurricane = 182,
    kFishingBoatModern = 211,
    kProphet = 216,
    kForage = 55,
    kPathPoint = 223,
    kWaypoint = 260,
    kTransportStone = 313,
    kEagle = 327,
    kVolcano = 366,
    kTransportHelicopter = 376,
    kNavalMine = 386,
    kFemaleCitizen = 480,
    kTeleporter = 787,                  // The Art of Conquest's
    kRoyalCuirassier = 236,
    kFlamingSimpleBowman = 726,
    kFlamingCompositeBow = 729,
    kFlamingLongBow = 733,
    kMissileBaseOfPower = 749,
    kBaseMissile = 750,
    kFlyingBoat = 731,
    kPriestTower = 752,
    kAntiMissileBattery = 741,
    kSpaceCarrier = 755,
    kSpaceFighter = 758,
    kMarket = 801,
    kPlanetaryFighter = 816,
    kRoboticFarm = 826,
    kCyberLaboratory = 586,
    kAntiMatterStorm = 660,
    kSpaceDock = 728,                   // these are The Art of Conquest's
    kSpaceTransport = 756,
    kSpaceTower = 765,
    kSpaceWall = 766,
    kSpaceGate = 767,
    kMissileTower = 768,
    kSpaceTurret = 770,
    kSpaceStation = 799
};

#ifdef PORT
enum { kFamilyMedievalFieldWeapon = 39, kFamilySpaceFighter = 57 };      // dbfamily, The Art of Conquest's (our name)

// Its teleporter is a fortress that sends what is in it to any place its player sees, for power (our names)
enum {
    kTeleportPower = 100,               // for all that it holds; also the least it starts with
    kTeleportSound = 498,
    kTeleportEffect = 180
};
#endif

#endif
