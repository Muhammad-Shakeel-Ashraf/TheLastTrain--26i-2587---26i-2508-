#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <iomanip>
using namespace std;


const int PANEL_FLOOR     = 2;   // F3-R4: you have to install the fuse here
const int PANEL_ROOM      = 3;
const int PASSENGER_FLOOR = 3;   // F4-R1: here is the passenger.you have to rescue him
const int PASSENGER_ROOM  = 0;
const int CAT_FLOOR       = 2;   // F3-R3: cat is here.you have to rescue
const int CAT_ROOM        = 2;
const int TRAIN_FLOOR     = 4;   // F5-R2: here prepare the train
const int TRAIN_ROOM      = 1;

// defines the emergency trips of lift2
const int EMERGENCY_CARD_TRIPS = 2;

// save the game details and summary of the game
const char* const SAVE_FILE    = "out/savegame.txt";
const char* const SUMMARY_FILE = "out/game_summary.txt";


//the user should enter a number
// returns true only if the user enters a number
static bool readNumber(int& value) {      //scope only to this file
    if (cin >> value) {
        return true;
    }
  
    if (!cin.eof()) {                       //.eff checks the end of input 
        cin.clear();                        //.clear refreshes the cin function
        cin.ignore(1000, '\n');             //.ignore ignores the character input
    }
    return false;
}

//It is used to print the commands used in game
static void ShowCommands() {                             //scope only to this file
    cout << endl<<"Commands:"<<endl;
    cout << "  move <floor> <room>   go to a room (example: move 2 1)"<<endl;
    cout << "  inspect               search the current room"<<endl;
    cout << "  collect <symbol>      pick up an item (example: collect <)"<<endl;
    cout << "  use <symbol>          use the collected item"<<endl;
    cout << "  unlock <code>         unlock the cabinet (unlock code)"<<endl;
    cout << "  map                   show the building map"<<endl;
    cout << "  goals                 show the objectives"<<endl;
    cout << "  save / load           save or load the game"<<endl;
    cout << "  help                  show the command list"<<endl;
    cout << "  quit                  terminate the game"<<endl;
}
// handle the move command
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    char connType;

    // checks the direct connection of the rooms
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connType)) {
        cout << "You cannot directly move from here"<<endl;
        return false;
    }

    // It checks that the user is allowed to move or not
    //canTraverse checks that the rooms have any connection
    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational)) {
        if (connType == CONN_LOCKED_DOOR) {
            cout << "The door is locked.Unlock the door through master key"<<endl;
        }
        else if (connType == CONN_LIFT2) {
            cout << "Lift 2 is not working and you have no emergency trips left."<<endl;
        }
        else {
            cout << "You cannot go there"<<endl;
        }
        return false;
    }

    // costEnergy and costTime are used to change time and eregy according to the rules of config.h
    int costEnergy = COST_MOVE_ORDINARY_ENERGY;
    int costTime = COST_MOVE_ORDINARY_TIME;

    if (connType == CONN_WINDOW) {
        costEnergy = COST_MOVE_WINDOW_ENERGY;
        costTime = COST_MOVE_WINDOW_TIME;
        cout << "You climbed through the window>"<<endl;
    }
    else if (connType == CONN_LIFT1 || connType == CONN_LIFT2) {
        costEnergy = COST_MOVE_LIFT_ENERGY;
        costTime = COST_MOVE_LIFT_TIME;
        cout << "You used the lift"<<endl;
    }
    else if (connType == CONN_LOCKED_DOOR) {  //when unlocks the door using master key
        costEnergy = costEnergy + COST_ITEM_USE_ENERGY;
        costTime = costTime + COST_ITEM_USE_TIME;
        cout << "You successfully unlocked the door"<<endl;
    }

    // control the emergency trips of lift 2
    if (connType == CONN_LIFT2 && !lift2Operational) {
        emergencyTripsLeft--;
        cout << "You used emergency trip. Trips left: " << emergencyTripsLeft <<endl;
    }

    // change the values of energy and time 
    applyResourceDelta(energy, time, costEnergy, costTime);  //applyResourecDelta defined in physics.h,applies adds the case energy and time
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You current floor: " << (currentFloor + 1)   //in code room and floor are 0 based.
              << ", current Room " << (currentRoom + 1) << endl;
    return true;
}
//It defines the inspect command

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    cout << "You searched the room successfully"<<endl;
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME); //inspection also requires energy and time

    bool foundSomething = false;

    for (int i = 0; i < entityCount; i++) {
        char item = roomEntities[currentFloor][currentRoom][i];
        bool isNew = false;   // It stores the result of awarOnce

        if (item == ENT_CLUE_4) {
            isNew = awardOnce(score, objectives, OBJ_CLUE_4, SCORE_CLUE_FOUND);  //awardOnce is defined in physic.h,gives deltascores are applied are not
        }
        else if (item == ENT_CLUE_2) {
            isNew = awardOnce(score, objectives, OBJ_CLUE_2, SCORE_CLUE_FOUND);
        }
        else if (item == ENT_CLUE_7) {
            isNew = awardOnce(score, objectives, OBJ_CLUE_7, SCORE_CLUE_FOUND);
        }

        if (isNew) {
            cout << "You found a clue's digit: " << item <<endl;
            foundSomething = true;
        }
    }

    if (!foundSomething) {
        cout << "You find nothing on inspection."<<endl;
    }
    return true;   // always return true because the room is searched
}


