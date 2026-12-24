#pragma once
#include "inc/natives.h"
#include "inc/types.h"
#include "inc/enums.h"
#include "inc/main.h"
#include <vector>
#include <cstdio>

namespace BankHeistMod {
    struct Vec3 { float x, y, z; };

    struct BankPedDef {
        int zoneId;
        Hash model;
        float x, y, z, heading;
        bool isGuard;
        const char* weapon;
    };

    static const BankPedDef kAllBankPeds[] = {
        // Zone 0: Fleeca Legion Square (bank1: 146.5, -1044.7, 29.3)
        {0, (Hash)988062523, 149.4101f, -1042.149f, 29.36799f, -9.420891f, false, nullptr},
        {0, (Hash)-1371020112, 148.0659f, -1041.597f, 29.36793f, -11.20844f, false, nullptr},
        {0, (Hash)1055701597, 149.8943f, -1040.514f, 29.37672f, 171.2393f, false, nullptr},
        {0, (Hash)1264851357, 148.5797f, -1039.773f, 29.38073f, 163.7728f, false, nullptr},
        {0, (Hash)466359675, 150.0795f, -1039.743f, 29.37095f, 169.9992f, false, nullptr},
        {0, (Hash)355916122, 148.9405f, -1038.968f, 29.36792f, 170.0f, false, nullptr},
        {0, (Hash)1939545845, 144.5255f, -1043.747f, 29.36793f, 79.0338f, true, "WEAPON_CARBINERIFLE"},

        // Zone 1: Fleeca Lifeinvader / Del Perro (bank2: -1212.0, -335.8, 37.7)
        {1, (Hash)-1371020112, -1213.261f, -332.6606f, 37.78089f, 40.36245f, false, nullptr},
        {1, (Hash)1669696074, -1190.484f, -320.1141f, 37.65354f, -143.4855f, false, nullptr},
        {1, (Hash)-839953400, -1189.157f, -325.6463f, 37.59135f, 33.01944f, false, nullptr},
        {1, (Hash)1669696074, -1189.201f, -327.0997f, 37.58179f, -8.980601f, false, nullptr},
        {1, (Hash)-85696186, -1214.374f, -331.3278f, 37.79405f, -131.9983f, false, nullptr},
        {1, (Hash)-771835772, -1212.887f, -330.5599f, 37.79062f, -143.9994f, false, nullptr},
        {1, (Hash)2114544056, -1213.535f, -329.4988f, 37.78091f, -143.9979f, false, nullptr},
        {1, (Hash)-1047300121, -1217.031f, -326.536f, 37.64293f, -0.1159894f, false, nullptr},
        {1, (Hash)1939545845, -1214.063f, -336.6935f, 37.78089f, 122.0174f, true, "WEAPON_PISTOL"},
        {1, (Hash)1939545845, -1189.751f, -321.0299f, 37.63857f, 46.34759f, true, "WEAPON_PISTOL"},
        {1, (Hash)1939545845, -1198.468f, -337.5182f, 37.62231f, 68.01888f, true, "WEAPON_CARBINERIFLE"},
        {1, (Hash)1939545845, -1190.821f, -329.3394f, 37.68494f, -40.99414f, true, "WEAPON_PISTOL"},
        {1, (Hash)1939545845, -1211.9f, -332.1507f, 37.78095f, 22.00022f, true, "WEAPON_PISTOL"},
        {1, (Hash)1939545845, -1199.596f, -337.0439f, 37.6432f, -104.0598f, true, "WEAPON_PISTOL"},

        // Zone 2: Fleeca Great Ocean Hwy (bank3: -2957.8, 480.9, 15.7)
        {2, (Hash)-839953400, -2942.93f, 487.0908f, 15.25334f, -173.2641f, false, nullptr},
        {2, (Hash)-1782092083, -2940.757f, 482.016f, 15.23938f, -116.9786f, false, nullptr},
        {2, (Hash)-1782092083, -2947.375f, 492.4921f, 15.30523f, 74.01962f, false, nullptr},
        {2, (Hash)-1022961931, -2942.072f, 488.5805f, 15.24854f, 157.6248f, false, nullptr},
        {2, (Hash)-1395868234, -2941.265f, 487.2017f, 15.24405f, 103.888f, false, nullptr},
        {2, (Hash)-1280051738, -2947.667f, 484.9195f, 15.45723f, -84.48048f, false, nullptr},
        {2, (Hash)1939545845, -2939.928f, 481.567f, 15.23885f, 80.04952f, true, "WEAPON_CARBINERIFLE"},
        {2, (Hash)1939545845, -2945.64f, 486.8745f, 15.26536f, -48.97877f, true, "WEAPON_PISTOL"},

        // Zone 3: Fleeca Alta / Hawick (bank5: 310.9, -283.0, 54.1)
        {3, (Hash)-1773858377, 314.2899f, -279.0042f, 54.17374f, 164.9563f, false, nullptr},
        {3, (Hash)-1047300121, 312.9689f, -278.3036f, 54.17766f, 161.7343f, false, nullptr},
        {3, (Hash)532905404, 314.6523f, -278.1136f, 54.16468f, 167.7882f, false, nullptr},
        {3, (Hash)-912318012, 312.499f, -280.0052f, 54.16467f, -11.99081f, false, nullptr},
        {3, (Hash)-1280051738, 313.7905f, -280.4984f, 54.16471f, -11.00037f, false, nullptr},
        {3, (Hash)1939545845, 307.9825f, -280.9376f, 54.16462f, -23.13151f, true, "WEAPON_PISTOL"},
        {3, (Hash)1939545845, 317.0876f, -278.9193f, 54.16473f, 72.97449f, true, "WEAPON_CARBINERIFLE"},

        // Zone 4: Fleeca Burton (bank6: -354.0, -53.9, 49.0)
        {4, (Hash)-1395868234, -351.3837f, -51.38329f, 49.0365f, -14.01148f, false, nullptr},
        {4, (Hash)-1371020112, -352.8861f, -50.84177f, 49.03643f, -11.10574f, false, nullptr},
        {4, (Hash)1846684678, -351.0027f, -49.89395f, 49.04628f, 163.9578f, false, nullptr},
        {4, (Hash)933092024, -351.9999f, -48.42704f, 49.03642f, 168.7895f, false, nullptr},
        {4, (Hash)835315305, -352.4219f, -49.44544f, 49.04955f, 170.7326f, false, nullptr},
        {4, (Hash)1939545845, -355.8582f, -53.23232f, 49.03645f, 68.01932f, true, "WEAPON_CARBINERIFLE"},

        // Zone 5: Fleeca Route 68 Harmony (bank9: 1176.7, 2711.7, 38.0)
        {5, (Hash)-1806291497, 1169.047f, 2701.913f, 38.18082f, -13.2539f, false, nullptr},
        {5, (Hash)-1280051738, 1174.581f, 2708.198f, 38.09403f, 152.0974f, false, nullptr},
        {5, (Hash)-912318012, 1176.412f, 2708.373f, 38.0879f, -177.9991f, false, nullptr},
        {5, (Hash)-855671414, 1176.514f, 2706.777f, 38.10123f, 9.001568f, false, nullptr},
        {5, (Hash)-569505431, 1175.108f, 2706.765f, 38.0976f, -1.999988f, false, nullptr},
        {5, (Hash)1939545845, 1177.002f, 2702.947f, 38.17229f, 157.0201f, true, "WEAPON_PISTOL"},
        {5, (Hash)1939545845, 1178.953f, 2711.493f, 38.08789f, -96.96542f, true, "WEAPON_CARBINERIFLE"},

        // Zone 6: Blaine County Savings Paleto Bay (bank4: -105.1, 6476.1, 31.6)
        {6, (Hash)-912318012, -105.7174f, 6470.631f, 31.62671f, 138.8095f, false, nullptr},
        {6, (Hash)-912318012, -112.1362f, 6471.293f, 31.62671f, 131.8342f, false, nullptr},
        {6, (Hash)-912318012, -110.1487f, 6469.168f, 31.62671f, 142.999f, false, nullptr},
        {6, (Hash)-625565461, -110.9956f, 6468.048f, 31.62671f, -21.05469f, false, nullptr},
        {6, (Hash)532905404, -112.2009f, 6468.907f, 31.62671f, -44.44965f, false, nullptr},
        {6, (Hash)-1371020112, -111.0967f, 6469.982f, 31.62671f, 147.2598f, false, nullptr},
        {6, (Hash)68070371, -113.3785f, 6469.88f, 31.62671f, -43.26226f, false, nullptr},
        {6, (Hash)-1806291497, -114.331f, 6468.967f, 31.62671f, -39.96542f, false, nullptr},
        {6, (Hash)-1047300121, -112.8086f, 6468.135f, 31.62671f, -50.99986f, false, nullptr},
        {6, (Hash)-1280051738, -111.5541f, 6467.444f, 31.62671f, -28.00019f, false, nullptr},
        {6, (Hash)-1366884940, -112.1784f, 6466.708f, 31.62671f, -20.00005f, false, nullptr},
        {6, (Hash)-1697435671, -114.9993f, 6468.167f, 31.62671f, -49.00002f, false, nullptr},
        {6, (Hash)826475330, -115.6085f, 6467.711f, 31.62671f, -35.73445f, false, nullptr},
        {6, (Hash)1939545845, -110.6473f, 6460.141f, 31.4824f, 49.01293f, true, "WEAPON_PISTOL"},
        {6, (Hash)1939545845, -116.0737f, 6471.988f, 31.62671f, -135.9795f, true, "WEAPON_CARBINERIFLE"},
        {6, (Hash)1939545845, -104.8902f, 6472.451f, 31.62671f, -130.9616f, true, "WEAPON_PISTOL"},

        // Zone 7: Pacific Standard Vinewood (bank8: 254.0, 222.0, 106.2)
        {7, (Hash)-1395868234, 248.2784f, 211.7165f, 110.283f, -20.17316f, false, nullptr},
        {7, (Hash)-1868718465, 249.0018f, 211.4671f, 110.283f, -9.000059f, false, nullptr},
        {7, (Hash)1482427218, 251.6619f, 223.3058f, 106.2882f, 167.3663f, false, nullptr},
        {7, (Hash)-1371020112, 249.3039f, 224.1641f, 106.2878f, 161.8346f, false, nullptr},
        {7, (Hash)653289389, 241.488f, 227.053f, 106.291f, 176.8012f, false, nullptr},
        {7, (Hash)435429221, 251.6669f, 221.1653f, 106.2866f, -14.07653f, false, nullptr},
        {7, (Hash)534725268, 253.3203f, 220.5986f, 106.2866f, -25.02598f, false, nullptr},
        {7, (Hash)835315305, 243.0585f, 224.2195f, 106.2868f, -20.99994f, false, nullptr},
        {7, (Hash)933092024, 247.9322f, 222.3843f, 106.2868f, -13.20979f, false, nullptr},
        {7, (Hash)1264851357, 246.2174f, 222.7996f, 106.2868f, -19.99998f, false, nullptr},
        {7, (Hash)1939545845, 231.9007f, 211.4996f, 105.4502f, 113.1945f, true, "WEAPON_CARBINERIFLE"},
        {7, (Hash)1939545845, 228.9243f, 217.6133f, 105.55f, 115.8462f, true, "WEAPON_CARBINERIFLE"},
        {7, (Hash)1939545845, 246.6604f, 213.9433f, 106.2868f, -22.9912f, true, "WEAPON_CARBINERIFLE"},
        {7, (Hash)1939545845, 255.3529f, 228.71f, 106.2868f, 158.019f, true, "WEAPON_CARBINERIFLE"},
        {7, (Hash)1939545845, 264.7755f, 219.7084f, 101.6882f, -55.72431f, true, "WEAPON_CARBINERIFLE"},
        {7, (Hash)1939545845, 254.0117f, 225.0682f, 101.8757f, -22.65132f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 255.3409f, 229.0316f, 101.6832f, 158.0204f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 260.9296f, 215.3524f, 101.6834f, 74.02953f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 236.6758f, 226.8557f, 106.2868f, 161.0195f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 257.9634f, 206.4228f, 106.2832f, -109.5636f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 262.4814f, 204.9539f, 106.2832f, 79.01887f, true, "WEAPON_PISTOL"},
        {7, (Hash)1939545845, 252.232f, 212.3152f, 106.2868f, -18.9803f, true, "WEAPON_PISTOL"},

        // Zone 8: Gang Deal 1 - Elysian Island (gang1: 573.4, -1246.8, 9.8)
        {8, (Hash)1746653202, 573.4949f, -1246.888f, 9.825044f, 92.00001f, true, "WEAPON_VINTAGEPISTOL"},
        {8, (Hash)663522487, 577.0018f, -1249.498f, 9.818331f, 79.85332f, true, "WEAPON_APPISTOL"},
        {8, (Hash)663522487, 579.6207f, -1244.464f, 9.832974f, 24.59881f, true, "WEAPON_MICROSMG"},
        {8, (Hash)832784782, 579.2343f, -1243.601f, 9.83544f, -140.9998f, true, "WEAPON_MICROSMG"},
        {8, (Hash)846439045, 574.0648f, -1247.478f, 9.823401f, 73.99958f, true, "WEAPON_HEAVYSHOTGUN"},
        {8, (Hash)-1773333796, 582.9121f, -1258.215f, 9.666625f, -100.1457f, true, "WEAPON_ADVANCEDRIFLE"},

        // Zone 9: Gang Deal 2 - Chiliad (gang2: 2257.5, 5606.1, 54.0)
        {9, (Hash)-1806291497, 2232.446f, 5611.654f, 54.91779f, -141.3861f, true, "WEAPON_SAWNOFFSHOTGUN"},
        {9, (Hash)-681546704, 2259.728f, 5607.834f, 54.30123f, -69.53836f, true, "WEAPON_COMPACTRIFLE"},
        {9, (Hash)832784782, 2260.565f, 5607.969f, 54.38867f, 96.31355f, true, "WEAPON_MACHINEPISTOL"},
        {9, (Hash)-39239064, 2257.557f, 5606.189f, 54.00574f, 72.67356f, true, "WEAPON_VINTAGEPISTOL"},
        {9, (Hash)-984709238, 2280.449f, 5623.979f, 56.8069f, 114.4878f, true, "WEAPON_SNIPERRIFLE"},

        // Zone 10: Gang Deal 3 - Sandy Airfield (gang3: 1388.7, 3001.9, 40.5)
        {10, (Hash)-236444766, 1388.709f, 3001.955f, 40.55408f, -101.9978f, true, "WEAPON_MICROSMG"},
        {10, (Hash)62440720, 1389.157f, 3002.577f, 40.55414f, -132.1545f, true, "WEAPON_PISTOL50"},
        {10, (Hash)-1561829034, 1386.725f, 2999.082f, 40.55472f, -72.87914f, true, "WEAPON_ASSAULTRIFLE"},
        {10, (Hash)653210662, 1413.023f, 2984.976f, 40.9127f, -170.9996f, true, "WEAPON_ASSAULTRIFLE"},
        {10, (Hash)1329576454, 1412.947f, 2983.928f, 40.88044f, -5.999997f, true, "WEAPON_ASSAULTRIFLE"}
    };

