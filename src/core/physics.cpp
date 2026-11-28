#include "physics.h"
#include "util.h"
#include "config.h"
#include "state.h"

// Movement validation and resource adjustments without structures
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{                        
 if (fromF < 1 || toF > NUM_FLOORS || fromR < 1 || toR > ROOMS_PER_FLOOR || fromF > NUM_FLOORS || toF < 1 || toR < 1 || fromR > ROOMS_PER_FLOOR)
  return false;
 if (fromF == toF && fromR == toR)
  {
  return false;
  }
  if (fromF == toF) {
    int roomDiff = fromR - toR;
    if (roomDiff != 1 && roomDiff != -1)
     {
        return false;
     }
    int roomIndex = fromR;
    if (toR < roomIndex) 
     {
       roomIndex = toR;
     }
    char connection = horizontalConn[fromF - 1][roomIndex - 1];
    if (connection != CONN_NONE && connection != CONN_SOLID_WALL) 
     {
        outConnType = connection;
        return true;
     }
      return false;
    }
 if (fromR == 1 && toR == 1) 
 {
    int lowerFloor = fromF;
      if (toF < lowerFloor)
       {
         lowerFloor = toF;
       }
      if (fromF - toF == 1 || toF - fromF == 1) 
       {
         
         if (lowerFloor == 1 || lowerFloor == 2 || lowerFloor == 4) 
         {
           outConnType = CONN_STAIRS;
           return true;
         }
        }
    }
    if ((fromF == 1 || fromF == 2) &&(toF == 1 || toF == 2)) 
     {
        if ((fromR == 2 || fromR == 3) &&(toR == 2 || toR == 3)) 
        {
            outConnType = CONN_LIFT1;
            return true;
        }
     }

    if ((fromF == 2 || fromF == 4 || fromF == 5) && (toF == 2 || toF == 4 || toF == 5)) 
        {
        if (fromR == 4 && toR == 4) 
        {
            outConnType = CONN_LIFT2;
            return true;
        }
    }
    return false;
}


bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)

{
  (void) targetFloor;
  (void) targetRoom;
 if (connType == CONN_LOCKED_DOOR)
  {
    if (hasItem(inventory, inventoryCount, ENT_MASTER_KEY))
     {
       return true;
     }
    return false;
  }
    if (connType == CONN_LIFT2) 
    {
      bool hasLiftPass = hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
      if (lift2Operational && hasLiftPass) 
        {
         return true;
        }
        if (emergencyTripsLeft > 0) 
        {
         return true;
        }
        return false;
    }
    if (connType == CONN_DOOR ||connType == CONN_WINDOW ||connType == CONN_STAIRS ||connType == CONN_LIFT1) 
     {
        return true;
     }
    return false;
}
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
  energy = energy + deltaEnergy;
  time = time + deltaTime;
  energy = clampInt(energy, 0, MAX_ENERGY);
  time = clampInt(time, 0, MAX_TIME);
}
void applyScoreDelta(int& score, int deltaScore)
{
    score = score + deltaScore;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
  int i=0; 
  while(i < inventoryCount)
    {
        if(inventory[i] == itemSymbol)
      {
          return true;
      }
        i++;
    }
    return false;
}
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    if(inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false;
    }
    else 
    {
        inventory[inventoryCount]=itemSymbol;
    inventoryCount ++;
    return true;
    }
    
}
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
    int item = -1;
    for(int i=0; i<inventoryCount; i++)
    {
        if (inventory [i] == itemSymbol)
        {
            item =i;
        break;
        }
    }
    if (item == -1)
    {
        return false;
    }
    inventory[item]=inventory[inventoryCount - 1];
    inventoryCount--;
    return true;

}