// defines the collect command

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {

    // check the the item exists in that room
    int index = -1;
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[currentFloor][currentRoom][i] == itemSymbol) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        cout << "There is no such item here."<<endl;
        return false;
    }

    // auto items cannot be stored they are used
    bool autoItem = (itemSymbol == ENT_ENERGY_PACK ||
                     itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                     itemSymbol == ENT_OBSERVATION_TOKEN);

    // stored items are stored in inventory
    bool storedItem = (itemSymbol == ENT_MASTER_KEY ||
                       itemSymbol == ENT_FUSE ||
                       itemSymbol == ENT_LIFT_PASS ||
                       itemSymbol == ENT_MEDICAL_KIT ||
                       itemSymbol == ENT_EMERGENCY_CARD ||
                       itemSymbol == ENT_CABINET_TRAIN_KEY ||
                       itemSymbol == ENT_CAT_CARRIER);

    if (!autoItem && !storedItem) {
        if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7) {
            cout << "Clue digits are found by inspecting the room."<<endl;
        }
        else {
            cout << "Clue digits are not found"<<endl;
        }
        return false;
    }

    //the cabinet can be opened only once
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The key is locked in the cabinet. Enter the code first."<<endl;
        return false;
    }

    //checks the space in ventory
    if (storedItem && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        cout << "Your inventory has no space"<<endl;
        return false;
    }        //all the above conditions are used to check the specific inventory

    // what to do with auto items
    if (autoItem) {
        if (itemSymbol == ENT_ENERGY_PACK) {
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);                     //get the energy pack
            cout << "You got the Energy Pack: +" << BONUS_ENERGY_PACK << " [energy:"<<endl;
        }
        else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);                //get bounce on emergency toolkit
            cout << "You used the Emergency Toolkit: +" << BONUS_EMERGENCY_TOOLKIT << " [energy."<<endl;
        }
        else {
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);                //get time on observation token
            cout << "You use the Observation Token: +" << BONUS_OBSERVATION_TOKEN << " time."<<endl;
        }
    }      //add the items to the inventory
    else {
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        cout << "You picked up: " << getEntityName(itemSymbol) << "."<<endl;

        // to get the bounce score only once and make the objective true,awardOnce is used
        if (itemSymbol == ENT_MASTER_KEY) {
            awardOnce(score, objectives, OBJ_MASTER_KEY, SCORE_KEY_COLLECT);
        }
        else if (itemSymbol == ENT_LIFT_PASS) {
            awardOnce(score, objectives, OBJ_LIFT_PASS, SCORE_LIFT_PASS);
        }
        else if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
            awardOnce(score, objectives, OBJ_TRAIN_KEY, SCORE_TRAIN_KEY);
        }
        else if (itemSymbol == ENT_FUSE) {
            objectives[OBJ_FUSE_COLLECTED] = true;
        }
        else if (itemSymbol == ENT_CAT_CARRIER) {
            objectives[OBJ_CAT_CARRIER] = true;
        }
    }

    // remove the item from the item from the room
    for (int j = index; j < entityCount - 1; j++) {
        roomEntities[currentFloor][currentRoom][j] = roomEntities[currentFloor][currentRoom][j + 1]; //moves the values one index left
    }
    entityCount--;
    return true;
}


