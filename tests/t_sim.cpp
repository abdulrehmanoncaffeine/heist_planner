#include <iostream>
#include <cassert>
#include <stdexcept>

#include "../src/core/Planner.h"
#include "../src/sim/Simulation.h"
#include "../src/core/Level.h"
#include "../src/ds/LinkedList.h"
#include "../src/ds/LinkedQueue.h"
#include "../src/ds/ArrayQueue.h"

using namespace std;

void testLinkedList()
{
    cout << "Testing LinkedList...\n";

    LinkedList<int> list;

    assert(list.empty());
    assert(list.size() == 0);

    list.push_back(10);
    list.push_back(20);
    list.push_front(5);

    assert(list.size() == 3);
    assert(list.head()->data == 5);

    assert(list.remove(5));   // Remove head
    assert(list.remove(20));  // Remove tail
    assert(!list.remove(99)); // Missing element

    assert(list.size() == 1);
    assert(list.head()->data == 10);

    list.clear();

    assert(list.empty());
    assert(list.size() == 0);

    cout << "LinkedList passed!\n\n";
}


void testKeysAndLockedDoors() {
    cout << "Testing keys and locked doors...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/level1.txt", level, error));

    level.nGuards = 0;
    level.nCameras = 0;

    Simulation sim;
    sim.reset(level, 0);

    // Reach room 6 without collecting the key.
    assert(sim.step({A_MOVE, 1})); // 0 -> 1
    assert(sim.step({A_MOVE, 2})); // 1 -> 2
    assert(sim.step({A_MOVE, 3})); // 2 -> 3
    assert(sim.step({A_MOVE, 6})); // 3 -> 6

    // The locked corridor must reject us without key 1.
    assert(!sim.step({A_MOVE, 7}));
    assert(sim.st.p.room == 6);
    assert((sim.st.p.keyMask & 1) == 0);

    // Backtrack and collect key 1 from room 5.
    assert(sim.step({A_MOVE, 3})); // 6 -> 3
    assert(sim.step({A_MOVE, 2})); // 3 -> 2
    assert(sim.step({A_MOVE, 1})); // 2 -> 1
    assert(sim.step({A_MOVE, 5})); // 1 -> 5

    assert((sim.st.p.keyMask & 1) != 0);

    // Return to the locked corridor.
    assert(sim.step({A_MOVE, 1}));
    assert(sim.step({A_MOVE, 2}));
    assert(sim.step({A_MOVE, 3}));
    assert(sim.step({A_MOVE, 6}));

    // Key now allows entry into the vault.
    assert(sim.step({A_MOVE, 7}));
    assert(sim.st.p.room == 7);

    cout << "Keys and locked doors passed!\n\n";
}

void testVentTravel()
{
    cout << "Testing vent travel...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/level1.txt", level, error));

    level.nCameras = 0;

    // Keep a guard permanently in the vent destination.
    level.nGuards = 1;
    level.guards[0].loop.clear();
    level.guards[0].loop.push_back(5);

    Simulation sim;
    sim.reset(level, 540);

    assert(sim.step({A_MOVE, 1}));
    assert(sim.step({A_MOVE, 2}));

    // Start the two-tick vent journey.
    assert(sim.step({A_MOVE, 5}));

    assert(sim.st.p.room == 2);
    assert(sim.st.p.transitLeft == 1);
    assert(sim.st.status == S_PLAYING);

    // Player is still invisible during the middle of transit.
    assert(sim.step({A_WAIT, 0}));

    assert(sim.st.p.room == 5);
    assert(sim.st.p.transitLeft == 0);
    assert(sim.st.status == S_CAUGHT);

    cout << "Vent travel passed!\n\n";
}

