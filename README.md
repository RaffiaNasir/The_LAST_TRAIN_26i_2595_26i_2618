# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

**Team:** Hassaan (i262618) and Rafia Nasir (i262595)

## About the game
The Last Train is a deterministic, text-based rescue game written in C++.
The player explores a 5-floor building with 20 rooms. The goals are to:
- rescue the injured passenger (needs the Medical Kit) and the cat (needs the Cat Carrier),
- find the three clue digits (4, 2, 7) and unlock the cabinet with code 427 to get the Train Key,
- install the Fuse and collect the Lift Pass so Lift 2 works,
- prepare the train at F5-R2 before Energy or Time reaches 0.

Energy and Time start at 100 and 50. If either reaches 0, the mission fails.
The maximum score is 520.

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`), configuration (`initial-state.txt`) and test commands (`test_commands.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Architecture diagram (`Project_Diagram.jpg`), game loop flowchart (`Flowchart.png`) and console screenshot (`ConsoleUI.png`).

## Who wrote which file
- `level.cpp` (map and initial state loading), `logger.cpp` (save, load and summary report), `simulator.cpp` (game rules and game loop), `util.cpp` (helper functions): Hassaan
- `physics.cpp`, `switches.cpp`, `viewer_iface_core.cpp`: Rafia Nasir

## Build Instructions (g++ C++17)
Run from the main project folder:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Commands inside the game
- `move <floor> <room>` - go to a connected room
- `inspect` - search the room (finds clue digits)
- `collect <symbol>` - pick up an item
- `use <symbol>` - use an item (Fuse, Train Key)
- `unlock <code>` - enter the cabinet code
- `board` - board the train (at F5-R2)
- `status`, `objectives`, `save`, `load`, `help`, `quit`

## Costs of actions
| Action | Energy | Time |
|---|---|---|
| Move (door or stairs) | -2 | -1 |
| Move through a window | -3 | -2 |
| Lift journey | -4 | -3 |
| Inspect a room | -1 | -1 |
| Pick up an item | -1 | -1 |
| Use an item or enter the code | -1 | -1 |

Invalid or rejected actions cost nothing.

## Check that the game is deterministic
Run the same commands twice and compare the results:
```bash
./last_train < data/test_short.txt > out/run1.txt
./last_train < data/test_short.txt > out/run2.txt
diff out/run1.txt out/run2.txt
```
If `diff` prints nothing, both runs are identical.

## Output files
- `out/savegame.txt` - saved game
- `out/game_summary.txt` - final report
