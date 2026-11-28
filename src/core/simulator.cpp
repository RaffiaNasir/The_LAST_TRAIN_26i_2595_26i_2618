#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include<iostream>
#include "level.h"
using namespace std;

const int PANEL_FLOOR   = 3;
const int PANEL_ROOM    = 4;
const int CABINET_FLOOR = 5;
const int CABINET_ROOM  = 1;
const int TRAIN_FLOOR   = 5;
const int TRAIN_ROOM    = 2;
const int EMERGENCY_TRIPS_FROM_CARD = 3;

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) {
        return true;
    }

    if (objectives[OBJ_MISSION_FAILED]) {
        return true;
    }

    if (energy <= 0) {
        return true;
    }

    if (time <= 0) {
        return true;
    }

    return false;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        cout << "There is no such room.\n";
        return false;
    }

    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        cout << "You are already in that room.\n";
        return false;
    }

    char connType = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connType)) {
        cout << "There is no direct way to that room.\n";
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)) {
        cout << "That way is blocked.\n";
        return false;
    }

    int costEnergy = COST_MOVE_ORDINARY_ENERGY;
    int costTime = COST_MOVE_ORDINARY_TIME;

    if (connType == CONN_WINDOW) {
        costEnergy = COST_MOVE_WINDOW_ENERGY;
        costTime = COST_MOVE_WINDOW_TIME;
    }

    bool floorChanges = (targetFloor != currentFloor);
    bool isStairs = (currentRoom == 1 && targetRoom == 1);
    bool isLift = floorChanges && !isStairs;

    if (isLift) {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
    }

    bool isLift1 = (isLift && currentFloor <= 2 && targetFloor <= 2);
    if (isLift && !isLift1 && !lift2Operational) {
        emergencyTripsLeft = emergencyTripsLeft - 1;
    }

    applyResourceDelta(energy, time, costEnergy, costTime);

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "You moved to F" << currentFloor << "-R" << currentRoom << ".\n";

    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int k = 0; k < entityCount; k++) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][k];

        if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found clue digit 4!\n";
        }

        if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found clue digit 2!\n";
        }

        if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found clue digit 7!\n";
        }
    }

    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    int f = currentFloor - 1;
    int r = currentRoom - 1;

    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    int foundIndex = -1;
    for (int k = 0; k < entityCount; k++) {
        if (roomEntities[f][r][k] == itemSymbol) {
            foundIndex = k;
            break;
        }
    }

    if (foundIndex == -1) {
        cout << "That item is not here.\n";
        return false;
    }

    if (itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
        cout << "You cannot pick that up.\n";
        return false;
    }

    if (itemSymbol == ENT_PASSENGER && !hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
        cout << "You need a Medical Kit to help the passenger.\n";
        return false;
    }

    if (itemSymbol == ENT_CAT && !hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
        cout << "You need the Cat Carrier for the cat.\n";
        return false;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is still locked.\n";
        return false;
    }

    bool isBonusItem = (itemSymbol == ENT_ENERGY_PACK ||
                        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                        itemSymbol == ENT_OBSERVATION_TOKEN);
    bool goesInBag = (itemSymbol != ENT_PASSENGER && itemSymbol != ENT_CAT && !isBonusItem);
    if (goesInBag && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your bag is full.\n";
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    }
    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    }
    if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    }

    if (goesInBag) {
        addItem(inventory, inventoryCount, itemSymbol);
    }

    for (int k = foundIndex; k < entityCount - 1; k++) {
        roomEntities[f][r][k] = roomEntities[f][r][k + 1];
    }
    entityCount = entityCount - 1;

    if (itemSymbol == ENT_MASTER_KEY) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    if (itemSymbol == ENT_LIFT_PASS) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    }
    if (itemSymbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    if (itemSymbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    }
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        objectives[OBJ_TRAIN_KEY] = true;
        applyScoreDelta(score, SCORE_TRAIN_KEY);
    }
    if (itemSymbol == ENT_PASSENGER) {
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
    }
    if (itemSymbol == ENT_CAT) {
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
    }

    cout << "You collected: " << getEntityName(itemSymbol) << ".\n";

    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "You do not have that item.\n";
        return false;
    }

    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != PANEL_FLOOR || currentRoom != PANEL_ROOM) {
            cout << "There is no control panel here.\n";
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != TRAIN_FLOOR || currentRoom != TRAIN_ROOM) {
            cout << "The train is not in this room.\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            cout << "Save the passenger and the cat first.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        cout << "The train is ready!\n";
        return true;
    }

    cout << "Nothing happens.\n";
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    if (currentFloor != CABINET_FLOOR || currentRoom != CABINET_ROOM) {
        cout << "There is no cabinet here.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already open.\n";
        return false;
    }

    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    bool found = false;
    for (int k = 0; k < entityCount; k++) {
        if (roomEntities[currentFloor - 1][currentRoom - 1][k] == ENT_CABINET_TRAIN_KEY) {
            found = true;
        }
    }
    if (!found) {
        return false;
    }

    if (!verifyCabinetCode(code, objectives)) {
        cout << "Wrong code.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;

    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    cout << "Cabinet unlocked! You can collect the Train Key now.\n";
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    char command[MAX_NAME_LEN];
    bool lift2Operational = false;
    const char* saveFile = "out/savegame.txt";
    const char* summaryFile = "out/game_summary.txt";

    cout << "Type help to see the commands.\n";

    while (true) {
        lift2Operational = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
        objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        cout << "> ";
        cin.width(MAX_NAME_LEN);
        if (!(cin >> command)) {
            break;
        }

        if (stringEquals(command, "move")) {
            int targetFloor = 0;
            int targetRoom = 0;
            if (cin >> targetFloor >> targetRoom) {
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn, inventory, inventoryCount,
                                  emergencyTripsLeft, lift2Operational);
            } else {
                cout << "Usage: move <floor> <room>\n";
            }
        }
        else if (stringEquals(command, "inspect")) {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                 entityCounts[playerFloor - 1][playerRoom - 1],
                                 objectives, score);
        }
        else if (stringEquals(command, "collect")) {
            char symbol = ' ';
            cin >> symbol;
            bool worked = handleCollectCommand(symbol, playerFloor, playerRoom,
                                               energy, time, score, roomEntities,
                                               entityCounts[playerFloor - 1][playerRoom - 1],
                                               inventory, inventoryCount, objectives);
            if (worked && symbol == ENT_EMERGENCY_CARD) {
                emergencyTripsLeft = EMERGENCY_TRIPS_FROM_CARD;
            }
        }
        else if (stringEquals(command, "use")) {
            char symbol = ' ';
            cin >> symbol;
            handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                             inventory, inventoryCount, objectives);
        }
        else if (stringEquals(command, "unlock")) {
            char code[MAX_NAME_LEN];
            cin.width(MAX_NAME_LEN);
            if (cin >> code) {
                bool unlocked = handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                                           roomEntities,
                                                           entityCounts[playerFloor - 1][playerRoom - 1]);
                if (unlocked) {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            } else {
                cout << "Usage: unlock <code>\n";
            }
        }
        else if (stringEquals(command, "save")) {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {
                cout << "Game saved.\n";
            } else {
                cout << "Save failed.\n";
            }
        }
        else if (stringEquals(command, "load")) {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                cout << "Game loaded.\n";
            } else {
                cout << "Load failed (game not changed).\n";
            }
        }
        else if (stringEquals(command, "map")) {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (stringEquals(command, "goals")) {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "help")) {
            cout << "Commands:\n";
            cout << "  move <floor> <room>\n";
            cout << "  inspect\n";
            cout << "  collect <symbol>\n";
            cout << "  use <symbol>\n";
            cout << "  unlock <code>\n";
            cout << "  save, load, map, goals, help, quit\n";
        }
        else if (stringEquals(command, "quit")) {
            objectives[OBJ_MISSION_FAILED] = true;
        }
        else {
            cout << "Unknown command. Type help.\n";
        }

        cin.clear();
        cin.ignore(1000, '\n');

        if (objectives[OBJ_TRAIN_PREPARED] && !objectives[OBJ_MISSION_WON]) {
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
        }

        if (checkEndConditions(energy, time, objectives)) {
            break;
        }
    }

    bool victory = objectives[OBJ_MISSION_WON];

    if (!victory) {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    writeGameSummaryReport(summaryFile, score, energy, time, objectives, victory);

    if (victory) {
        cout << "\n*** VICTORY! ***\n";
    } else {
        cout << "\n*** DEFEAT ***\n";
    }
    cout << "Final score: " << score << "\n";
}