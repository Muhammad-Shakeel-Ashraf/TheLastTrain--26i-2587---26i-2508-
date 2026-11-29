#include "viewer_iface.h"
#include "util.h"

#include <iostream>

// Terminal UI and dashboard rendering using primitive parameters.




static int clampValueForViewer(int val, int minVal, int maxVal)
{
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}


static void printProgressBar(int value, int maxValue)
{
    const int barWidth = 20;
    int filled = 0;
    if (maxValue > 0)
    {
        filled = clampValueForViewer(value * barWidth / maxValue, 0, barWidth);
    }

    std::cout << "[";
    for (int i = 0; i < barWidth; i++)
    {
        std::cout << (i < filled ? '#' : '-');
    }
    std::cout << "]";
}

static const char* getViewerEntityName(char symbol)
{
    if (symbol == ENT_MASTER_KEY)        return "Master Key";
    if (symbol == ENT_ENERGY_PACK)       return "Energy Pack";
    if (symbol == ENT_EMERGENCY_TOOLKIT) return "Emergency Toolkit";
    if (symbol == ENT_CLUE_4)            return "Clue Digit 4";
    if (symbol == ENT_FUSE)              return "Fuse";
    if (symbol == ENT_CAT)               return "Stranded Cat";
    if (symbol == ENT_CONTROL_PANEL)     return "Control Panel";
    if (symbol == ENT_LIFT_PASS)         return "Lift Pass";
    if (symbol == ENT_PASSENGER)         return "Stranded Passenger";
    if (symbol == ENT_MEDICAL_KIT)       return "Medical Kit";
    if (symbol == ENT_EMERGENCY_CARD)    return "Emergency Access Card";
    if (symbol == ENT_CLUE_2)            return "Clue Digit 2";
    if (symbol == ENT_CLUE_7)            return "Clue Digit 7";
    if (symbol == ENT_CABINET_TRAIN_KEY) return "Cabinet / Train Key";
    if (symbol == ENT_CAT_CARRIER)       return "Cat Carrier";
    if (symbol == ENT_OBSERVATION_TOKEN) return "Observation Token";
    return "Unknown";
}


static const char* const OBJECTIVE_LABELS[NUM_OBJECTIVES] = {
    "Master Key collected",
    "Clue Digit 4 found",
    "Clue Digit 2 found",
    "Clue Digit 7 found",
    "Cabinet unlocked",
    "Train key obtained",
    "Fuse collected",
    "Fuse installed",
    "Lift pass obtained",
    "Lift 2 active",
    "Passenger rescued",
    "Cat carrier obtained",
    "Cat secured",
    "Train prepared",
    "Mission won",
    "Mission failed"
};



void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    std::cout << "\n========== THE LAST TRAIN : DASHBOARD ==========\n";
    std::cout << "Location : Floor " << (playerFloor + 1)
              << ", Room " << (playerRoom + 1) << "\n";

    std::cout << "Energy   : ";
    printProgressBar(energy, MAX_ENERGY);
    std::cout << " " << energy << "/" << MAX_ENERGY << "\n";

    std::cout << "Time     : ";
    printProgressBar(time, MAX_TIME);
    std::cout << " " << time << "/" << MAX_TIME << "\n";

    std::cout << "Score    : " << score << "\n";
    std::cout << "Emergency trips left : " << emergencyTripsLeft << "\n";

    std::cout << "Inventory (" << inventoryCount << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventoryCount <= 0)
    {
        std::cout << "empty";
    }
    else
    {
        int shown = clampValueForViewer(inventoryCount, 0, MAX_INVENTORY_CAPACITY);
        for (int i = 0; i < shown; i++)
        {
            if (i > 0) std::cout << ", ";
            std::cout << getViewerEntityName(inventory[i]);
        }
    }
    std::cout << "\n";
    std::cout << "===============================================\n";
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    std::cout << "\n--- Room F" << (floor + 1) << "-R" << (room + 1) << " ---\n";

    int count = clampValueForViewer(entityCount, 0, MAX_ENTITIES_PER_ROOM);
    if (count == 0)
    {
        std::cout << "Nothing of interest here.\n";
        return;
    }

    std::cout << "You see:\n";
    for (int i = 0; i < count; i++)
    {
        char symbol = roomEntities[floor][room][i];
        if (symbol == ENT_NONE)
        {
            continue;
        }
        std::cout << "  - " << getViewerEntityName(symbol)  << " (" << symbol << ")\n";
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    const int cellWidth = 8;

    std::cout << "\n";
    // Print from the top floor down, like the building map
    for (int f = NUM_FLOORS - 1; f >= 0; f--)
    {
        // Separator line above this floor
        std::cout << "  +";
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            for (int k = 0; k < cellWidth; k++) std::cout << '-';
            std::cout << '+';
        }
        std::cout << "\n";

        // Room labels for this floor
        std::cout << "  |";
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            bool isPlayerHere = (f == playerFloor && r == playerRoom);
            if (isPlayerHere)
            {
                std::cout << "[ P ]   ";
            }
            else
            {
                std::cout << " F" << (f + 1) << "-R" << (r + 1) << "  ";
            }
            std::cout << '|';
        }
        std::cout << "\n";
    }

    // Bottom separator
    std::cout << "  +";
    for (int r = 0; r < ROOMS_PER_FLOOR; r++)
    {
        for (int k = 0; k < cellWidth; k++) std::cout << '-';
        std::cout << '+';
    }
    std::cout << "\n";
    std::cout << "  [ P ] = You are here\n";
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    std::cout << "\n--- Objectives ---\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        std::cout << (objectives[i] ? "[x] " : "[ ] ")
                  << OBJECTIVE_LABELS[i] << "\n";
    }
}

// Terminal UI and dashboard rendering using primitive parameters
