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
Run from the main project folder:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Commands inside the game
move <floor> <room>, inspect, collect <symbol>, use <symbol>,
unlock <code>, save, load, map, goals, help, quit

## Check that the game is deterministic
Run the same commands twice and compare the results:
```bash
./last_train < data/test_commands.txt > out/run1.txt
./last_train < data/test_commands.txt > out/run2.txt
diff out/run1.txt out/run2.txt
```
If `diff` prints nothing, both runs are identical.

## Output files
- `out/savegame.txt` - saved game
- `out/game_summary.txt` - final report