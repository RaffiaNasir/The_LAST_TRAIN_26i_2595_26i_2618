#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY],
                     int inventoryCount, int emergencyTripsLeft) 
    {
    printHeader("THE LAST TRAIN");
    cout << "Location: F" << playerFloor << "-R" << playerRoom << endl;
    cout << "Energy [";
    int fill= energy * 20 / MAX_ENERGY;
    for (int i = 0; i < 20; i++)
     {
        if (i < filled) {
            cout << "#";
        } else {
            cout << "-";
        }
    }
    cout << "] " << energy << "/" << MAX_ENERGY << endl;
    cout << "Time   [";
    fill= time * 20 / MAX_TIME;
    for (int i = 0; i < 20; i++) 
    {
        if (i < filled) 
        {
          cout << "#";
        } 
        else 
        {
          cout << "-";
        }
    }
    cout << "] " << time << "/" << MAX_TIME << endl;
    cout << "Score: " << score << endl;
    cout << "Emergency trips left: " << emergencyTripsLeft << endl;
    cout << "Inventory: ";
    if (inventoryCount == 0)
     {
        cout << "Empty";
     }
     else 
      {
        for (int i = 0; i < inventoryCount; i++)
         {
            cout << inventory[i] << " - " << getEntityName(inventory[i]);
            if (i < inventoryCount - 1) 
            {
              cout << ", ";
            }
        }
    }
    cout << endl;
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount);
 {                       const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = 
    {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
    };

    if (floor < 1 || floor > NUM_FLOORS ||
        room < 1 || room > ROOMS_PER_FLOOR) 
        {
        cout << "Invalid floor or room." << endl;
        return;
    }

    printHeader("ROOM DETAILS");

    cout << "F" << floor << "-R" << room << " ";
    cout << roomNames[floor - 1][room - 1] << endl;

    if (entityCount == 0) {
        cout << "This room is empty." << endl;
    } else {
        cout << "Items in this room:" << endl;

        for (int i = 0; i < entityCount; i++) {
            char symbol = roomEntities[floor - 1][room - 1][i];

            cout << "- " << symbol << " - ";
                  cout << getEntityName(symbol) << endl;
        }
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom);
{
     printHeader("BUILDING MAP");

    for (int floor = NUM_FLOORS; floor >= 1; floor--) 
    {
        cout << "F" << floor << "   ";
        for (int room = 1; room <= ROOMS_PER_FLOOR; room++) 
        {
            if (floor == playerFloor && room == playerRoom) 
            {
                cout << "[@] ";
            } else
             {
                cout << "[ ] ";
             }
        }

        cout << endl;
    }

    cout << "     R1  R2  R3  R4" << endl;
    cout << "[@] = Your current location" << endl;
}
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]);
 {
    const char* objectives[NUM_OBJECTIVES] = 
    {
        "Master Key collected",
        "Clue 4 collected",
        "Clue 2 collected",
        "Clue 7 collected",
        "Cabinet unlocked",
        "Train Key collected",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 activated",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };
    printHeader("OBJECTIVES CHECKLIST");

    for (int i = 0; i < NUM_OBJECTIVES; i++) 
    {
        if (objectives[i]) 
        {
            cout << "[X] ";
        }
         else 
        {
            cout << "[ ] ";
        }

        cout << objectiveNames[i] << endl;
    }
}
#endif // VIEWER_IFACE_H
