#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include<iostream>
#include "level.h"



// ---------- fixed places (from the map) ---s-------
const int PANEL_FLOOR   = 3;   // Control Panel is in F3-R4
const int PANEL_ROOM    = 4;
const int CABINET_FLOOR = 5;   // Cabinet is in F5-R1
const int CABINET_ROOM  = 1;
const int TRAIN_FLOOR   = 1;   // the train is in F1-R1
const int TRAIN_ROOM    = 1;
const int EMERGENCY_TRIPS_FROM_CARD = 3;

// =====================================================================
//  FUNCTION 1: is the game over?
// =====================================================================
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {

    // TODO 1: mission won -> game over
    if (objectives[OBJ_MISSION_WON]) {
        return true;
    }

    // TODO 2: mission failed -> game over
    if (objectives[OBJ_MISSION_FAILED]) {
        return true;
    }

    // TODO 3: no energy left -> game over
    if (energy <= 0) {
        return true;
    }

    // TODO 4: no time left -> game over
    if (time <= 0) {
        return true;
    }

    // TODO 5: nothing ended the game
    return false;
}

// =====================================================================
//  FUNCTION 2: MOVE
// =====================================================================
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {

    // TODO 1: the target room must exist
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {
        std::cout << "There is no such room.\n";
        return false;
    }

    // TODO 2: we are already in that room
    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        std::cout << "You are already in that room.\n";
        return false;
    }

    // TODO 3: box to keep the type of connection (door, window...)
    char connType = CONN_NONE;

    // TODO 4: are the two rooms joined?
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connType)) {
        std::cout << "There is no direct way to that room.\n";
        return false;
    }

    // TODO 5: are we allowed to go there?
    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)) {
        std::cout << "That way is blocked.\n";
        return false;
    }

    // TODO 6: start with the ordinary cost
    int costEnergy = COST_MOVE_ORDINARY_ENERGY;
    int costTime = COST_MOVE_ORDINARY_TIME;

    // TODO 7: a window costs more
    if (connType == CONN_WINDOW) {
        costEnergy = COST_MOVE_WINDOW_ENERGY;
        costTime = COST_MOVE_WINDOW_TIME;
    }

    // TODO 8: is this move a lift?
    // (stairs only join room 1 with room 1 of the next floor)
    bool floorChanges = (targetFloor != currentFloor);
    bool isStairs = (currentRoom == 1 && targetRoom == 1);
    bool isLift = floorChanges && !isStairs;

    // TODO 9: a lift costs the most
    if (isLift) {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
    }

    // TODO 10: Lift 1 only joins floors 1 and 2.
    // Lift 2 while it is NOT working = one emergency trip is used.
    bool isLift1 = (isLift && currentFloor <= 2 && targetFloor <= 2);
    if (isLift && !isLift1 && !lift2Operational) {
        emergencyTripsLeft = emergencyTripsLeft - 1;
    }

    // TODO 11: pay the cost
    applyResourceDelta(energy, time, costEnergy, costTime);

    // TODO 12: move the player
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    // TODO 13: tell the player
    std::cout << "You moved to F" << currentFloor << "-R" << currentRoom << ".\n";

    // TODO 14
    return true;
}

// =====================================================================
//  FUNCTION 3: INSPECT (this finds the clue digits)
// =====================================================================
bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {

    // TODO 1: safety check, do not go outside the array
    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    // TODO 2: pay the cost
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    // TODO 3: show the room
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    // TODO 4: look at every item in the room
    for (int k = 0; k < entityCount; k++) {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][k];

        // TODO 5: clue 4 (score only the first time)
        if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4]) {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            std::cout << "You found clue digit 4!\n";
        }

        // TODO 6: clue 2
        if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2]) {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            std::cout << "You found clue digit 2!\n";
        }

        // TODO 7: clue 7
        if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7]) {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            std::cout << "You found clue digit 7!\n";
        }
    }

    // TODO 8
    return true;
}

