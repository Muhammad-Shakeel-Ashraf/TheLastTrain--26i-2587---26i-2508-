#include "physics.h"
#include "util.h"
#include "state.h"
// Movement validation and resource adjustments without structures


bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType){

  outConnType = CONN_NONE;

  // check that room exists
  if (fromF < 0 || fromF >= NUM_FLOORS || toF < 0 || toF >= NUM_FLOORS) {
    return false;
  }
  if (fromR < 0 || fromR >= ROOMS_PER_FLOOR || toR < 0 || toR >= ROOMS_PER_FLOOR) {
    return false;
  }

  // checks that connection of rooms,if floor is same
  if (fromF == toF) {
    if (toR == fromR + 1) {    //wants to go the right room
      outConnType = horizontalConn[fromF][fromR];
    }
    else if (toR == fromR - 1) {   //wants to go left room
      outConnType = horizontalConn[fromF][toR];
    }
    else {
      return false;
    }
    return outConnType == CONN_DOOR || outConnType == CONN_WINDOW || outConnType == CONN_LOCKED_DOOR;
  }

  //  F1-F2, F2-F3, F4-F5,check taht the stairs connect the rooms or not,no stairs b/w F3-F4
  if (fromR == 0 && toR == 0) {
    if ((fromF == 0 && toF == 1) || (fromF == 1 && toF == 0) ||
        (fromF == 1 && toF == 2) || (fromF == 2 && toF == 1) ||
        (fromF == 3 && toF == 4) || (fromF == 4 && toF == 3)) {
      outConnType = CONN_STAIRS;
      return true;
    }
  }

  // lift 1 runs b/w F1-F2
  if ((fromF == 0 && toF == 1) || (fromF == 1 && toF == 0)) {
    outConnType = CONN_LIFT1;
    return true;
  }

  // lift 2 runs b/w F2-F4 and F4-F5
  bool fromLift2 = (fromF == 1 || fromF == 3 || fromF == 4);
  bool toLift2   = (toF == 1 || toF == 3 || toF == 4);
  if (fromLift2 && toLift2) {
    outConnType = CONN_LIFT2;
    return true;
  }

  return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational){

  // target room and floor must exist
  if (targetFloor < 0 || targetFloor >= NUM_FLOORS || targetRoom < 0 || targetRoom >= ROOMS_PER_FLOOR) {
    return false;
  }
  if (connType == CONN_DOOR || connType == CONN_WINDOW ||
      connType == CONN_STAIRS || connType == CONN_LIFT1) {   //no restrictions
    return true;
  }

  // locked door needs the Master Key
  if (connType == CONN_LOCKED_DOOR) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
  }

  // lift 2 works if repaired, or if emergency trips are left
  if (connType == CONN_LIFT2) {
    return lift2Operational || emergencyTripsLeft > 0;
  }

  // wall, nothing, or unknown
  return false;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
  energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
  time = clampInt(time + deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore){
  score = score + deltaScore;
  if (score < 0) {
    score = 0;
  }
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){
  for (int i = 0; i < inventoryCount; i++) {
    if (inventory[i] == itemSymbol) {
      return true;
    }
  }
  return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
  // check inventory space
  if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
    return false;
  }
  inventory[inventoryCount] = itemSymbol;
  inventoryCount++;
  return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
  for (int i = 0; i < inventoryCount; i++) {
    if (inventory[i] == itemSymbol) {
      // move the later items one step left
      for (int j = i; j < inventoryCount - 1; j++) {
        inventory[j] = inventory[j + 1];
      }
      inventoryCount--;
      return true;
    }
  }
  return false;
}

//I added this function to keep the records of objectives to be done
bool awardOnce(int& score, bool objectives[NUM_OBJECTIVES], int objectiveIndex, int points){
  if (objectives[objectiveIndex]) {
    return false;          // 
  }
  objectives[objectiveIndex] = true;   //save as true,means it was given
  applyScoreDelta(score, points);
  return true;
}