// define the use command

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {

    // The player must have the item
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        cout << "You don't have that item."<<endl;
        return false;
    }

    bool used = false;   // becomes true if the item is used

    //control panel (F3-R4),install fuse
    if (itemSymbol == ENT_FUSE && currentFloor == PANEL_FLOOR && currentRoom == PANEL_ROOM) {
        used = installFuseControlPanel(inventory, inventoryCount, objectives, score);  //installFuseControlpanel defined in switches.h,willreturn true
        if (used) {
            cout << "You installed the fuse."<<endl;
        }
    }
    // passenger rescued(F4-R1),emergency toolkit
    else if (itemSymbol == ENT_MEDICAL_KIT &&
             currentFloor == PASSENGER_FLOOR && currentRoom == PASSENGER_ROOM) {
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);                      //remove this item from inventory
        awardOnce(score, objectives, OBJ_PASSENGER_RESCUED, SCORE_RESCUE_PASSENGER); //keep the record and apply bounce
        cout << "You treated the passenger. The passenger is rescued!"<<endl;
        used = true;
    }
    // cat rescued(F3-R3),cat room
    else if (itemSymbol == ENT_CAT_CARRIER &&
             currentFloor == CAT_FLOOR && currentRoom == CAT_ROOM) {
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        awardOnce(score, objectives, OBJ_CAT_SECURED, SCORE_SECURE_CAT);
        cout << "You put the cat into carrier. The cat is safe!"<<endl;
        used = true;
    }
    // prepare the train (F5-R2),train_key room
    else if (itemSymbol == ENT_CABINET_TRAIN_KEY &&
             currentFloor == TRAIN_FLOOR && currentRoom == TRAIN_ROOM) {
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {  //check bot cat and passenger are rescued
            cout << "You cannot leave without passenger and cat!"<<endl;
            return false;
        }
        awardOnce(score, objectives, OBJ_TRAIN_PREPARED, SCORE_PREPARE_TRAIN);
        cout << "You prepared the train!"<<endl;
        used = true;
    }
    //unlock the door using master key
    else if (itemSymbol == ENT_MASTER_KEY) {
        cout << "The Master Key opens the locked door when you walk through it."<<endl;
    }
    else {
        cout << "Nothing happens here."<<endl;
    }

    // Only a successful use gets bounce
    if (used) {
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    }
    return used;
}

// unlock the cabinet using 427

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {

    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "The cabinet is already opened."<<endl;   //the cabinet can be opened only once
        return false;
    }

    // check the cabinet is in this room
    bool cabinetHere = false;
    for (int i = 0; i < entityCount; i++) {
        if (roomEntities[currentFloor][currentRoom][i] == ENT_CABINET_TRAIN_KEY) {
            cabinetHere = true;
        }
    }
    if (!cabinetHere) {
        cout << "There is no cabinet in this room."<<endl;
        return false;
    }

    // All three clue digits should be found
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        cout << "You did not find all digits"<<endl;
        return false;
    }

    if (!verifyCabinetCode(code, objectives)) {  //verifyCabinetCode defined in switches.h,verify the code
        cout << "Wrong code."<<endl;
        return false;
    }

    awardOnce(score, objectives, OBJ_CABINET_UNLOCKED, SCORE_CABINET_UNLOCK);
    cout << " The cabinet is open. You can collect the key."<<endl;
    return true;
}


//check the end conditions

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON] || objectives[OBJ_MISSION_FAILED]) {
        return true;
    }
    if (energy <= 0 || time <= 0) {
        return true;
    }
    return false;
}