void testCameraRotation()
{
    cout << "Testing camera view rotation...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    level.nGuards = 0;
    level.nCameras = 1;

    CameraDef& camera = level.cameras[0];
    camera.dwell = 1;
    camera.nViews = 2;

    // View 0 watches room 2.
    camera.viewCount[0] = 1;
    camera.viewRooms[0][0] = 2;

    // View 1 watches room 1.
    camera.viewCount[1] = 1;
    camera.viewRooms[1][0] = 1;

    Simulation sim;
    sim.reset(level, 540);

    assert(sim.step({A_MOVE, 1}));
    assert(sim.st.alert == 1);

    // Camera rotates away from the Lobby.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.alert == 1);

    // Camera rotates back to the Lobby.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.alert == 2);

    cout << "Camera rotation passed!\n\n";
}

void testGuardReturnAndPatrol()
{
    cout << "Testing guard return and patrol resumption...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    level.nCameras = 0;

    Simulation sim;
    sim.reset(level, 540);
    sim.st.p.gadget[G_NOISE] = 1;

    // Guard reaches Hall and hears noise in Office.
    assert(sim.step({A_NOISE, 2}));
    assert(sim.st.g[0].mode == GM_INVESTIGATE);
    assert(sim.st.g[0].room == 1);

    // Move to Office.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].room == 2);

    // Linger for two ticks.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].lingerLeft == 1);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].lingerLeft == 0);

    // Begin return journey.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].mode == GM_RETURN);

    // Return to the original patrol position.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].room == 1);
    assert(sim.st.g[0].mode == GM_PATROL);

    // Resume the correct patrol sequence: next room is Office.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].room == 2);
    assert(sim.st.g[0].mode == GM_PATROL);

    cout << "Guard return and patrol resumption passed!\n\n";
}

void testNoiseInventoryAndRange()
{
    cout << "Testing noise inventory and range...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    level.nGuards = 0;
    level.nCameras = 0;

    Simulation sim;
    sim.reset(level, 540);

    // Cannot use a gadget that isn't available.
    assert(!sim.step({A_NOISE, 1}));
    assert(sim.st.p.gadget[G_NOISE] == 0);

    sim.st.p.gadget[G_NOISE] = 1;

    // Room 3 is three hops away from the Lobby.
    assert(!sim.step({A_NOISE, 3}));
    assert(sim.st.p.gadget[G_NOISE] == 1);

    // Room 1 is within range.
    assert(sim.step({A_NOISE, 1}));
    assert(sim.st.p.gadget[G_NOISE] == 0);

    cout << "Noise inventory and range passed!\n\n";
}

void testDeterminism()
{
    cout << "Testing simulation determinism...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    PlayerAction actions[] =
    {
        {A_WAIT, 0},
        {A_MOVE, 1},
        {A_MOVE, 4},
        {A_MOVE, 3},
        {A_CRACK, 0},
        {A_MOVE, 5}
    };

    int traces[2][6];

    for (int run = 0; run < 2; run++)
    {
        Simulation sim;
        sim.reset(level, 540);

        for (int i = 0; i < 6; i++)
        {
            assert(sim.step(actions[i]));
            traces[run][i] = sim.st.g[0].room;
        }

        assert(sim.st.status == S_WON);
        assert(sim.st.score == 710);
    }

    for (int i = 0; i < 6; i++)
        assert(traces[0][i] == traces[1][i]);

    cout << "Simulation determinism passed!\n\n";
}

void testPlannerIntegration()
{
    cout << "Testing planner integration...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    StaticForecast forecast(level);

    DangerMap danger;
    danger.build(level, forecast, 0);

    Plan plan = planStealth(
        level,
        danger,
        level.startRoom,
        0,
        0,
        0
    );

    assert(plan.ok);

    Simulation sim;
    sim.reset(level, 540);

    for (int i = 0; i < plan.nSteps; i++)
    {
        if (sim.st.status != S_PLAYING)
            break;

        PlayerAction action =
        {
            plan.steps[i].act,
            plan.steps[i].toRoom
        };

        assert(sim.step(action));
    }

    assert(sim.st.status == S_WON);
    assert(sim.st.alertsRaised == 0);
    assert(sim.st.score == 710);

    cout << "Planner integration passed!\n\n";
}


