#ifndef PUZZLES_H
#define PUZZLES_H

#include <stddef.h>

typedef struct Puzzle {
    char title[60];
    char question[240];
    char answer[64];
    char hint[120];
    struct Puzzle *next;
} Puzzle;

/* Loads puzzles from a text file (title|question|answer|hint per line).
   Returns the head of the list, or NULL on error / empty file. */
Puzzle *LoadPuzzles(const char *path);

/* Frees the whole puzzle list. */
void FreePuzzles(Puzzle *head);

/* Counts how many puzzles are in the list. */
int CountPuzzles(const Puzzle *head);

/* Returns the node at index (0-based), or NULL if out of range. */
Puzzle *GetPuzzleAt(Puzzle *head, int index);

/* Compares a player's answer with the correct one (case-insensitive, trims spaces).
   Returns 1 if correct, 0 if not. */
int CheckAnswer(const char *correct, const char *player);

#endif
