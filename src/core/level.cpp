#include "level.h"
#include "util.h"
#include <fstream>
#include <iostream>   // needed for std::cout

// Modular implementation using primitive arrays for map parsing and verification
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    std::ifstream file(filename);
    if (!file)
    {
        std::cout << "Error while opening: " << filename << "\n";
        return false;
    }

    // reset connections
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR - 1; j++)       //This loop is used to initialize the array as empty
        {
            horizontalConn[i][j] = CONN_NONE;
        }
    }

    // reset entities
    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            entityCounts[i][j] = 0;
            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)  //this loop is also used to initialize the arrays as empty
            {
                roomEntities[i][j][k] = ENT_NONE;
            }
        }
    }

    // this loop initialize the grid as empty
    //I used grid to store the data from the building.txt
    char grid[16][MAX_LINE_LEN];
    for (int i = 0; i < 16; i++)
    {
        for (int j = 0; j < MAX_LINE_LEN; j++)
        {
            grid[i][j] = ' ';
        }
    }

    char ch;
    int line = 0;
    int col = 0;    //This loop is used to read data from building.txt character by character
    while (line < 16 && file.get(ch))
    {
        if (ch == '\r')
        {
            continue;   
        }
        if (ch == '\n')
        {
            line++;   //used to conut the lines.
            col = 0;
        }
        else if (col < MAX_LINE_LEN)
        {
            grid[line][col] = ch;   //store the data from building.txt
            col++;
        }
    }
    file.close();

    // positions of things inside the grid (floor 1 is at the bottom of the file)
    int nameLine[NUM_FLOORS]            = {14, 11, 8, 5, 2};  //positons of the line showing the connection of rooms
    int itemLine[NUM_FLOORS]            = {15, 12, 9, 6, 3};  //positions of the lines having the entities
    int gapColumn[ROOMS_PER_FLOOR - 1]  = {20, 32, 44};  //It shows the border column of a room
    int roomColumn[ROOMS_PER_FLOOR]     = {9, 21, 33, 45}; //It shows the column where room starts

    // read doors / windows / locked doors / walls between rooms
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int g = 0; g < ROOMS_PER_FLOOR - 1; g++)
        {
            char c = grid[nameLine[f]][gapColumn[g]];
            if (c == CONN_DOOR || c == CONN_WINDOW || c == CONN_LOCKED_DOOR || c == CONN_SOLID_WALL)
            {
                horizontalConn[f][g] = c;
            }
        }
    }

    // read the items inside each room
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            for (int c = roomColumn[r]; c < roomColumn[r] + 11; c++)
            {
                char item = grid[itemLine[f]][c];
                if (item != ENT_NONE && entityCounts[f][r] < MAX_ENTITIES_PER_ROOM)
                {
                    roomEntities[f][r][entityCounts[f][r]] = item;
                    entityCounts[f][r]++;
                }
            }
        }
    }

    return true;
}

