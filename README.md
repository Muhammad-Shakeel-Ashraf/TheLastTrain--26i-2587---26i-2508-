# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```
How to play the game:
First of all you will choose your starting room.
There are main 10 commands to paly the game:
1.move floor room(e.g move 3 4),used to move to any room
2.inspect ,used to search the room
3.collet symbol(collect <),it is used to collect the entities.
4.use symbol(use *),to use any entity
5.unlock code(unlock 427),used to unlock the cabinet
6.map ,it is used to show the map of building
7.goals ,shows your objectives
8.save/load ,used to store the game state in a seperate file
9.help,used to display the commands description
10.quit,used to exit the game
Game Instructions
    you will never win the game.you will win the game only by starting with some specific rooms.so you have to complete all the objectives unless your time becomes 0 or even your energy.
How to Win 
    you are required to rescue the passenger and the cat and to prepare the train.You have to maximum 16 number of objectives.
Symbols of Entities
Symbol	Item:	
<	Master Key
)	Energy Pack	+25 energy
\	Emergency Toolkit	+15 energy
&	Observation Token	+15 time
4 2 7	Clue digits	Found with inspect
*	Fuse	Install at the Control Panel
;	Control Panel
(	Lift Pass	
$	Emergency Access Card	
%	Medical Kit	
!	Stranded Passenger	
~	Stranded Cat	
@	Cat Carrrier
^	Cabinet / Train Key

Connection Symbols:

D	Ordinary door
W	Window 
L	Locked door (needs the Master Key)
#	Solid wall (cannot be crossed)
S	Stairs between floors
L1 / L2	Lift 1 (floors 1 and 2) and Lift 2 (floors 2, 4 and 5)

To win the Game:
  follow the following path
    Start at the :1 2

collect <
move 2 1
move 3 1
move 3 2
collect *
inspect
move 3 3
move 3 4
use *
collect ( 
move 3 3 
move 3 2 
move 3 1
move 2 1 
move 5 4 
collect & 
move 5 3 
collect @
move 4 3
inspect
move 2 1 
move 3 1
move 3 2
move 3 3 
use @
move 3 2
move 3 1
move 2 1
move 4 2
collect %
move 4 1
use %
move 5 1
inspect
unlock 427
collect ^
move 5 2
use ^