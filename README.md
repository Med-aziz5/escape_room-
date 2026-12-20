# Cyber Escape Room

A small single-player educational puzzle game written in **C** with **raylib** for Windows.  
The player is "locked" inside a fictional digital facility and must escape by solving 4 cybersecurity-themed rooms in order. Everything is simulated locally: there is no real networking, no real hacking, and no real credentials.

This is a class project with a small, readable scope. The teacher requirements are intentionally explicit: **one linked list is used for puzzles, one linked list is used for attempt history, and files are used for puzzle loading/saving**.

---

## 1. Quick demo checklist (for the teacher)

### Where is linked list #1?
- **Definition:** `include/puzzles.h` (`typedef struct Puzzle { ... struct Puzzle *next; } Puzzle;`)
- **Build/load from file:** `src/puzzles.c` -> `LoadPuzzles("data/puzzles.txt")` creates one node per puzzle line and links them in order.
- **Traversal / game progression:** `src/game.c` -> `SubmitAnswer()` advances with `g->current = g->current->next;` when an answer is correct. `g->current == NULL` means all rooms are solved.
- **Free:** `src/puzzles.c` -> `FreePuzzles()`; called by `CleanupGame()` on exit.

### Where is linked list #2?
- **Definition:** `include/history.h` (`typedef struct Attempt { ... struct Attempt *next; } Attempt;`)
- **Add node:** `src/history.c` -> `AddAttempt()` (`malloc` + append to end, keeps submission order).
- **Used by game:** `src/game.c` -> `SubmitAnswer()` records every submitted answer (correct or wrong) into the attempt list.
- **Read/traverse:** `src/game.c` -> `GetScore()` walks the attempt list to compute score; `src/main.c` -> `DrawAttemptHistory()` walks it to display history on the victory screen.
- **Free:** `src/history.c` -> `FreeAttempts()`; called by `CleanupGame()` on exit.

### Where is file handling?
- **Read-only puzzle file:** `src/puzzles.c` -> `LoadPuzzles()` uses `fopen`/`fgets`/`fclose` to read `data/puzzles.txt`.
- **Save file write/read:** `src/save.c` -> `SaveGame()` writes `save/save.txt`; `LoadGame()` reads it.
- **Safety:** every `fopen` result is checked. Missing/empty/malformed files do not crash the game; bad lines are skipped or the load is rejected with a safe message.

---

## 2. Current project status

Implemented (Steps 1-4):
- Menu screen (New Game, Continue, Leaderboard placeholder, Exit)
- Username entry screen (validation: not empty / not only spaces, max 29 chars)
- Reusable UI button
- Text input box (typing, backspace, max length, blinking cursor)
- Puzzle linked list loaded from `data/puzzles.txt`
- 4 rooms in order (Authentication, Cryptography, Forensics, Master Lock)
- Answer checking (case-insensitive, trims spaces)
- Hint button (-20 points, hint text shown)
- Attempt history linked list (every submitted answer recorded)
- Score computed from attempt history + hints used
- Victory screen with final score, hints used, attempt count, and attempt history
- Save/Continue (`save/save.txt`), auto-save after each submitted answer
- Missing/damaged file handling (no crash)

Not implemented yet (planned next):
- Step 5: room-unlocking polish / final room-specific behavior pass
- Step 6: leaderboard (`save/leaderboard.txt`) + full polish/edge-case testing

---

## 3. Build and run (Windows)

### Prerequisites

1. **GCC (MinGW / w64devkit)**
   - `build.bat` uses: `C:\raylib\w64devkit\bin`
2. **raylib**
   - Headers/library expected at: `C:\raylib\raylib\src`
   - Libraries linked: `raylib`, `opengl32`, `gdi32`, `winmm`

> If your raylib/w64devkit paths are different, edit `build.bat` or run the gcc command with your own paths.

### Build with the included script

From the project root:

```bat
build.bat
```

`build.bat` does:

