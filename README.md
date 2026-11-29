# The Locker Heist (CS-2004 OOP Project)

A console-based detective mystery and word-deduction game built in C++ using Object-Oriented Programming principles without STL containers.

## Project Structure
- `heist.h` — Enums, structs (`Tile`, `Clue`, `Location`), custom `DynamicArray<T>` template, and class declarations.
- `heist.cpp` — Method definitions, file parsers, operator overloads, polymorphism, and `GameEngine` logic.
- `main.cpp` — Entry point running the Singleton `GameEngine` with top-level `GameException` handling.
- `about.txt` — Game story, rules overview, and OOP concepts summary.
- `rules.txt` — Configurable turn limits, starting credibility, and penalties.
- `clue.txt` — Culprit profiles and target 7-letter / 8-letter words.
- `locations.txt` — Cottage rooms and Word 1 clue mappings.
- `characters.txt` — Suspects, victim, nationalities, and Word 2 clue mappings.
- `leader/scoreBoard.txt` — Persistent game history and scores.

## Compilation & Execution
Make sure you run the executable from the project root folder so the `.txt` files and `leader/scoreBoard.txt` load properly:

```bash
g++ -std=c++11 main.cpp heist.cpp -o heist
./heist
```