    static const Vec3 kZoneCenters[11] = {
        {146.5069f, -1044.736f, 29.3778f},   // 0: Bank 1
        {-1212.024f, -335.8223f, 37.7908f},  // 1: Bank 2
        {-2957.849f, 480.912f, 15.7068f},    // 2: Bank 3
        {310.9224f, -283.0847f, 54.1745f},   // 3: Bank 5
        {-354.0839f, -53.9962f, 49.0463f},   // 4: Bank 6
        {1176.7369f, 2711.7686f, 38.0978f},  // 5: Bank 9
        {-105.1686f, 6476.163f, 31.6267f},   // 6: Bank 4 Paleto
        {254.0f, 222.0f, 106.28f},           // 7: Bank 8 Pacific
        {573.4949f, -1246.888f, 9.825044f},  // 8: Gang 1
        {2257.557f, 5606.189f, 54.00574f},   // 9: Gang 2
        {1388.709f, 3001.955f, 40.55408f}    // 10: Gang 3
    };

    static int activeZone = -1;
    static std::vector<Ped> spawnedZonePeds;
    static std::vector<bool> spawnedIsGuard;

    static const Vec3 kSmallBanks[6] = {
        {146.5069f, -1044.736f, 29.3778f}, {-1212.024f, -335.8223f, 37.7908f},
        {-2957.849f, 480.912f, 15.7068f}, {310.9224f, -283.0847f, 54.1745f},
        {-354.0839f, -53.9962f, 49.0463f}, {1176.7369f, 2711.7686f, 38.0978f}
    };
    static const Vec3 kBank4Paleto = {-105.1686f, 6476.163f, 31.6267f};
    static const Vec3 kBank8Pacific = {263.2841f, 214.5726f, 101.6835f};

