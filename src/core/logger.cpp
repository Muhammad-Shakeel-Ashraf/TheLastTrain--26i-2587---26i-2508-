
#include<fstream>
#include "logger.h"
#include "util.h"

static void readToken(const char* line, int& pos, char* out, int outSize) {
    while (line[pos] == ' ' || line[pos] == '\t') {
        pos++;
    }                         
    int n = 0;
    while (line[pos] != '\0' && line[pos] != ' ' && line[pos] != '\t') {
        if (n < outSize - 1) {
            out[n] = line[pos];
            n++;
        }
        pos++;
    }
    out[n] = '\0';
}


static int readInt(const char* line, int& pos) {
    char tok[MAX_NAME_LEN];
    readToken(line, pos, tok, MAX_NAME_LEN);

    int sign = 1;
    int i = 0;
    if (tok[0] == '-') {
        sign = -1;
        i = 1;
    }
    int value = 0;
    while (tok[i] >= '0' && tok[i] <= '9') {
        value = value * 10 + (tok[i] - '0');
        i++;
    }
    return sign * value;
}


bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    std::ofstream out(filename);
    if (!out) {
        return false;
    }

    out << "PLAYER_FLOOR: " << playerFloor << "\n";
    out << "PLAYER_ROOM: " << playerRoom << "\n";
    out << "ENERGY: " << energy << "\n";
    out << "TIME: " << time << "\n";
    out << "SCORE: " << score << "\n";
    out << "EMERGENCY_TRIPS: " << emergencyTripsLeft << "\n";

    out << "INVENTORY_COUNT: " << inventoryCount << "\n";
    out << "INVENTORY: ";
    for (int i = 0; i < inventoryCount; i++) {
        out << inventory[i];
    }
    out << "\n";

    out << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        out << (objectives[i] ? '1' : '0');
    }
    out << "\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            out << "ROOM " << f << " " << r << " " << entityCounts[f][r];
            for (int e = 0; e < entityCounts[f][r]; e++) {
                out << " " << roomEntities[f][r][e];
            }
            out << "\n";
        }
    }

    return out.good();
}



bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    std::ifstream in(filename);
    if (!in) {
        return false;
    }


    inventoryCount = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
        }
    }

    bool sawPlayerFloor = false;
    bool sawPlayerRoom = false;
    bool sawEnergy = false;

    char line[MAX_LINE_LEN];
    while (in.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);

        int pos = 0;
        char key[MAX_NAME_LEN];
        readToken(line, pos, key, MAX_NAME_LEN);
        if (key[0] == '\0') {
            continue;  
        }

        if (stringEquals(key, "PLAYER_FLOOR:")) {
            playerFloor = readInt(line, pos);
            sawPlayerFloor = true;
        } else if (stringEquals(key, "PLAYER_ROOM:")) {
            playerRoom = readInt(line, pos);
            sawPlayerRoom = true;
        } else if (stringEquals(key, "ENERGY:")) {
            energy = readInt(line, pos);
            sawEnergy = true;
        } else if (stringEquals(key, "TIME:")) {
            time = readInt(line, pos);
        } else if (stringEquals(key, "SCORE:")) {
            score = readInt(line, pos);
        } else if (stringEquals(key, "EMERGENCY_TRIPS:")) {
            emergencyTripsLeft = readInt(line, pos);
        } else if (stringEquals(key, "INVENTORY_COUNT:")) {
            inventoryCount = readInt(line, pos);
            if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) {
                inventoryCount = 0;
            }
        } else if (stringEquals(key, "INVENTORY:")) {
            char items[MAX_INVENTORY_CAPACITY + 1];
            readToken(line, pos, items, MAX_INVENTORY_CAPACITY + 1);
            for (int i = 0; i < inventoryCount && items[i] != '\0'; i++) {
                inventory[i] = items[i];
            }
        } else if (stringEquals(key, "OBJECTIVES:")) {
            char bits[NUM_OBJECTIVES + 1];
            readToken(line, pos, bits, NUM_OBJECTIVES + 1);
            for (int i = 0; i < NUM_OBJECTIVES && bits[i] != '\0'; i++) {
                objectives[i] = (bits[i] == '1');
            }
        } else if (stringEquals(key, "ROOM")) {
            int f = readInt(line, pos);
            int r = readInt(line, pos);
            int count = readInt(line, pos);


            if (f < 0 || f >= NUM_FLOORS || r < 0 || r >= ROOMS_PER_FLOOR) {
                return false;
            }
            if (count < 0 || count > MAX_ENTITIES_PER_ROOM) {
                return false;
            }

            entityCounts[f][r] = count;
            for (int e = 0; e < count; e++) {
                char tok[MAX_NAME_LEN];
                readToken(line, pos, tok, MAX_NAME_LEN);
                roomEntities[f][r][e] = tok[0];
            }
        }
    }


    if (!sawPlayerFloor || !sawPlayerRoom || !sawEnergy) {
        return false;
    }


    if (playerFloor < 0 || playerFloor >= NUM_FLOORS ||
        playerRoom < 0 || playerRoom >= ROOMS_PER_FLOOR) {
        return false;
    }

    return true;
}



void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
    std::ofstream out(filename);
    if (!out) {
        return;
    }

    out << "THE LAST TRAIN - GAME SUMMARY\n";
    out << "=============================\n";
    out << "Result: " << (victory ? "VICTORY" : "DEFEAT") << "\n";
    out << "Final Score: " << score << "\n";
    out << "Remaining Energy: " << remainingEnergy << "\n";
    out << "Remaining Time: " << remainingTime << "\n\n";

    out << "Objectives:\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        out << (objectives[i] ? "[x] " : "[ ] ") << "Objective " << i << "\n";
    }
}

// File persistence for savegame.txt and game_summary.txt using primitive variables