// =====================================================================
//  FUNCTION 4: COLLECT
// =====================================================================
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {

    // TODO 1: short names for the array places
    int f = currentFloor - 1;
    int r = currentRoom - 1;

    // TODO 2: safety check
    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    // TODO 3: find the item in the room (-1 means not found)
    int foundIndex = -1;
    for (int k = 0; k < entityCount; k++) {
        if (roomEntities[f][r][k] == itemSymbol) {
            foundIndex = k;
            break;
        }
    }

    // TODO 4: the item is not in this room
    if (foundIndex == -1) {
        std::cout << "That item is not here.\n";
        return false;
    }

    // TODO 5: these can not be picked up
    if (itemSymbol == ENT_CONTROL_PANEL || itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
        std::cout << "You cannot pick that up.\n";
        return false;
    }

    // TODO 6: the passenger needs the Medical Kit
    if (itemSymbol == ENT_PASSENGER && !hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
        std::cout << "You need a Medical Kit to help the passenger.\n";
        return false;
    }

    // TODO 7: the cat needs the Cat Carrier
    if (itemSymbol == ENT_CAT && !hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
        std::cout << "You need the Cat Carrier for the cat.\n";
        return false;
    }

    // TODO 8: the train key needs the cabinet to be unlocked
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        std::cout << "The cabinet is still locked.\n";
        return false;
    }

    // TODO 9: passenger and cat do not use the bag. Everything else does.
    bool goesInBag = (itemSymbol != ENT_PASSENGER && itemSymbol != ENT_CAT);
    if (goesInBag && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        std::cout << "Your bag is full.\n";
        return false;
    }

    // ---------- all checks passed, now it really happens ----------

    // TODO 10: pay the cost
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    // TODO 11: put it in the bag
    if (goesInBag) {
        addItem(inventory, inventoryCount, itemSymbol);
    }

    // TODO 12: take it out of the room (move the next items one step left)
    for (int k = foundIndex; k < entityCount - 1; k++) {
        roomEntities[f][r][k] = roomEntities[f][r][k + 1];
    }
    entityCount = entityCount - 1;

    // TODO 13: objectives and score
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

    // TODO 14: tell the player
    std::cout << "You collected: " << getEntityName(itemSymbol) << ".\n";

    // TODO 15
    return true;
}

// =====================================================================
//  FUNCTION 5: USE
// =====================================================================
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {

    // TODO 1: we must have the item
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        std::cout << "You do not have that item.\n";
        return false;
    }

    // TODO 2: Energy Pack
    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        removeItem(inventory, inventoryCount, itemSymbol);
        std::cout << "You used the Energy Pack.\n";
        return true;
    }

    // TODO 3: Emergency Toolkit
    if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        removeItem(inventory, inventoryCount, itemSymbol);
        std::cout << "You used the Emergency Toolkit.\n";
        return true;
    }

    // TODO 4: Observation Token (gives time)
    if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        removeItem(inventory, inventoryCount, itemSymbol);
        std::cout << "You used the Observation Token.\n";
        return true;
    }

    // TODO 5: Fuse (only in the control panel room)
    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != PANEL_FLOOR || currentRoom != PANEL_ROOM) {
            std::cout << "There is no control panel here.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return installFuseControlPanel(inventory, inventoryCount, objectives, score);
    }

    // TODO 6: Train Key (prepares the train)
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != TRAIN_FLOOR || currentRoom != TRAIN_ROOM) {
            std::cout << "The train is not in this room.\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            std::cout << "Save the passenger and the cat first.\n";
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        std::cout << "The train is ready!\n";
        return true;
    }

    // TODO 7: nothing matched
    std::cout << "Nothing happens.\n";
    return false;
}

// =====================================================================
//  FUNCTION 6: UNLOCK CABINET
// =====================================================================
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {

    // TODO 1: we must be in the cabinet room
    if (currentFloor != CABINET_FLOOR || currentRoom != CABINET_ROOM) {
        std::cout << "There is no cabinet here.\n";
        return false;
    }

    // TODO 2: already open
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        std::cout << "The cabinet is already open.\n";
        return false;
    }

    // TODO 3: safety check
    if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM) {
        return false;
    }

    // TODO 4: is the cabinet in the room?
    bool found = false;
    for (int k = 0; k < entityCount; k++) {
        if (roomEntities[currentFloor - 1][currentRoom - 1][k] == ENT_CABINET_TRAIN_KEY) {
            found = true;
        }
    }
    if (!found) {
        return false;
    }

    // TODO 5: is the code right?
    if (!verifyCabinetCode(code, objectives)) {
        std::cout << "Wrong code.\n";
        return false;
    }

    // TODO 6: open the cabinet
    objectives[OBJ_CABINET_UNLOCKED] = true;

    // TODO 7: give the score
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);

    // TODO 8
    std::cout << "Cabinet unlocked! You can collect the Train Key now.\n";
    return true;
}