void testLinkedQueue()
{
    cout << "Testing LinkedQueue...\n";

    LinkedQueue<int> q;

    assert(q.empty());

    q.enqueue(10);
    q.enqueue(20);
    q.enqueue(30);

    assert(q.size() == 3);
    assert(q.front() == 10);

    assert(q.dequeue() == 10);
    assert(q.dequeue() == 20);
    assert(q.dequeue() == 30);

    assert(q.empty());

    bool exceptionCaught = false;

    try
    {
        q.dequeue();
    }
    catch (const out_of_range&)
    {
        exceptionCaught = true;
    }

    assert(exceptionCaught);

    cout << "LinkedQueue passed!\n\n";
}

void testArrayQueue()
{
    cout << "Testing ArrayQueue...\n";

    ArrayQueue<int> q(8);

    // Initial enqueue: 5 elements
    for (int i = 0; i < 5; i++)
        assert(q.enqueue(i));

    // Remove first 3 elements
    for (int i = 0; i < 3; i++)
        assert(q.dequeue() == i);

    // Enqueue 5 more: forces circular wraparound
    for (int i = 5; i < 10; i++)
        assert(q.enqueue(i));

    assert(q.size() == 7);
    assert(!q.empty());
    assert(!q.full());

    // Verify FIFO order after wraparound
    for (int i = 3; i < 10; i++)
        assert(q.dequeue() == i);

    assert(q.empty());

    // Test full capacity
    for (int i = 0; i < 8; i++)
        assert(q.enqueue(i));

    assert(q.full());
    assert(q.size() == 8);

    // Enqueue must fail when full
    assert(!q.enqueue(99));

    // Test front without removing
    assert(q.front() == 0);
    assert(q.size() == 8);

    q.clear();

    assert(q.empty());
    assert(!q.full());

    cout << "ArrayQueue passed!\n\n";
}

void testTutorialEscape()
{
    cout << "Testing tutorial escape...\n";

    Level level;
    string error;

    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    PlayerAction actions[] =
    {
        {A_WAIT, 0},
        {A_MOVE, 1},
        {A_MOVE, 4},
        {A_MOVE, 3},
        {A_CRACK, 0},
        {A_MOVE, 5}
    };

    for (const PlayerAction& action : actions)
        assert(sim.step(action));

    assert(sim.st.status == S_WON);
    assert(sim.st.tick == 6);
    assert(sim.st.score == 710);
    assert(sim.st.alertsRaised == 0);

    cout << "Tutorial escape passed!\n\n";
}


void testSameRoomCaught()
{
    cout << "Testing same-room detection...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    assert(sim.step({A_MOVE, 1}));
    assert(sim.st.status == S_CAUGHT);
    assert(sim.st.tick == 1);

    cout << "Same-room detection passed!\n\n";
}

void testIllegalMove()
{
    cout << "Testing illegal movement...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    assert(!sim.step({A_MOVE, 3}));
    assert(sim.st.status == S_PLAYING);
    assert(sim.st.tick == 1);
    assert(sim.st.p.room == level.startRoom);

    cout << "Illegal movement passed!\n\n";
}

void testTimeout()
{
    cout << "Testing timeout...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    for (int i = 0; i < level.maxTicks; i++)
    {
        if (sim.st.status != S_PLAYING)
            break;

        sim.step({A_WAIT, 0});
    }

    assert(sim.st.status == S_TIMEOUT);
    assert(sim.st.tick == level.maxTicks);

    cout << "Timeout passed!\n\n";
}

void testSwapDetection()
{
    cout << "Testing swap detection...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.step({A_MOVE, 1}));
    assert(sim.step({A_WAIT, 0}));
    assert(sim.step({A_MOVE, 2}));

    assert(sim.st.status == S_CAUGHT);
    assert(sim.st.tick == 4);

    cout << "Swap detection passed!\n\n";
}

void testCameraLockdown()
{
    cout << "Testing camera detection and lockdown...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    // Add a camera that watches the Lobby every tick.
    level.nCameras = 1;
    level.cameras[0].dwell = 1;
    level.cameras[0].nViews = 1;
    level.cameras[0].viewCount[0] = 1;
    level.cameras[0].viewRooms[0][0] = 0;

    Simulation sim;
    sim.reset(level, 540);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.alert == 1);
    assert(sim.st.status == S_PLAYING);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.alert == 2);
    assert(sim.st.status == S_PLAYING);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.alert == 3);
    assert(sim.st.alertsRaised == 3);
    assert(sim.st.status == S_LOCKDOWN);

    cout << "Camera detection and lockdown passed!\n\n";
}