//runsimulation is the main function of this project.it runs the game.

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    //user will choose the starting room
    cout << endl<<"Choose your starting room."<<endl;
    bool startChosen = false;
    while (!startChosen) {
        int f = 0;
        int r = 0;
        cout << "Enter floor (1-" << NUM_FLOORS << ") and room (1-" << ROOMS_PER_FLOOR
                  << "), for example 1 1: ";

        if (!readNumber(f) || !readNumber(r)) {
            if (std::cin.eof()) {
                return;   //it will end the game
            }
            cout << "Please enter two numbers."<<endl;
        }
        else if (validateStartingRoom(f - 1, r - 1, horizontalConn)) {
            playerFloor = f - 1;  //because the floor and room are 0 based.
            playerRoom = r - 1;
            startChosen = true;
        }
        else {
            cout << "You cannot start from here. Choose a room with an opening."<<endl;
        }
    }

    ShowCommands(); 

    bool quit = false;
    bool gameOver = false;

    while (!gameOver && !quit) {

        //checks the lift2 status
        if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS]) {
            objectives[OBJ_LIFT2_ACTIVE] = true;
        }
        // Show the current situation
        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);
        renderRoomDetails(playerFloor, playerRoom, roomEntities,
                          entityCounts[playerFloor][playerRoom]);
        renderAsciiBuilding(playerFloor, playerRoom);   
        ShowCommands();            

        // Read the command word
        char command[MAX_NAME_LEN];
        cout << endl<<"Command (type help): ";
        if (!(cin >> setw(MAX_NAME_LEN) >> command)) {
            quit = true;   // input ended
            continue;
        }
         clearScreen();

        // Run the matching handler
        if (stringEquals(command, "move")) {
            int f = 0;
            int r = 0;
            if (!readNumber(f) || !readNumber(r)) {
                cout << "Usage: move <floor> <room>   (example: move 2 1)"<<endl;
            }
            else if (f < 1 || f > NUM_FLOORS || r < 1 || r > ROOMS_PER_FLOOR) {
                cout << "This room does not exist."<<endl;
            }
            else {
                handleMoveCommand(f - 1, r - 1, playerFloor, playerRoom, energy, time,
                                  horizontalConn, inventory, inventoryCount,
                                  emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
            }
        }
        else if (stringEquals(command, "inspect")) {
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                 entityCounts[playerFloor][playerRoom], objectives, score);
        }
        else if (stringEquals(command, "collect")) {
            char symbol = ' ';
            cin >> symbol;
            bool collected = handleCollectCommand(symbol, playerFloor, playerRoom,
                                                  energy, time, score, roomEntities,
                                                  entityCounts[playerFloor][playerRoom],
                                                  inventory, inventoryCount, objectives);

            // The Emergency Access Card is turned into Lift 2 emergency trips
            if (collected && symbol == ENT_EMERGENCY_CARD) {
                removeItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
                emergencyTripsLeft = emergencyTripsLeft + EMERGENCY_CARD_TRIPS;
                cout << "The card gives you " << EMERGENCY_CARD_TRIPS
                          << " emergency trips on Lift 2."<<endl;
            }
        }
        else if (stringEquals(command, "use")) {
            char symbol = ' ';
            cin >> symbol;
            handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                             inventory, inventoryCount, objectives);
        }
        else if (stringEquals(command, "unlock")) {
            char code[MAX_NAME_LEN];
            cin >> setw(MAX_NAME_LEN) >> code;
            handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                       roomEntities, entityCounts[playerFloor][playerRoom]);
        }
        else if (stringEquals(command, "map")) {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (stringEquals(command, "goals")) {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "save")) {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts)) {
                cout << "Game saved."<<endl;
            }
            else {
                cout << "Could not save. Does the 'out' folder exist?"<<endl;
            }
        }
        else if (stringEquals(command, "load")) {
            // If the file is missing, nothing in the current game changes
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                cout << "Game loaded."<<endl;
            }
            else {
                cout << "Could not load the save file."<<endl;
            }
        }
        else if (stringEquals(command, "help")) {
            ShowCommands();
        }
        else if (stringEquals(command, "quit")) {
            quit = true;
        }
        else {
            cout << "Unknown command. Type help."<<endl;
        }

        // Mission complete: train prepared with the passenger and the cat safe
        if (objectives[OBJ_TRAIN_PREPARED] && objectives[OBJ_PASSENGER_RESCUED] &&
            objectives[OBJ_CAT_SECURED]) {
            awardOnce(score, objectives, OBJ_MISSION_WON, SCORE_MISSION_VICTORY);
        }

        // Is the game over? (won, or out of energy / time)
        if (checkEndConditions(energy, time, objectives)) {
            gameOver = true;
        }
    }

    //Results
    bool victory = objectives[OBJ_MISSION_WON];
    if (!victory) {
        objectives[OBJ_MISSION_FAILED] = true;
    }

    cout << endl<<"==========================================="<<endl;
    if (victory) {
        cout << " MISSION COMPLETE - THE TRAIN ESCAPES!"<<endl;
    }
    else if (energy <= 0) {
        cout << " You ran out of energy. Mission failed."<<endl;
    }
    else if (time <= 0) {
        cout << " You ran out of time. Mission failed."<<endl;
    }
    else {
        cout << " Game ended. Mission failed."<<endl;
    }
    cout << " Final score: " << score << endl;
    cout << "==========================================="<<endl;

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
}