    static const Vec3 kHideouts[8] = {
        {367.0f, -1249.842f, 32.5091f}, {1394.9197f, 3624.7517f, 35.012f},
        {1210.7454f, 1858.0878f, 78.9115f}, {194.5687f, -3167.472f, 5.7903f},
        {1740.6036f, -1606.967f, 112.4859f}, {-1221.459f, -1232.134f, 11.0277f},
        {102.8724f, 3652.601f, 39.7494f}, {-1929.155f, 1779.1349f, 173.0791f}
    };

    static const Vec3 kATMs[48] = {
        {4.6676f, -919.6797f, 29.5575f}, {-133.3179f, 6366.1626f, 31.4749f},
        {119.4f, -883.9134f, 31.1231f}, {147.1026f, -1034.0f, 29.344f},
        {1172.0083f, 2702.0247f, 38.1751f}, {-2293.807f, 356.955f, 174.6017f},
        {-1304.7777f, -706.0927f, 25.3224f}, {228.4856f, 338.9378f, 105.5435f},
        {356.684f, 173.0257f, 103.0695f}, {-95.3229f, 6455.4717f, 31.4533f},
        {288.3016f, -1282.396f, 29.6531f}, {1686.5155f, 4815.8267f, 42.0094f},
        {1822.524f, 3683.3826f, 34.2767f}, {2564.7678f, 2584.8677f, 38.0831f},
        {-283.2828f, 6225.7256f, 31.4938f}, {1701.5804f, 6426.339f, 32.6378f},
        {-1090.947f, 2708.095f, 18.9807f}, {2559.211f, 350.9629f, 108.6216f},
        {1077.7405f, -776.0435f, 58.2249f}, {-1109.406f, -1690.68f, 4.375f},
        {-3143.93f, 1127.421f, 20.8543f}, {295.0431f, -895.0004f, 29.1946f},
        {-821.2944f, -1082.547f, 11.1324f}, {-387.0173f, 6045.6973f, 31.5001f},
        {24.3265f, -946.5139f, 29.3576f}, {288.6471f, -1256.855f, 29.4408f},
        {112.5635f, -777.0719f, 31.4275f}, {112.7695f, -818.9393f, 31.3381f},
        {526.7547f, -160.7446f, 57.0789f}, {33.2201f, -1347.892f, 29.497f},
        {-1204.264f, -324.8841f, 37.8445f}, {-2958.094f, 488.8885f, 15.4687f},
        {-3044.081f, 594.9268f, 7.7367f}, {-3041.059f, 592.983f, 7.9089f},
        {-3240.787f, 997.2371f, 12.5404f}, {-3241.069f, 1008.5649f, 12.8307f},
        {380.8589f, 323.7239f, 103.5664f}, {2682.7166f, 3286.7559f, 55.2411f},
        {1967.9073f, 3743.9834f, 32.3437f}, {1735.3347f, 6410.649f, 35.0372f},
        {540.2448f, 2670.7563f, 42.1565f}, {-1827.007f, 785.1461f, 138.2971f},
        {1154.0983f, -326.7986f, 69.2051f}, {-56.7436f, -1752.252f, 29.421f},
        {-1570.833f, -546.6259f, 34.9565f}, {-29.4917f, -725.4241f, 44.2409f},
        {-526.2795f, -1222.397f, 18.455f}, {1702.5709f, 4932.908f, 42.0637f}
    };