void testEMPDuration()
{
    cout << "Testing EMP duration...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    level.nCameras = 1;
    level.cameras[0].dwell = 1;
    level.cameras[0].nViews = 1;
    level.cameras[0].viewCount[0] = 1;
    level.cameras[0].viewRooms[0][0] = 0;

    Simulation sim;
    sim.reset(level, 540);

    // Give the player one EMP gadget.
    sim.st.p.gadget[G_EMP] = 1;

    // Use EMP: tick 1 begins, cameras should be disabled.
    assert(sim.step({A_EMP, 0}));
    assert(sim.st.tick == 1);
    assert(sim.st.alert == 0);

    // Four more ticks: cameras must remain disabled.
    for (int i = 0; i < 4; i++)
    {
        assert(sim.step({A_WAIT, 0}));
        assert(sim.st.alert == 0);
    }

    assert(sim.st.tick == 5);

    // Tick 6: cameras reactivate and spot the player.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.tick == 6);
    assert(sim.st.alert == 1);

    cout << "EMP duration passed!\n\n";
}

void testDisguiseDuration()
{
    cout << "Testing disguise duration...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    // Keep the guard permanently in the Lobby.
    level.guards[0].loop.clear();
    level.guards[0].loop.push_back(0);

    Simulation sim;
    sim.reset(level, 540);

    sim.st.p.gadget[G_DISGUISE] = 1;

    // Activate disguise.
    assert(sim.step({A_DISGUISE, 0}));
    assert(sim.st.tick == 1);
    assert(sim.st.status == S_PLAYING);

    // Four protected ticks.
    for (int i = 0; i < 3; i++)
    {
        assert(sim.step({A_WAIT, 0}));
        assert(sim.st.status == S_PLAYING);
    }

    assert(sim.st.tick == 4);

    // Fifth tick: disguise has expired; guard catches player.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.tick == 5);
    assert(sim.st.status == S_CAUGHT);

    cout << "Disguise duration passed!\n\n";
}

void testNoiseInvestigation()
{
    cout << "Testing noise investigation...\n";

    Level level;
    string error;
    assert(loadLevel("data/levels/tutorial.txt", level, error));

    Simulation sim;
    sim.reset(level, 540);

    // Give the player one noise-maker.
    sim.st.p.gadget[G_NOISE] = 1;

    // The guard moves to Hall, then hears noise there.
    assert(sim.step({A_NOISE, 1}));

    assert(sim.st.status == S_PLAYING);
    assert(sim.st.g[0].mode == GM_INVESTIGATE);
    assert(sim.st.g[0].room == 1);

    // Guard remains at the investigation location for two ticks.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].room == 1);
    assert(sim.st.g[0].lingerLeft == 1);

    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].room == 1);
    assert(sim.st.g[0].lingerLeft == 0);

    // On the next tick, guard begins returning.
    assert(sim.step({A_WAIT, 0}));
    assert(sim.st.g[0].mode == GM_RETURN);

    cout << "Noise investigation passed!\n\n";
}

int main()
{
    testLinkedList();
    testLinkedQueue();
    testArrayQueue();
    testTutorialEscape();
    testSameRoomCaught();
    testIllegalMove();
    testTimeout();
    testSwapDetection();
    testCameraLockdown();
    testEMPDuration();
    testDisguiseDuration();
    testKeysAndLockedDoors();
    testVentTravel();
    testCameraRotation();
    testGuardReturnAndPatrol();
    testNoiseInventoryAndRange();
    testDeterminism();
    testPlannerIntegration();
    testNoiseInvestigation();
    cout << "============================\n";
    cout << "ALL TESTS PASSED!\n";
    cout << "============================\n";
    return 0;
}