static int textToInt(const char* text)  //function to covert from text to integer.It has scope only to this file
{
    int result = 0;
    for (int i = 0; text[i] >= '0' && text[i] <= '9'; i++)
    {
        result = result * 10 + (text[i] - '0');
    }
    return result;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    std::ifstream file(filename);
    if (!file)
    {
        return false;
    }

    playerFloor = 0;  //I am using the floor and room 0 based 
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);

        int colon = -1;
        for (int i = 0; line[i] != '\0' && colon == -1; i++)
        {
            if (line[i] == ':')
            {
                colon = i;
            }
        }
        if (colon == -1)
        {
            continue;
        }

        char key[MAX_LINE_LEN];
        char value[MAX_LINE_LEN];
        for (int i = 0; i < colon; i++)
        {
            key[i] = line[i];   //to store the data left to the ':' from initialstate.txt 
        }
        key[colon] = '\0';

        int v = 0;
        for (int i = colon + 1; line[i] != '\0'; i++)
        {
            value[v] = line[i];   //to store the data right to the ':' from initialstate.txt
            v++;
        }
        value[v] = '\0';

        trimWhitespace(key);   //trimspace defined in util.h used to remove spaces
        trimWhitespace(value);

        bool isYes = stringEquals(value, "YES");

        if (stringEquals(key, "INITIAL_ENERGY")) //stringequals defined in util.h. used to check whether two strings are equal
        {
            energy = clampInt(textToInt(value), 0, MAX_ENERGY);
        }
        else if (stringEquals(key, "INITIAL_TIME"))
        {
            time = clampInt(textToInt(value), 0, MAX_TIME);  //clampint defined in util.h,used to keep the value in limit
        }
        else if (stringEquals(key, "INITIAL_SCORE"))
        {
            score = textToInt(value);
        }
        else if (stringEquals(key, "INITIAL_INVENTORY"))
        {
            inventoryCount = 0;
            if (!stringEquals(value, "NONE"))
            {
                for (int i = 0; value[i] != '\0'; i++)
                {
                    if (value[i] != ' ' && value[i] != ',' && inventoryCount < MAX_INVENTORY_CAPACITY)
                    {
                        inventory[inventoryCount] = value[i];
                        inventoryCount++;
                    }
                }
            }
        }
        else if (stringEquals(key, "PASSENGER_RESCUED"))
        {
            objectives[OBJ_PASSENGER_RESCUED] = isYes;
        }
        else if (stringEquals(key, "CAT_RESCUED"))
        {
            objectives[OBJ_CAT_SECURED] = isYes;
        }
        else if (stringEquals(key, "CLUES_COLLECTED"))
        {
            for (int i = 0; value[i] != '\0'; i++)
            {
                if (value[i] == '4')
                {
                    objectives[OBJ_CLUE_4] = true;
                }
                else if (value[i] == '2')
                {
                    objectives[OBJ_CLUE_2] = true;
                }
                else if (value[i] == '7')
                {
                    objectives[OBJ_CLUE_7] = true;
                }
            }
        }
        else if (stringEquals(key, "CABINET_UNLOCKED"))
        {
            objectives[OBJ_CABINET_UNLOCKED] = isYes;
        }
        else if (stringEquals(key, "TRAIN_KEY_COLLECTED"))
        {
            objectives[OBJ_TRAIN_KEY] = isYes;
        }
        else if (stringEquals(key, "FUSE_INSTALLED"))
        {
            objectives[OBJ_FUSE_INSTALLED] = isYes;
        }
        else if (stringEquals(key, "LIFT_PASS_COLLECTED"))
        {
            objectives[OBJ_LIFT_PASS] = isYes;
        }
        else if (stringEquals(key, "TRAIN_PREPARED"))
        {
            objectives[OBJ_TRAIN_PREPARED] = isYes;
        }
    }

    file.close();
    return true;
}




// Checks that the chosen starting room exists and is not completely cut off.
// Floors and rooms are 0-based here (F1 = 0, R1 = 0).
bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // range check
    if (startFloor < 0 || startFloor >= NUM_FLOORS ||
        startRoom < 0 || startRoom >= ROOMS_PER_FLOOR)
    {
        return false;
    }

    // gap g sits between room g and room g + 1, so a room touches
    // the gap on its left (startRoom - 1) and the gap on its right (startRoom)
    bool hasOpening = false;

    if (startRoom > 0)
    {
        char left = horizontalConn[startFloor][startRoom - 1]; //used to store the coonnection of left room
        if (left == CONN_DOOR || left == CONN_WINDOW || left == CONN_LOCKED_DOOR)
        {
            hasOpening = true;
        }
    }
    if (startRoom < ROOMS_PER_FLOOR - 1) 
    {
        char right = horizontalConn[startFloor][startRoom]; //used to start the connection of right room
        if (right == CONN_DOOR || right == CONN_WINDOW || right == CONN_LOCKED_DOOR)
        {
            hasOpening = true;
        }
    }

    return hasOpening;
}

// Returns a readable name for an item/entity symbol (used when printing rooms and inventory)
const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)  //this function will return the address of the entity symbol name
    {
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
          return "Stranded Cat";
        case ENT_CONTROL_PANEL:     
          return "Control Panel";
        case ENT_LIFT_PASS:        
          return "Lift Pass";
        case ENT_PASSENGER:         
          return "Stranded Passenger";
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

