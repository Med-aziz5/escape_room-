#ifndef GAME_H
#define GAME_H

#include "puzzles.h"
#include "history.h"

#define MAX_NAME 30
#define FEEDBACK_LEN 120
#define MAX_ROOMS 16

typedef struct {
    char username[MAX_NAME];
    Puzzle *puzzleHead;   /* head of the puzzle linked list (owns the nodes) */
    Puzzle *current;      /* current room node; NULL means escaped/finished */
    int currentRoom;      /* 1-based room number, for display/save later */
    int hintsUsed;        /* total hints used */
    int hintsPerRoom[MAX_ROOMS]; /* hints used per room (for save file) */
    int score;            /* displayed score (computed from history + hints) */
    char feedback[FEEDBACK_LEN];
    int feedbackOk;       /* 1 = success (green), 0 = error/info (red) */
    int finished;         /* 1 when all rooms are solved */
    Attempt *attempts;    /* head of attempt history linked list */
} Game;

/* Sets up an empty game state. Call before LoadGameData. */
void InitGame(Game *g);

/* Loads puzzles from file and resets progress to room 1.
   Returns 1 on success, 0 if puzzles could not be loaded. */
int LoadGameData(Game *g, const char *puzzlePath);

/* Starts a new game for a username (keeps loaded puzzles). */
void StartNewGame(Game *g, const char *username);

/* Tries an answer for the current room.
   Returns: 1 = correct, 0 = wrong, -1 = no active puzzle. */
int SubmitAnswer(Game *g, const char *answer);

/* Reveals the hint for the current room. Returns 1 on success. */
int UseHint(Game *g);

/* Recomputes score from attempt history and hints used. */
int GetScore(const Game *g);

/* Frees owned data (puzzles and attempts). Safe to call multiple times. */
void CleanupGame(Game *g);

#endif