```bat
set PATH=C:\raylib\w64devkit\bin;%PATH%
gcc src/*.c -o game.exe -Wall -Iinclude -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

### Manual build command

```bat
gcc src/*.c -o game.exe -Wall -Iinclude -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

### Run

```bat
.\game.exe
```

The working directory should be the project root (`CyberEscapeRoom/`) so relative paths like `data/puzzles.txt` and `save/save.txt` resolve correctly.

---

## 4. Controls

### Mouse
- Click menu buttons and room buttons (`Submit`, `Hint`, `Back`, etc.)

### Keyboard
- `Enter` = submit answer (room screen) / confirm username (username screen)
- `Esc` = back to menu
- `Backspace` = delete last character in the active text box
- Printable characters = typed into the active text box

---

## 5. Gameplay flow

1. **Menu**
   - `New Game` -> username screen
   - `Continue` -> loads `save/save.txt` and resumes
   - `Leaderboard` -> placeholder (Step 6)
   - `Exit` -> closes game
2. **Username screen**
   - Name is required (empty/spaces-only is rejected)
   - Max 29 characters
3. **Room screen**
   - Shows room number/title, question, score, hints used, text input
   - `Submit` checks the answer
   - `Hint` shows the room hint and applies hint penalty
   - Correct answer advances to next room
4. **Victory screen**
   - Appears when the last room is solved (`current == NULL`)
   - Shows final score, hints used, attempts count, and attempt history

---

## 6. Rooms / puzzle content

Puzzles are loaded from `data/puzzles.txt` in file order. Current rooms:

1. **Authentication**  
   Question: choose the strongest password from options.  
   Expected answer: `S!gma#92kL`

2. **Cryptography**  
   Question: decode `FDHVDU` (shift 3).  
   Expected answer: `CAESAR`

3. **Forensics**  
   Question: identify the suspicious log entry (A/B/C/D).  
   Expected answer: `C`

4. **Master Lock**  
   Question: combine clues from previous rooms.  
   Expected answer: `STRONG-CAESAR-45.9.1.7`

Answer comparison is case-insensitive and ignores leading/trailing spaces.

---

## 7. Scoring rules

Score is computed by `GetScore()` in `src/game.c` from the **attempt history linked list** + `hintsUsed` (not by ad-hoc-only increments).

Rules:
- Each solved room is worth **100 points**.
- Each wrong answer costs **-10 points** for that room.
- Each hint costs **-20 points**.
- A solved room is worth at least **10 points** (minimum floor per solved room).
- Total score never goes below **0**.

Example:
- Room 1 solved with 2 wrong attempts and 1 hint: `100 - (2*10) - 20 = 60`
- If penalties would push below 10 for a solved room, that room counts as 10.

---

## 8. Project structure

```text
CyberEscapeRoom/
├── build.bat                 # Windows build script
├── README.md                 # Project documentation
├── game.exe                  # Built executable (generated)
├── data/
│   └── puzzles.txt           # Puzzle data (read-only input)
├── save/
│   └── save.txt              # Runtime save file (created/updated by game)
├── include/
│   ├── game.h                # Game state + game logic API
│   ├── history.h             # Attempt linked-list node/API
│   ├── puzzles.h             # Puzzle linked-list node/API
│   ├── save.h                # Save/load API
│   └── ui.h                  # UI helpers (button/text input)
└── src/
    ├── main.c                # Window, screens, main loop (raylib)
    ├── ui.c                  # Button/text input implementation (raylib)
    ├── game.c                # Game rules, progression, scoring (no raylib)
    ├── history.c             # Attempt linked list implementation (no raylib)
    ├── puzzles.c             # Puzzle file loading + puzzle list (no raylib)
    └── save.c                # Save/load persistence (no raylib)
```

---

## 9. Architecture / design

### Separation of concerns
- **raylib UI layer:** `src/main.c`, `src/ui.c` (only files that include raylib)
- **Game logic/data layer:** `src/game.c`, `src/history.c`, `src/puzzles.c`, `src/save.c` (no raylib)

This keeps game rules testable/readable and makes the demo explanation easier.

### Main modules

- `main.c`
  - Initializes window and game state
  - Loads puzzles at startup
  - Runs the screen state machine (`MENU`, `USERNAME`, `ROOM`, `VICTORY`, ...)
  - Calls logic functions (`StartNewGame`, `SubmitAnswer`, `UseHint`, `SaveGame`, `LoadGame`)
- `ui.c`
  - `Button()` draws a button and returns click state
  - `DrawCentered()` centers text
  - `TextInput*` handles text input state, update, and drawing
- `puzzles.c`
  - Loads puzzle nodes from text file
  - Frees puzzle list
  - Provides answer comparison helper
- `history.c`
  - Stores submitted attempts as a singly linked list
- `game.c`
  - Owns game state (`Game` struct)
  - Starts/resets game
  - Validates/submits answers
  - Applies hint usage
  - Computes score from history
- `save.c`
  - Writes and reads save file
  - Rebuilds runtime state from saved data

---

## 10. Linked lists (detailed)

## Linked list #1: Puzzle list (`Puzzle`)

Defined in `include/puzzles.h`:

```c
typedef struct Puzzle {
    char title[60];
    char question[240];
    char answer[64];
    char hint[120];
    struct Puzzle *next;
} Puzzle;
```

### How it is built
- `LoadPuzzles(path)` opens `data/puzzles.txt`.
- For each valid line (`title|question|answer|hint`) it:
  - allocates a `Puzzle` node with `malloc` (checked),
  - copies fields safely,
  - appends to the end of the list (so room order matches file order).
- Returns the head pointer (or `NULL` if missing/empty/error).

### How it is used
- `Game.puzzleHead` owns the list head.
- `Game.current` points to the current room node.
- On correct answer: `current = current->next;`
- When `current` becomes `NULL`, the player has escaped (victory).

### How it is freed
- `FreePuzzles(head)` walks the list and frees every node.
- `CleanupGame()` calls it before program exit.

## Linked list #2: Attempt history (`Attempt`)

Defined in `include/history.h`:

```c
typedef struct Attempt {
    char room[60];
    char answer[64];
    int correct; /* 1 = correct, 0 = wrong */
    struct Attempt *next;
} Attempt;
```

### How it is built
- Every call to `SubmitAnswer()` creates a history record.
- `AddAttempt()` allocates a node with `malloc` (checked) and appends it to the end.
- This preserves the exact order of submissions.

### How it is used
- `GetScore()` traverses attempts to count wrong answers per solved room.
- `DrawAttemptHistory()` traverses attempts to show them on the victory screen.
- `SaveGame()` traverses attempts to write them to `save/save.txt`.
- `LoadGame()` rebuilds the list by calling `AddAttempt()` for each saved attempt line.

### How it is freed
- `FreeAttempts(head)` walks the list and frees every node.
- Called when starting a new game (to clear old history) and on exit.

---

## 11. File handling (detailed)

## `data/puzzles.txt` (read-only input)

Loaded at startup by `LoadPuzzles()` in `src/puzzles.c`.

### Format
One puzzle per line:

```text
title|question|answer|hint
```

### Rules
- `#` comment lines are ignored.
- blank lines are ignored.
- malformed/incomplete lines are skipped with a warning.
- answers are compared case-insensitively and with trimmed spaces.