    static bool initialized = false;
    static bool recentRobbery = false;
    static bool robbedBank = false;
    static bool isLester = false;
    static int bankMoney = 0;
    static int timerCounter = 0;
    static const int kTimerTarget = 100000;

    inline float Dist(Vector3 a, Vec3 b) {
        return GAMEPLAY::GET_DISTANCE_BETWEEN_COORDS(a.x, a.y, a.z, b.x, b.y, b.z, true);
    }

    inline void Notify(const char* text) {
        UI::_SET_NOTIFICATION_TEXT_ENTRY((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DRAW_NOTIFICATION(FALSE, TRUE);
    }

    inline void ShowHelp(const char* text) {
        UI::_SET_TEXT_COMPONENT_FORMAT((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)text);
        UI::_DISPLAY_HELP_TEXT_FROM_STRING_LABEL(0, FALSE, TRUE, -1);
    }

    inline void AddPlayerCash(Ped ped, int amount) {
        Hash model = ENTITY::GET_ENTITY_MODEL(ped);
        Hash stat = GAMEPLAY::GET_HASH_KEY((char*)"SP0_TOTAL_CASH");
        if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_one")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP1_TOTAL_CASH");
        else if (model == GAMEPLAY::GET_HASH_KEY((char*)"player_two")) stat = GAMEPLAY::GET_HASH_KEY((char*)"SP2_TOTAL_CASH");
        int cash = 0;
        STATS::STAT_GET_INT(stat, &cash, -1);
        STATS::STAT_SET_INT(stat, cash + amount, TRUE);
    }

    inline void ClearZonePeds() {
        for (size_t i = 0; i < spawnedZonePeds.size(); i++) {
            Ped p = spawnedZonePeds[i];
            if (ENTITY::DOES_ENTITY_EXIST(p)) {
                ENTITY::SET_ENTITY_AS_MISSION_ENTITY(p, TRUE, TRUE);
                PED::DELETE_PED(&p);
            }
        }
        spawnedZonePeds.clear();
        spawnedIsGuard.clear();
        activeZone = -1;
    }

    inline void SpawnZonePeds(int zoneId) {
        ClearZonePeds();
        activeZone = zoneId;
        int totalDefs = (int)(sizeof(kAllBankPeds) / sizeof(kAllBankPeds[0]));
        for (int i = 0; i < totalDefs; i++) {
            if (kAllBankPeds[i].zoneId == zoneId) {
                Hash m = kAllBankPeds[i].model;
                STREAMING::REQUEST_MODEL(m);
                int tries = 0;
                while (!STREAMING::HAS_MODEL_LOADED(m) && tries < 25) {
                    scriptWait(10);
                    tries++;
                }
                if (STREAMING::HAS_MODEL_LOADED(m)) {
                    Ped p = PED::CREATE_PED(4, m, kAllBankPeds[i].x, kAllBankPeds[i].y, kAllBankPeds[i].z - 1.0f, kAllBankPeds[i].heading, FALSE, TRUE);
                    if (ENTITY::DOES_ENTITY_EXIST(p)) {
                        if (kAllBankPeds[i].isGuard && kAllBankPeds[i].weapon != nullptr) {
                            WEAPON::GIVE_WEAPON_TO_PED(p, GAMEPLAY::GET_HASH_KEY((char*)kAllBankPeds[i].weapon), 400, TRUE, TRUE);
                            PED::SET_PED_COMBAT_ATTRIBUTES(p, 46, TRUE);
                        } else {
                            AI::TASK_STAND_STILL(p, -1);
                        }
                        spawnedZonePeds.push_back(p);
                        spawnedIsGuard.push_back(kAllBankPeds[i].isGuard);
                    }
                    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(m);
                }
            }
        }
    }

    inline void AggroZoneGuards(Ped targetPed) {
        for (size_t i = 0; i < spawnedZonePeds.size(); i++) {
            if (spawnedIsGuard[i] && ENTITY::DOES_ENTITY_EXIST(spawnedZonePeds[i]) && !ENTITY::IS_ENTITY_DEAD(spawnedZonePeds[i])) {
                AI::TASK_COMBAT_PED(spawnedZonePeds[i], targetPed, 0, 16);
            }
        }
    }

    inline Blip CreateBlipHelper(Vec3 pos, int sprite, int color, const char* name) {
        Blip b = UI::ADD_BLIP_FOR_COORD(pos.x, pos.y, pos.z);
        UI::SET_BLIP_SPRITE(b, sprite);
        UI::SET_BLIP_COLOUR(b, color);
        UI::SET_BLIP_AS_SHORT_RANGE(b, TRUE);
        UI::BEGIN_TEXT_COMMAND_SET_BLIP_NAME((char*)"STRING");
        UI::_ADD_TEXT_COMPONENT_STRING((char*)name);
        UI::END_TEXT_COMMAND_SET_BLIP_NAME(b);
        return b;
    }

    inline void Init() {
        if (initialized) return;
        STREAMING::REMOVE_IPL((char*)"DT1_03_Gr_Closed");
        STREAMING::REMOVE_IPL((char*)"v_tunnel_hole_swap");
        STREAMING::REQUEST_IPL((char*)"finbank");
        STREAMING::REQUEST_IPL((char*)"v_tunnel_hole");

        for (int i = 0; i < 6; i++) CreateBlipHelper(kSmallBanks[i], 431, 2, "Bank");
        CreateBlipHelper(kBank4Paleto, 304, 2, "Large Bank");
        CreateBlipHelper({232.9184f, 215.5641f, 106.2867f}, 304, 2, "Large Bank");
        CreateBlipHelper({6.7978f, -710.2964f, 45.973f}, 304, 2, "Large Bank");

        for (int i = 0; i < 48; i++) CreateBlipHelper(kATMs[i], 108, 2, "ATM");
        for (int i = 0; i < 8; i++) CreateBlipHelper(kHideouts[i], 417, 2, "Hideout");

        initialized = true;
    }

    inline bool IsPlayerAtAnyActionPoint(Vector3 pos) {
        if (Dist(pos, {5.7511f, -708.2268f, 45.9731f}) < 1.5f) return true;
        if (Dist(pos, {5.9261f, -708.3759f, 16.131f}) < 1.5f) return true;
        for (int i = 0; i < 8; i++) if (Dist(pos, kHideouts[i]) < 1.5f) return true;
        for (int i = 0; i < 48; i++) if (Dist(pos, kATMs[i]) < 1.3f) return true;
        for (int i = 0; i < 6; i++) if (Dist(pos, kSmallBanks[i]) < 1.4f) return true;
        if (Dist(pos, kBank4Paleto) < 1.4f || Dist(pos, kBank8Pacific) < 1.4f) return true;
        return false;
    }

    inline void Tick(bool f5Triggered) {
        Init();
        Player player = PLAYER::PLAYER_ID();
        Ped ped = PLAYER::PLAYER_PED_ID();
        if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;

        if (ENTITY::IS_ENTITY_DEAD(ped)) {
            ClearZonePeds();
            recentRobbery = false;
            robbedBank = false;
            bankMoney = 0;
            return;
        }

        Vector3 pos = ENTITY::GET_ENTITY_COORDS(ped, TRUE);

        if (activeZone != -1) {
            if (Dist(pos, kZoneCenters[activeZone]) > 85.0f) {
                ClearZonePeds();
            }
        }
        if (activeZone == -1) {
            for (int z = 0; z < 11; z++) {
                if (Dist(pos, kZoneCenters[z]) < 65.0f) {
                    SpawnZonePeds(z);
                    break;
                }
            }
        }

        if (recentRobbery) {
            if (PLAYER::GET_PLAYER_WANTED_LEVEL(player) == 0) {
                timerCounter += 12;
                if (timerCounter >= kTimerTarget) {
                    recentRobbery = false;
                    Notify("Your arrest warrant has expired. Free to rob again.");
                }
            }
        }

        bool triggerPressed = (CONTROLS::IS_CONTROL_JUST_PRESSED(2, 232) != FALSE) || f5Triggered;

        if (Dist(pos, {-111.2762f, 6462.343f, 31.6408f}) < 0.8f) {
            ENTITY::SET_ENTITY_COORDS(ped, -109.3941f, 6464.2725f, 31.6267f, FALSE, FALSE, FALSE, TRUE);
        }
        if (Dist(pos, {-110.3022f, 6463.4f, 31.6267f}) < 0.8f) {
            ENTITY::SET_ENTITY_COORDS(ped, -111.9744f, 6461.5933f, 31.487f, FALSE, FALSE, FALSE, TRUE);
        }

        Vec3 udFront = {5.7511f, -708.2268f, 45.9731f};
        Vec3 udVault = {5.9261f, -708.3759f, 16.131f};
        if (Dist(pos, udFront) < 1.5f) {
            GRAPHICS::DRAW_MARKER(0, udFront.x, udFront.y, udFront.z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 255,255,0,180, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
            ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de vao ham Union Depository");
            if (triggerPressed && !recentRobbery) {
                CAM::DO_SCREEN_FADE_OUT(500);
                scriptWait(1000);
                PLAYER::SET_PLAYER_WANTED_LEVEL(player, 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                ENTITY::SET_ENTITY_COORDS(ped, 6.7535f, -705.8856f, 16.131f, FALSE, FALSE, FALSE, TRUE);
                CAM::DO_SCREEN_FADE_IN(500);
            }
        }
        if (Dist(pos, udVault) < 1.5f) {
            GRAPHICS::DRAW_MARKER(0, udVault.x, udVault.y, udVault.z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 255,255,0,180, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
            ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de thoat ham Union Depository");
            if (triggerPressed) {
                CAM::DO_SCREEN_FADE_OUT(500);
                scriptWait(1000);
                PLAYER::SET_PLAYER_WANTED_LEVEL(player, 5, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                ENTITY::SET_ENTITY_COORDS(ped, 6.7978f, -710.2964f, 45.973f, FALSE, FALSE, FALSE, TRUE);
                CAM::DO_SCREEN_FADE_IN(500);
            }
        }

        for (int i = 0; i < 8; i++) {
            if (Dist(pos, kHideouts[i]) < 25.0f) {
                GRAPHICS::DRAW_MARKER(0, kHideouts[i].x, kHideouts[i].y, kHideouts[i].z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 255,255,0,180, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
            }
            if (Dist(pos, kHideouts[i]) < 1.5f) {
                ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de vao diem an nau");
                if (triggerPressed) {
                    if (PLAYER::GET_PLAYER_WANTED_LEVEL(player) == 0 && !recentRobbery && !robbedBank) {
                        Notify("Ban chua can vao diem an nau!");
                    } else if (PLAYER::GET_PLAYER_WANTED_LEVEL(player) == 0) {
                        CAM::DO_SCREEN_FADE_OUT(500);
                        scriptWait(1000);
                        isLester = false;
                        recentRobbery = false;
                        timerCounter = 0;
                        TIME::ADD_TO_CLOCK_TIME(8, 0, 0);
                        ENTITY::SET_ENTITY_HEALTH(ped, 200);
                        CAM::DO_SCREEN_FADE_IN(500);
                        Notify("Da xoa dau vet khoi ho so LSPD.");
                        if (robbedBank) {
                            robbedBank = false;
                            PED::SET_PED_COMPONENT_VARIATION(ped, 9, 0, 0, 0);
                            AddPlayerCash(ped, bankMoney);
                            char msg[128];
                            std::snprintf(msg, sizeof(msg), "Da rua tien cuop thanh cong: ~g~$%d", bankMoney);
                            Notify(msg);
                            bankMoney = 0;
                        }
                    } else {
                        Notify("~r~Hay cat duoi canh sat truoc khi vao diem an nau!");
                    }
                }
            }
        }

        for (int i = 0; i < 48; i++) {
            if (Dist(pos, kATMs[i]) < 15.0f) {
                GRAPHICS::DRAW_MARKER(0, kATMs[i].x, kATMs[i].y, kATMs[i].z, 0,0,0, 0,0,0, 0.8f,0.8f,0.8f, 0,120,255,160, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
            }
            if (Dist(pos, kATMs[i]) < 1.3f) {
                ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de cuop ATM");
                if (triggerPressed && !recentRobbery) {
                    AI::TASK_START_SCENARIO_IN_PLACE(ped, (char*)"WORLD_HUMAN_GUARD_PATROL", 0, TRUE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(player, 1, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                    Notify("Dang pha ATM...");
                    scriptWait(5000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(ped);
                    int take = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(550, 11000);
                    AddPlayerCash(ped, take);
                    int stars = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(2, 4);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(player, stars, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                    recentRobbery = true;
                    timerCounter = 0;
                    isLester = true;
                    char msg[128];
                    std::snprintf(msg, sizeof(msg), "Cuop ATM thanh cong: ~g~$%d~w~. Chay ve diem an nau!", take);
                    Notify(msg);
                }
            }
        }

        for (int i = 0; i < 6; i++) {
            if (Dist(pos, kSmallBanks[i]) < 20.0f) {
                GRAPHICS::DRAW_MARKER(0, kSmallBanks[i].x, kSmallBanks[i].y, kSmallBanks[i].z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 0,255,0,160, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
            }
            if (Dist(pos, kSmallBanks[i]) < 1.4f) {
                ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de cuop ngan hang");
                if (triggerPressed && !recentRobbery) {
                    AggroZoneGuards(ped);
                    AI::TASK_START_SCENARIO_IN_PLACE(ped, (char*)"WORLD_HUMAN_GUARD_PATROL", 0, TRUE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL(player, 2, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                    Notify("Dang cuop ngan hang...");
                    scriptWait(5000);
                    AI::CLEAR_PED_TASKS_IMMEDIATELY(ped);
                    PED::SET_PED_COMPONENT_VARIATION(ped, 9, 6, 0, 2);
                    bankMoney = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(20000, 2000000);
                    robbedBank = true;
                    recentRobbery = true;
                    timerCounter = 0;
                    isLester = true;
                    PLAYER::SET_PLAYER_WANTED_LEVEL(player, 4, FALSE);
                    PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                    char msg[140];
                    std::snprintf(msg, sizeof(msg), "Bao dong vang len! Lay duoc: ~g~$%d~w~. Ve diem an nau de nhan tien!", bankMoney);
                    Notify(msg);
                }
            }
        }

        if (Dist(pos, kBank4Paleto) < 20.0f) GRAPHICS::DRAW_MARKER(0, kBank4Paleto.x, kBank4Paleto.y, kBank4Paleto.z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 0,255,0,160, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
        if (Dist(pos, kBank8Pacific) < 20.0f) GRAPHICS::DRAW_MARKER(0, kBank8Pacific.x, kBank8Pacific.y, kBank8Pacific.z, 0,0,0, 0,0,0, 1.0f,1.0f,1.0f, 0,255,0,160, FALSE,TRUE,2,FALSE,NULL,NULL,FALSE);
        if ((Dist(pos, kBank4Paleto) < 1.4f) || (Dist(pos, kBank8Pacific) < 1.4f)) {
            ShowHelp("Bam ~INPUT_FRONTEND_UP~ hoac F5 de cuop ngan hang lon");
            if (triggerPressed && !recentRobbery) {
                AggroZoneGuards(ped);
                AI::TASK_START_SCENARIO_IN_PLACE(ped, (char*)"WORLD_HUMAN_GUARD_PATROL", 0, TRUE);
                PLAYER::SET_PLAYER_WANTED_LEVEL(player, 3, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                Notify("Dang khoan ham ngan hang lon...");
                scriptWait(7000);
                AI::CLEAR_PED_TASKS_IMMEDIATELY(ped);
                PED::SET_PED_COMPONENT_VARIATION(ped, 9, 6, 0, 2);
                bankMoney = GAMEPLAY::GET_RANDOM_INT_IN_RANGE(1000000, 9000000);
                robbedBank = true;
                recentRobbery = true;
                timerCounter = 0;
                isLester = true;
                PLAYER::SET_PLAYER_WANTED_LEVEL(player, 5, FALSE);
                PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, FALSE);
                char msg[140];
                std::snprintf(msg, sizeof(msg), "PHI VU LON! Lay duoc: ~g~$%d~w~. Ve diem an nau de rua tien!", bankMoney);
                Notify(msg);
            }
        }
    }
}
