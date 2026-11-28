#include "logger.h"
#include "util.h"
#include <iostream>
using namespace std;
#include<fstream>
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){

                         
ofstream file(filename);
if(!file){
    return false;
}
if(inventoryCount<0 || inventoryCount>MAX_INVENTORY_CAPACITY){
    return false;
}
file<<playerFloor<<endl;
file<<playerRoom<<endl;
file<<energy<<endl;
file<<time<<endl;
file<<score<<endl;
file<<emergencyTripsLeft<<endl;
file<<inventoryCount<<endl;
for(int i=0;i<inventoryCount;i++){
   file<<(int)inventory[i]<<endl;


}
for(int i=0;i<NUM_OBJECTIVES;i++){
    if(objectives[i]==true){
    file<<1<<endl;}
    else
    file<<0<<endl;


}
for(int f=0;f<NUM_FLOORS;f++){
    for(int r=0;r<ROOMS_PER_FLOOR;r++){
        int count=entityCounts[f][r];
    if(count<0 || count> MAX_ENTITIES_PER_ROOM)
    return false;
    file<<count<<endl;
    for(int k=0;k<count;k++){
        file<<(int)roomEntities[f][r][k]<<endl;}
    }

    }
    if(!file){
    return false;
     }
    file.close();
    return true;
}
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
ifstream file(filename);
if(!file){
    return false;
}          
int tFloor;
int tRoom;
int tEnergy;
int tTime;
int tScore;
int tTrips;
int tCount;
char tInv[MAX_INVENTORY_CAPACITY];   
bool tObj[NUM_OBJECTIVES];
char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int tCnt[NUM_FLOORS][ROOMS_PER_FLOOR];

if(!(file >> tFloor)){
    return false;
}
if(!(file >> tRoom)){
    return false;
}
if(!(file >> tEnergy)){
    return false;
}
if(!(file >> tTime)){
    return false;
}
if(!(file >> tScore)){
    return false;
}
if(!(file >> tTrips)){
    return false;
}
if(!(file >> tCount)){
    return false;
}
if(tFloor<1 || tFloor>NUM_FLOORS){
    return false;
}

if(tRoom<1 || tRoom>ROOMS_PER_FLOOR){
    return false;
}

if(tEnergy<0 || tEnergy>MAX_ENERGY){
    return false;
}

if(tTime<0 || tTime>MAX_TIME){
    return false;
}

if(tScore<0){
    return false;
}

if(tTrips<0 || tTrips>3){
    return false;
}

if(tCount<0 || tCount>MAX_INVENTORY_CAPACITY){
    return false;
}
for(int i=0;i<tCount;i++){

    int number;

    if(!(file >> number)){
        return false;
    }

    tInv[i] = (char)number;
}
for(int i=0;i<NUM_OBJECTIVES;i++){
    int number;
    if(!(file>>number)){
        return false;
    }
    if(number!=1 && number!=0){
        return false;
    }
    if(number==1){
        tObj[i]=true;
    }
    else
    tObj[i]=false;
}
for(int f=0;f<NUM_FLOORS;f++){
    for(int r=0;r<ROOMS_PER_FLOOR;r++){
        if(!(file>>tCnt[f][r])){
            return false;
        }

        if(tCnt[f][r]<0 || tCnt[f][r]>MAX_ENTITIES_PER_ROOM){
            return false;
    }
    for(int k=0;k<tCnt[f][r];k++){
        int number;
        if(!(file>>number)){
            return false;}

         tEnt[f][r][k] = (char)number;
        }

    }
}
playerFloor = tFloor;
playerRoom = tRoom;
energy = tEnergy;
time = tTime;
score = tScore;
emergencyTripsLeft = tTrips;
inventoryCount = tCount;
for(int i=0; i<tCount; i++){
    inventory[i] = tInv[i];
}
for(int i=0; i<NUM_OBJECTIVES; i++){
    objectives[i] = tObj[i];
}
for(int f=0; f<NUM_FLOORS; f++){
    for(int r=0; r<ROOMS_PER_FLOOR; r++){
        entityCounts[f][r] = tCnt[f][r];
        for(int k=0; k<tCnt[f][r]; k++){
            roomEntities[f][r][k] = tEnt[f][r][k];

        }
    }
}
return true;
}
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory){

    // open the file for writing
    ofstream file(filename);
    if(!file){
        cout << "file not opened" << endl;
        return;
    }

    // the 16 goal names, in the same order as the objectives
    const char* names[NUM_OBJECTIVES] = {
        "Master Key collected",
        "Clue digit 4 found",
        "Clue digit 2 found",
        "Clue digit 7 found",
        "Cabinet unlocked",
        "Train Key acquired",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 active",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    // title
    file << "THE LAST TRAIN - GAME SUMMARY" << endl;

    // result line (must contain VICTORY or DEFEAT)
    if(victory == true){
        file << "Result: VICTORY" << endl;
    }
    else{
        file << "Result: DEFEAT" << endl;
    }

    // score, energy and time
    file << "Score: " << score << " (best possible is 520)" << endl;
    file << "Remaining energy: " << remainingEnergy << endl;
    file << "Remaining time: " << remainingTime << endl;

    // counter for finished goals
    int done = 0;

    // one line for each goal: name + YES or NO
    for(int i = 0; i < NUM_OBJECTIVES; i++){
        file << names[i] << ": ";
        if(objectives[i] == true){
            file << "YES" << endl;
            done = done + 1;
        }
        else{
            file << "NO" << endl;
        }
    }

    // how many goals were finished
    file << "Goals finished: " << done << " out of " << NUM_OBJECTIVES << endl;

    // close the file
    file.close();
    
}





















 