### Example

```text
# title|question|answer|hint
Cryptography|Decode this message: FDHVDU  (shift each letter back by 3)|CAESAR|Move each letter back by 3.
```

## `save/save.txt` (runtime save file)

Written/read by `src/save.c`. Created automatically when starting/saving a game.

### Format (human-readable)
No pointers are stored.

```text
USERNAME|alice
CURRENT_ROOM|2
FINISHED|0
HINTS_TOTAL|1
HINTS_PER_ROOM|1,0,0,0
ATTEMPT|Authentication|0|wrongpass
ATTEMPT|Authentication|1|S!gma#92kL
```

### Fields
- `USERNAME` = player name
- `CURRENT_ROOM` = 1-based room number
- `FINISHED` = `1` if escaped, else `0`
- `HINTS_TOTAL` = total hints used
- `HINTS_PER_ROOM` = comma-separated hint counts per room
- `ATTEMPT` = one submitted answer (`room|correct|answer`)

### Continue / restore behavior
When loading:
- The save file is opened with `fopen` (missing file returns failure safely).
- Lines are parsed line-by-line; unknown/malformed lines are ignored.
- Attempts are rebuilt by appending nodes to the attempt linked list.
- Current room is restored by walking `CURRENT_ROOM - 1` nodes from the puzzle list head.
- Score is recomputed from restored history + hints.

### Error handling
- Missing save file: `Continue` shows a friendly message (no crash).
- Damaged/empty/incomplete save: load fails safely and game does not crash.
- Missing puzzle file: startup shows an error message on menu; game stays running.

---

## 12. Memory and safety notes

- Every `malloc` is checked before use.
- Every `fopen` is checked before use.
- Puzzle list and attempt list are freed on exit (`CleanupGame`).
- Old attempt history is freed when starting a new game.
- Strings are copied with bounds checks and null-termination helpers.
- The program uses fixed-size buffers and simple parsing to keep the code easy to explain.

---

## 13. Troubleshooting

### `gcc` not found
- Install w64devkit/MinGW and make sure `C:\raylib\w64devkit\bin` exists, or update `build.bat`.

### raylib header/library not found
- Check that `C:\raylib\raylib\src` contains raylib headers and library files.
- Update include/lib paths in `build.bat` if your installation is elsewhere.

### "Could not load puzzles..." on menu
- Make sure you run the game from the project root.
- Confirm `data/puzzles.txt` exists and is readable.

### Continue says no valid save
- This is normal if `save/save.txt` does not exist yet.
- Start a New Game and submit at least one answer (or start the game) to create/update save data.

### Strange characters / encoding issues
- Puzzle and save files are plain text. Keep them simple ASCII/UTF-8 text.

---

## 14. Notes for presentation (short script)

You can explain the project in this order:

1. **main.c / ui.c** handle window + drawing + input (raylib).
2. **puzzles.c** loads `data/puzzles.txt` into a **linked list** of rooms.
3. **game.c** checks answers and moves to the next room by `current = current->next`.
4. **history.c** stores every answer attempt in a second **linked list**.
5. **save.c** writes/reads `save/save.txt` so Continue works; it rebuilds state by walking the puzzle list and rebuilding the attempt list.
6. On exit, all lists are freed.

---

## 15. Known limitations / next steps

- Leaderboard screen is currently a placeholder (Step 6).
- Save stores one active save slot (`save/save.txt`).
- UI is text/primitives only (no external assets), by design.
- Next planned steps: Step 5 room polish and Step 6 leaderboard + final edge-case testing.