// =====================================================================
//  FUNCTION 7: RUN SIMULATION (the game loop)
// =====================================================================
void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    // TODO 1: variables for the loop
    char command[MAX_NAME_LEN];
    bool lift2Operational = false;
    const char* saveFile = "out/savegame.txt";
    const char* summaryFile = "out/game_summary.txt";

    // TODO 2
    std::cout << "Type help to see the commands.\n";

    // TODO 3: the loop
    while (true) {

        // TODO 4: Lift 2 works when the fuse is installed and we have the lift pass
        lift2Operational = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
        objectives[OBJ_LIFT2_ACTIVE] = lift2Operational;

        // TODO 5: show the screen
        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        // TODO 6: read the command word
        std::cout << "> ";
        std::cin.width(MAX_NAME_LEN);
        if (!(std::cin >> command)) {
            break;
        }

        // TODO 7: move
        if (stringEquals(command, "move")) {
            int targetFloor = 0;
            int targetRoom = 0;
            if (std::cin >> targetFloor >> targetRoom) {
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn, inventory, inventoryCount,
                                  emergencyTripsLeft, lift2Operational);
            } else {
                std::cout << "Usage: move <floor> <room>\n";
            }
        }
        // TODO 8: inspect
        else if (stringEquals(command, "inspect")) {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                 entityCounts[playerFloor - 1][playerRoom - 1],
                                 objectives, score);
        }
        // TODO 9: collect
        else if (stringEquals(command, "collect")) {
            char symbol = ' ';
            std::cin >> symbol;
            bool worked = handleCollectCommand(symbol, playerFloor, playerRoom,
                                               energy, time, score, roomEntities,
                                               entityCounts[playerFloor - 1][playerRoom - 1],
                                               inventory, inventoryCount, objectives);
            if (worked && symbol == ENT_EMERGENCY_CARD) {
                emergencyTripsLeft = EMERGENCY_TRIPS_FROM_CARD;
            }
        }
        // TODO 10: use
        else if (stringEquals(command, "use")) {
            char symbol = ' ';
            std::cin >> symbol;
            handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                             inventory, inventoryCount, objectives);
        }
        // TODO 11: unlock
        else if (stringEquals(command, "unlock")) {
            char code[MAX_NAME_LEN];
            std::cin.width(MAX_NAME_LEN);
            if (std::cin >> code) {
                handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                           roomEntities,
                                           entityCounts[playerFloor - 1][playerRoom - 1]);
            } else {
                std::cout << "Usage: unlock <code>\n";
            }
        }
        // TODO 12: save
        else if (stringEquals(command, "save")) {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {
                std::cout << "Game saved.\n";
            } else {
                std::cout << "Save failed.\n";
            }
        }
        // TODO 13: load
        else if (stringEquals(command, "load")) {
            if (loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                std::cout << "Game loaded.\n";
            } else {
                std::cout << "Load failed (game not changed).\n";
            }
        }
        // TODO 14: map, goals, help
        else if (stringEquals(command, "map")) {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (stringEquals(command, "goals")) {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "help")) {
            std::cout << "Commands:\n";
            std::cout << "  move <floor> <room>\n";
            std::cout << "  inspect\n";
            std::cout << "  collect <symbol>\n";
            std::cout << "  use <symbol>\n";
            std::cout << "  unlock <code>\n";
            std::cout << "  save, load, map, goals, help, quit\n";
        }
        // TODO 15: quit
        else if (stringEquals(command, "quit")) {
            objectives[OBJ_MISSION_FAILED] = true;
        }
        // TODO 16: unknown word
        else {
            std::cout << "Unknown command. Type help.\n";
        }

        // TODO 17: throw away the rest of the typed line
        std::cin.clear();
        std::cin.ignore(1000, '\n');

        // TODO 18: train is ready -> victory
        if (objectives[OBJ_TRAIN_PREPARED] && !objectives[OBJ_MISSION_WON]) {
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
        }

        // TODO 19: is the game over?
        if (checkEndConditions(energy, time, objectives)) {
            break;
        }
    }

    // TODO 20: did we win?
    bool victory = objectives[OBJ_MISSION_WON];

    // TODO 21: if not, mark it as failed
    if (!victory) {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    // TODO 22: write the report card
    writeGameSummaryReport(summaryFile, score, energy, time, objectives, victory);

    // TODO 23: final message
    if (victory) {
        std::cout << "\n*** VICTORY! ***\n";
    } else {
        std::cout << "\n*** DEFEAT ***\n";
    }
    std::cout << "Final score: " << score << "\n";
}