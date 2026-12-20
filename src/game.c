#include "game.h"
#include <stdio.h>
#include <string.h>

/* Safe string copy that always null-terminates. */
static void copyText(char *dst, int dstSize, const char *src)
{
    int i;
    if (!dst || dstSize <= 0) return;
    if (!src) { dst[0] = '\0'; return; }
    for (i = 0; i < dstSize - 1 && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

void InitGame(Game *g)
{
    if (!g) return;
    g->username[0] = '\0';
    g->puzzleHead = NULL;
    g->current = NULL;
    g->currentRoom = 0;
    g->hintsUsed = 0;
    g->score = 0;
    g->feedback[0] = '\0';
    g->feedbackOk = 0;
    g->finished = 0;
}

int LoadGameData(Game *g, const char *puzzlePath)
{
    if (!g) return 0;

    /* Free any previous puzzle list before loading (safe reload). */
    if (g->puzzleHead)
    {
        FreePuzzles(g->puzzleHead);
        g->puzzleHead = NULL;
        g->current = NULL;
    }

    g->puzzleHead = LoadPuzzles(puzzlePath);
    if (!g->puzzleHead)
    {
        copyText(g->feedback, FEEDBACK_LEN, "Could not load puzzles. Check data/puzzles.txt.");
        g->feedbackOk = 0;
        g->finished = 0;
        g->currentRoom = 0;
        return 0;
    }

    g->current = g->puzzleHead;
    g->currentRoom = 1;
    g->finished = 0;
    copyText(g->feedback, FEEDBACK_LEN, "Solve the room to move forward.");
    g->feedbackOk = 1;
    return 1;
}

void StartNewGame(Game *g, const char *username)
{
    if (!g) return;
    copyText(g->username, MAX_NAME, username);
    g->hintsUsed = 0;
    g->score = 0;
    g->current = g->puzzleHead;
    g->currentRoom = g->puzzleHead ? 1 : 0;
    g->finished = (g->puzzleHead == NULL);
    copyText(g->feedback, FEEDBACK_LEN, g->puzzleHead ? "Good luck, agent." : "No puzzles loaded.");
    g->feedbackOk = (g->puzzleHead != NULL);
}

int SubmitAnswer(Game *g, const char *answer)
{
    if (!g || !g->current) return -1;
    if (!answer || answer[0] == '\0')
    {
        copyText(g->feedback, FEEDBACK_LEN, "Type an answer first.");
        g->feedbackOk = 0;
        return 0;
    }

    if (CheckAnswer(g->current->answer, answer))
    {
        /* Correct: award points and advance the puzzle pointer. */
        g->score += 100;
        g->current = g->current->next; /* linked-list progression */
        if (g->current == NULL)
        {
            g->finished = 1;
            copyText(g->feedback, FEEDBACK_LEN, "Access granted. You escaped!");
            g->feedbackOk = 1;
        }
        else
        {
            g->currentRoom++;
            copyText(g->feedback, FEEDBACK_LEN, "Correct! Next room unlocked.");
            g->feedbackOk = 1;
        }
        return 1;
    }

    /* Wrong answer: small penalty, but never below 0. */
    g->score -= 10;
    if (g->score < 0) g->score = 0;
    copyText(g->feedback, FEEDBACK_LEN, "Wrong answer. Try again (-10).");
    g->feedbackOk = 0;
    return 0;
}

int UseHint(Game *g)
{
    if (!g || !g->current) return 0;
    g->hintsUsed++;
    g->score -= 20;
    if (g->score < 0) g->score = 0;
    copyText(g->feedback, FEEDBACK_LEN, g->current->hint);
    g->feedbackOk = 0; /* hint text is shown as info/warning color */
    return 1;
}

void CleanupGame(Game *g)
{
    if (!g) return;
    if (g->puzzleHead)
    {
        FreePuzzles(g->puzzleHead);
        g->puzzleHead = NULL;
    }
    g->current = NULL;
}
