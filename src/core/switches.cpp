#include "switches.h"
#include "util.h"
#include "physics.h"


static const int FLOOR_1 = 0;
static const int FLOOR_2 = 1;
static const int FLOOR_3 = 2;
static const int FLOOR_4 = 3;
static const int FLOOR_5 = 4;

bool canUseLift1(int fromFloor, int toFloor) {
    bool fromOk = (fromFloor == FLOOR_1 || fromFloor == FLOOR_2);
    bool toOk = (toFloor == FLOOR_1 || toFloor == FLOOR_2);
    return fromOk && toOk && fromFloor != toFloor;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool fromOk = (fromFloor == FLOOR_2 || fromFloor == FLOOR_4 || fromFloor == FLOOR_5);
    bool toOk = (toFloor == FLOOR_2 || toFloor == FLOOR_4 || toFloor == FLOOR_5);
    if (!fromOk || !toOk || fromFloor == toFloor) {
        return false;
    }

    if (lift2Operational) {
        return true;
    }

    return emergencyTripsLeft > 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {

    if (objectives[OBJ_FUSE_INSTALLED]) {
        return false;
    }

    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) {
        return false;
    }

    removeItem(inventory, inventoryCount, ENT_FUSE);

    objectives[OBJ_FUSE_INSTALLED] = true;
    applyScoreDelta(score, 20);
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        return false;
    }
    return stringEquals(enteredCode, "427");
}

