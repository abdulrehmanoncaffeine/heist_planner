// M1: level loader tests (guide section 19.3, test 1). Run from the project root.
#include <iostream>
int fails = 0;
#define CHECK(c) do { if (!(c)) { std::cout << "FAIL line " << __LINE__ << ": " << #c << std::endl; fails++; } } while (0)
#include <fstream>
#include <sstream>
#include "core/Level.h"

// Runs the loader checks (guide test 1) and prints ALL PASSED or the failing lines.
int main()
{
    static Level lv;
    std::string err;
    // tutorial loads with the expected numbers
    CHECK(loadLevel("data/levels/tutorial.txt", lv, err));
    CHECK(err == "");
    CHECK(lv.nRooms == 6);
    CHECK(lv.nGuards == 1);
    CHECK(lv.guards[0].loop.size() == 6);
    CHECK(lv.nLoot == 3);
    CHECK(lv.bagCapacity == 8);
    CHECK(lv.maxTicks == 40);
    CHECK(lv.crackTicks == 1);
    CHECK(lv.startRoom == 0);
    CHECK(lv.vaultRoom == 3);
    CHECK(lv.exitRoom == 5);
    CHECK(lv.hop[0][5] == 4);
    CHECK(lv.hop[1][3] == 2);
    CHECK(lv.hop[0][0] == 0);
    CHECK(lv.title == "Tutorial_Quiet_Night");
    CHECK(lv.rooms[1].name == "Hall");
    // reloading the same Level object works (adjacency lists and loops are cleared first)
    CHECK(loadLevel("data/levels/tutorial.txt", lv, err));
    CHECK(lv.guards[0].loop.size() == 6);
    int degree = 0;
    for (LNode<Edge>* e = lv.adj[1].head(); e != NULL; e = e->next)
        degree++;
    CHECK(degree == 3);
    // level 1
    CHECK(loadLevel("data/levels/level1.txt", lv, err));
    CHECK(lv.nRooms == 9 && lv.nGuards == 2 && lv.nCameras == 1 && lv.nKeys == 1 && lv.nItems == 2 && lv.nLoot == 4);
    CHECK(lv.keyBitAt[5] == 1);
    CHECK(lv.keyBitAt[0] == 0);
    CHECK(lv.hop[2][5] == 2); // the vent does not count: 2 -> 1 -> 5
    // every bad file is rejected and the message names the right line
    std::ifstream man("tests/data/bad_manifest.txt");
    std::string ln;
    int count = 0;
    while (std::getline(man, ln))
    {
        if (ln.empty() || ln[0] == '#')
            continue;
        std::istringstream ss(ln);
        std::string file;
        int line;
        ss >> file >> line;
        bool ok = loadLevel(("tests/data/" + file).c_str(), lv, err);
        count++;
        std::string want = "line " + std::to_string(line) + ":";
        if (ok || err.find(want) != 0)
        {
            std::cout << "BAD FILE " << file << " gave: " << err << " (accepted: " << ok << ", wanted " << want << ")" << std::endl;
            fails++;
        }
    }
    CHECK(count == 15);
    CHECK(!loadLevel("tests/data/no_such_file.txt", lv, err));
    CHECK(err.find("cannot open") == 0);
    // save then load gives the same level
    CHECK(loadLevel("data/levels/level1.txt", lv, err));
    CHECK(saveLevel("tests/data/roundtrip_out.txt", lv));
    static Level lv2;
    CHECK(loadLevel("tests/data/roundtrip_out.txt", lv2, err));
    if (!err.empty())
        std::cout << err << std::endl;
    CHECK(lv2.nRooms == lv.nRooms && lv2.title == lv.title && lv2.maxTicks == lv.maxTicks && lv2.nLoot == lv.nLoot && lv2.loot[3].name == "Cash_Bundles");
    bool same = true;
    for (int g = 0; g < lv.nGuards; g++)
        for (int k = 0; k < lv.guards[g].loop.size(); k++)
            if (lv.guards[g].loop.at(k) != lv2.guards[g].loop.at(k))
                same = false;
    for (int a = 0; a < lv.nRooms; a++)
        for (int b = 0; b < lv.nRooms; b++)
            if (lv.hop[a][b] != lv2.hop[a][b])
                same = false;
    CHECK(same);
    CHECK(lv2.cameras[0].dwell == 3 && lv2.cameras[0].viewRooms[1][0] == 6);
    std::remove("tests/data/roundtrip_out.txt");
    // level index read and write
    LevelEntry en[8];
    CHECK(readLevelIndex("data/levels/index.txt", en, 8) >= 2);
    CHECK(en[0].file == "tutorial.txt" && en[1].title == "Meridian_Bank");
    CHECK(writeLevelIndex("tests/data/index_out.txt", en, 2));
    LevelEntry en2[8];
    CHECK(readLevelIndex("tests/data/index_out.txt", en2, 8) == 2 && en2[1].file == "level1.txt");
    std::remove("tests/data/index_out.txt");
    CHECK(readLevelIndex("tests/data/missing_index.txt", en, 8) == 0);
    if (fails == 0)
        std::cout << "ALL PASSED" << std::endl;
    return fails;
}
