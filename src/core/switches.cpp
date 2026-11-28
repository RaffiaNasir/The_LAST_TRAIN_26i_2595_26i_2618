#include "switches.h"
#include "util.h"
#include "physics.h"

// Door lock mechanics, lifts, and cabinet verification without structures

bool canUseLift1(int fromFloor, int toFloor)
 {
    if (fromFloor == toFloor) return false;
    if (fromFloor < 1 || fromFloor > 2 ||toFloor < 1 || toFloor > 2) return false;
    return true;
}
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
  if (fromFloor == toFloor) return false;
  if (fromFloor != 2 && fromFloor != 4 && fromFloor != 5) return false;
  if (toFloor != 2 && toFloor != 4 && toFloor != 5) return false;
  return lift2Operational || emergencyTripsLeft > 0;
}
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    if (hasItem(inventory, inventoryCount, ENT_MASTER_KEY))
    {
      return true;
    }
    return false;
    }
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) 
{
  if (objectives[OBJ_FUSE_INSTALLED] == true) return false;
  int fusePosition = -1;
  for (int i = 0; i < inventoryCount; i++) 
  {
   if (inventory[i] == ENT_FUSE) 
    {
      fusePosition = i;
       break;
     }
   }
    if (fusePosition == -1) return false;
    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;
    score = score + SCORE_INSTALL_FUSE;
    return true;
}
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES])
 {
    if (enteredCode == nullptr) return false;
    if (objectives[OBJ_CLUE_4] == false) return false;
    if (objectives[OBJ_CLUE_2] == false) return false;
    if (objectives[OBJ_CLUE_7] == false) return false;
    if (stringEquals(enteredCode, "427")) {
        return true;
    }
    return false;
}
