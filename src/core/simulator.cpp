#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "config.h"
#include "state.h"
#include "level.h"
#include <sstream>
#include <string>
#include <iostream>
#include <fstream>
#include <iomanip>
using namespace std;
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {

    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED] ||
        energy <= 0 || time <= 0) {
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

    bool isLift = (targetFloor != currentFloor &&
                   !(currentRoom == 1 && targetRoom == 1));

    if (isLift) {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
    }

    bool isLift1 = (isLift && currentFloor <= 2 && targetFloor <= 2);

    if (isLift && !isLift1 && !lift2Operational) {
        emergencyTripsLeft--;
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

    if (itemSymbol == ENT_PASSENGER &&
        !hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)) {
        cout << "You need a Medical Kit to help the passenger.\n";
        return false;
    }

    if (itemSymbol == ENT_CAT &&
        !hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)) {
        cout << "You need the Cat Carrier for the cat.\n";
        return false;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY &&
        !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is still locked.\n";
        return false;
    }

    bool isBonusItem = (itemSymbol == ENT_ENERGY_PACK ||
                        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                        itemSymbol == ENT_OBSERVATION_TOKEN);

    bool goesInBag = (itemSymbol != ENT_PASSENGER &&
                      itemSymbol != ENT_CAT && !isBonusItem);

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

    entityCount--;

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
        cout << "[!] You do not have this item." << endl;
        return false;
    }

    if (itemSymbol == '%') {

        if (currentFloor != 4 || currentRoom != 1) {
            cout << "[!] Use the medical kit in F4-R1." << endl;
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED]) {
             cout << "[!] Passenger already rescued." << endl;
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        removeItem(inventory, inventoryCount, itemSymbol);

        cout << "[+] Passenger rescued." << endl;
        return true;
    }

    if (itemSymbol == '@') {

        if (currentFloor != 3 || currentRoom != 3) {
            cout << "[!] Use the cat carrier in F3-R3." << endl;
            return false;
        }

        if (objectives[OBJ_CAT_SECURED]) {
            cout << "[!] Cat already secured." << endl;
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        removeItem(inventory, inventoryCount, itemSymbol);

        cout << "[+] Cat secured." << endl;
        return true;
    }

    if (itemSymbol == '*') {

        if (currentFloor != 3 || currentRoom != 4) {
            cout << "[!] Install the fuse in F3-R4." << endl;
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        cout << "[+] Fuse installed." << endl;
        return true;
    }

    cout << "[!] Nothing to use that on here." << endl;
    return false;
}




bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
                                      if (currentFloor != 5 || currentRoom != 1) {
        cout << "[!] Go to F5-R1 first." << endl;
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "[!] Cabinet already unlocked." << endl;
        return false;
    }

    if (!verifyCabinetCode(code, objectives)) {
        cout << "[!] Wrong code or missing clues." << endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    for (int i = 0; i < entityCount; i++) {

        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == OBJ_TRAIN_KEY) {

            for (int j = i; j < entityCount - 1; j++) {
                roomEntities[currentFloor - 1][currentRoom - 1][j] =
                    roomEntities[currentFloor - 1][currentRoom - 1][j + 1];
            }

            entityCount--;
            break;
        }
    }

    cout << "[+] Cabinet unlocked. Train key obtained." << endl;
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    int startFloor, startRoom;
    int floor, room;
    char item;
    string code;
    string command;
 if (playerFloor == PLAYER_SELECTS || playerRoom == PLAYER_SELECTS) {

        bool valid = false;

        while (!valid) {

            cout << "Enter starting floor and room: ";
            cin >> startFloor >> startRoom;

            if (validateStartingRoom(startFloor, startRoom, horizontalConn)) {
                playerFloor = startFloor;
                playerRoom = startRoom;
                valid = true;
            }
            else {
                cout << "[!] Invalid starting room." << endl;
            }
        }
         }

    bool running = true;

    while (running) {

        clearScreen();

        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);
                 cout << endl;
        ifstream file("data/map.txt");
        string line ;
        while(getline(file,line))
        {
         cout << line << "\n";
         }
         cout << endl;
        renderAsciiBuilding(playerFloor, playerRoom);

        renderRoomDetails(playerFloor, playerRoom, roomEntities,
                          entityCounts[playerFloor - 1][playerRoom - 1]);

        cout << endl << "Enter command: ";
        cin >> command;

        bool success = false;
        if (command == "move") {

            if (cin >> floor >> room) {
                success = handleMoveCommand(
                    floor, room, playerFloor, playerRoom,
                    energy, time, horizontalConn,
                    inventory, inventoryCount,
                    emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]
                );
            }
            else {
                cout << "[!] Invalid move command." << endl;
                cin.clear();
            }
        }

        else if (command == "inspect") {

            success = handleInspectCommand(
                playerFloor, playerRoom, energy, time,
                roomEntities,
                entityCounts[playerFloor - 1][playerRoom - 1],
                objectives, score
            );
        }

        else if (command == "collect") {

            if (cin >> item) {

                success = handleCollectCommand(
                    item, playerFloor, playerRoom,
                     energy, time, score,
                    roomEntities,
                    entityCounts[playerFloor - 1][playerRoom - 1],
                    inventory, inventoryCount, objectives
                );

                if (success && item == '$') {
                    emergencyTripsLeft = 3;
                }
            }
        }

        else if (command == "use") {

            if (cin >> item) {
                success = handleUseCommand(
                    item, playerFloor, playerRoom,
                    energy, time, score,
                    inventory, inventoryCount, objectives
                );
            }
              }

        else if (command == "unlock") {

            if (cin >> code) {

                success = handleUnlockCabinetCommand(
                    code.c_str(), playerFloor, playerRoom,
                    objectives, score, roomEntities,
                    entityCounts[playerFloor - 1][playerRoom - 1]
                );

                if (success) {
                    applyResourceDelta(
                        energy, time,
                        COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME
                    );
                }
                 }
        }

        else if (command == "board") {

            if (playerFloor != 5 || playerRoom != 2) {
                cout << "[!] Go to F5-R2 first." << endl;
            }
            else if (!objectives[OBJ_TRAIN_KEY] ||
                     !objectives[OBJ_PASSENGER_RESCUED] ||
                     !objectives[OBJ_CAT_SECURED]) {
                cout << "[!] Complete all objectives first." << endl;
            }
            else if (objectives[OBJ_TRAIN_PREPARED]) {
                cout << "[!] Train already prepared." << endl;
            }
            else {

                objectives[OBJ_TRAIN_PREPARED] = true;
                applyScoreDelta(score, SCORE_PREPARE_TRAIN);

                objectives[OBJ_MISSION_WON] = true;
                applyScoreDelta(score, SCORE_MISSION_VICTORY);

                cout << "[+] Train prepared!" << endl;
                cout << "[+] Mission completed!" << endl;

                success = true;
            }
        }

        else if (command == "status") {
              renderDashboard(playerFloor, playerRoom, energy, time, score,
                            inventory, inventoryCount, emergencyTripsLeft);
        }

        else if (command == "objectives") {
            renderObjectivesChecklist(objectives);
        }



        else if (command == "save") {

            if (saveGameStateToFile(
                    "out/savegame.txt",
                    playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                    roomEntities, entityCounts)) {
                cout << "[+] Game saved." << endl;
            }
            else {
                cout << "[!] Save failed." << endl;
            }
             }

        else if (command == "load") {

            if (loadGameStateFromFile(
                    "out/savegame.txt",
                    playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                    roomEntities, entityCounts)) {
                cout << "[+] Game loaded." << endl;
                success = true;
            }
            else {
                cout << "[!] Load failed." << endl;
            }
        }

        else if (command == "help") {

            cout << "move <floor> <room>" << endl;
            cout << "inspect" << endl;
            cout << "collect <item>" << endl;
            cout << "use <item>" << endl;
            cout << "unlock <code>" << endl;
            cout << "board" << endl;
            cout << "status" << endl;
            cout << "objectives" << endl;
            cout << "save / load" << endl;
            cout << "quit" << endl;
        }

        else if (command == "quit") {
            running = false;
        }

        else {
            cout << "[!] Unknown command." << endl;
        }
if (success && checkEndConditions(energy, time, objectives)) {
            running = false;
        }
    }

    if (!objectives[OBJ_MISSION_WON]) {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    writeGameSummaryReport(
        "out/game_summary.txt",
        score, energy, time,
        objectives, objectives[OBJ_MISSION_WON]
    );

    cout << endl << "========== GAME SUMMARY ==========" << endl;
    cout << "Final Score: " << score << endl;
    cout << "Remaining Energy: " << energy << endl;
    cout << "Remaining Time: " << time << endl;

    if (objectives[OBJ_MISSION_WON]) {
        cout << "Mission Status: WON" << endl;
    }
    else {
        cout << "Mission Status: FAILED" << endl;
    }
}
