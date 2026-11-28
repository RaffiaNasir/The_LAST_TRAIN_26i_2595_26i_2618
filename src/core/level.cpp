#include "level.h"
#include "util.h"
#include<iostream>
#include<fstream>
#include <cstdlib>
#include<string>
using namespace std;

bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);
    if(!file){
        return false;
    }
    string line;
    for( int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            entityCounts[i][j]=0;}}
    for(int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR - 1;j++){
           horizontalConn[i][j]=CONN_NONE;
        }
    }   
    for( int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++){
             roomEntities[i][j][k]=ENT_NONE;  
            }
        }
    }    
    
    int floorfound=0;
    bool found[NUM_FLOORS];
    for(int i=0;i<NUM_FLOORS;i++){
    found[i]=false;
}
    while (getline(file,line)){
        if(!line.empty() && line[line.length()-1]=='\r'){
            line.pop_back();
        }
        if(line.length() >56 && line[10]=='F'){
           int Floor=line[11]-'0';
        if(Floor < 1 || Floor > NUM_FLOORS){
        continue;          // not a real floor number, skip this line
         }
        int row=Floor-1;
        if(found[row]){
         continue;          // this floor was already read, skip
         }
        found[row]=true;
           horizontalConn[row][0]=line[20];
           horizontalConn[row][1]=line[32];
           horizontalConn[row][2]=line[44];
           if (horizontalConn[row][1] == '1') {
           horizontalConn[row][1] = CONN_NONE;
}
    string items;
    getline(file,items);
    if(!items.empty() && items[items.length() -1]=='\r'){
        items.pop_back();

    }
    for( int c=9;c< 56 && c<(int)items.length();c++){
        if(items[c]!=' '&&items[c]!='|'){
            int room;
            if(c<20){
                room=0;
            }
            else if(c<32){
                room=1;}
            else if(c<44){
                room=2;
            }
            else
            room=3;
            if(entityCounts[row][room] < MAX_ENTITIES_PER_ROOM){
                       int slot=entityCounts[row][room];
                       roomEntities[row][room][slot]=items[c];
                       entityCounts[row][room]++;
                           if(items[c]==ENT_ENERGY_PACK && entityCounts[row][room] < MAX_ENTITIES_PER_ROOM){
        roomEntities[row][room][entityCounts[row][room]]=items[c];
        entityCounts[row][room]++;
    }

            }
        }
    }
    floorfound++;

        
        }



    }
    if(floorfound != NUM_FLOORS){
        return false;
    }
    return true;
    
}
const char* getEntityName(char entitySymbol){
    switch(entitySymbol){
        case ENT_MASTER_KEY:
            return "Master Key";
        case ENT_ENERGY_PACK:
            return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT:
            return "Emergency Toolkit";
        case ENT_CLUE_4:
            return "Clue Digit 4";
        case ENT_FUSE:
            return "Fuse";
        case ENT_CAT:
            return "Cat";
        case ENT_CONTROL_PANEL:
            return "Control Panel";
        case ENT_LIFT_PASS:
            return "Lift Pass";
        case ENT_PASSENGER:
            return "Passenger";
        case ENT_MEDICAL_KIT:
            return "Medical Kit";
        case ENT_EMERGENCY_CARD:
            return "Emergency Access Card";
        case ENT_CLUE_2:
            return "Clue Digit 2";
        case ENT_CLUE_7:
            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY:
            return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:
            return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN:
            return "Observation Token";
        default:
            return "Unknown";
    }
}
bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){
    (void)horizontalConn;

    if(startFloor >= 1 && startFloor <= NUM_FLOORS && startRoom >= 1 && startRoom <= ROOMS_PER_FLOOR){
        return true;
    }
    return false;
}
bool loadInitialState(const char* filename,int& playerFloor, int& playerRoom, int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft){
    ifstream file(filename);
    if(!file){
        return false;
    }

    // safe starting values
    playerFloor = 1;
    playerRoom = 1;
    score = 0;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    for(int i = 0; i < MAX_INVENTORY_CAPACITY; i++){
        inventory[i] = ENT_NONE;
    }
    for(int i = 0; i < NUM_OBJECTIVES; i++){
        objectives[i] = false;
    }

    string line;
    while(getline(file, line)){

        // remove hidden \r at the end
        if(!line.empty() && line[line.length()-1] == '\r'){
            line.pop_back();
        }

        // skip lines with no colon
        int colonPos = line.find(':');
        if(colonPos == -1){
            continue;
        }

        // split into key and value
        string key = line.substr(0, colonPos);
        string value = "";
        if(colonPos + 1 < (int)line.length()){
            value = line.substr(colonPos + 1);
        }

        // remove spaces at the start of value
        while(value.length() > 0 && value[0] == ' '){
            value.erase(0, 1);
        }
        // remove spaces at the end of value
        while(value.length() > 0 && value[value.length()-1] == ' '){
            value.pop_back();
        }
        // remove spaces at the end of key
        while(key.length() > 0 && key[key.length()-1] == ' '){
            key.pop_back();
        }

        if(key == "INITIAL_ENERGY"){
            energy = atoi(value.c_str());
        }
        else if(key == "INITIAL_TIME"){
            time = atoi(value.c_str());
        }
        else if(key == "INITIAL_SCORE"){
            score = atoi(value.c_str());
        }
        else if(key == "PASSENGER_RESCUED"){
            objectives[OBJ_PASSENGER_RESCUED] = (value == "YES");
        }
        else if(key == "CAT_RESCUED"){
            objectives[OBJ_CAT_SECURED] = (value == "YES");
        }
        else if(key == "CABINET_UNLOCKED"){
            objectives[OBJ_CABINET_UNLOCKED] = (value == "YES");
        }
        else if(key == "TRAIN_KEY_COLLECTED"){
            objectives[OBJ_TRAIN_KEY] = (value == "YES");
        }
        else if(key == "FUSE_INSTALLED"){
            objectives[OBJ_FUSE_INSTALLED] = (value == "YES");
        }
        else if(key == "LIFT_PASS_COLLECTED"){
            objectives[OBJ_LIFT_PASS] = (value == "YES");
        }
        else if(key == "TRAIN_PREPARED"){
            objectives[OBJ_TRAIN_PREPARED] = (value == "YES");
        }
        // every other key is ignored on purpose
    }

    // keep numbers inside the allowed limits
    energy = clampInt(energy, 0, MAX_ENERGY);
    time = clampInt(time, 0, MAX_TIME);
    if(score < 0){
        score = 0;
    }

    return true;
}