#ifndef SAVE_H
#define SAVE_H

#include "game.h"

/* save/save.txt format (human-readable, one field per line):
   USERNAME|<name>
   CURRENT_ROOM|<1-based room number>
   FINISHED|<0 or 1>
   HINTS_TOTAL|<number>
   ATTEMPT|<room title>|<0 or 1>|<answer text>
   (lines may appear in any order; unknown lines are ignored)

   Notes:
   - No pointers are stored. Continue rebuilds the current room by walking
     CURRENT_ROOM nodes from the puzzle list head, and rebuilds attempts by
     appending nodes to the history linked list.
   - Missing/empty/malformed files are handled safely (no crash). */

/* Saves the current game state to save/save.txt. Returns 1 on success. */
int SaveGame(const Game *g, const char *path);

/* Loads game state from save/save.txt into an already-initialized game
   that has puzzles loaded. Returns 1 on success, 0 on missing/invalid file. */
int LoadGame(Game *g, const char *path);

#endif
