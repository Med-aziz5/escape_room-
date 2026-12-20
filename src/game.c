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
    int i;
    if (!g) return;
    g->username[0] = '\0';
    g->puzzleHead = NULL;
    g->current = NULL;
    g->currentRoom = 0;
    g->hintsUsed = 0;
    for (i = 0; i < MAX_ROOMS; i++) g->hintsPerRoom[i] = 0;
    g->score = 0;
    g->feedback[0] = '\0';
    g->feedbackOk = 0;
    g->finished = 0;
    g->attempts = NULL;
}

int GetScore(const Game *g)
{
    /* Score is computed from the attempt list and hints used.
       - Each solved room is worth 100.
       - Each wrong answer costs 10 (counted per room).
       - Each hint costs 20.
       - A solved room is worth at least 10. */
    const Puzzle *p;
    const Attempt *a;
    int score = 0;
    int wrongCount;
    int solved;
    int roomScore;

    if (!g) return 0;

    /* Walk the puzzle list (rooms) and look up attempts for each room. */
    for (p = g->puzzleHead; p != NULL; p = p->next)
    {
        wrongCount = 0;
        solved = 0;

        /* Walk the attempt history linked list for this room. */
        for (a = g->attempts; a != NULL; a = a->next)
        {
            if (strcmp(a->room, p->title) == 0)
            {
                if (a->correct) solved = 1;
                else wrongCount++;
            }
        }

        if (solved)
        {
            roomScore = 100 - (wrongCount * 10);
            if (roomScore < 10) roomScore = 10; /* minimum per solved room */
            score += roomScore;
        }
    }

    score -= g->hintsUsed * 20;
    if (score < 0) score = 0;
    return score;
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
    int i;
    if (!g) return;

    /* Clear old attempt history when starting fresh. */
    if (g->attempts)
    {
        FreeAttempts(g->attempts);
        g->attempts = NULL;
    }

    copyText(g->username, MAX_NAME, username);
    g->hintsUsed = 0;
    for (i = 0; i < MAX_ROOMS; i++) g->hintsPerRoom[i] = 0;
    g->current = g->puzzleHead;
    g->currentRoom = g->puzzleHead ? 1 : 0;
    g->finished = (g->puzzleHead == NULL);
    g->score = GetScore(g);
    copyText(g->feedback, FEEDBACK_LEN, g->puzzleHead ? "Good luck, agent." : "No puzzles loaded.");
    g->feedbackOk = (g->puzzleHead != NULL);
}

int SubmitAnswer(Game *g, const char *answer)
{
    int correct;

    if (!g || !g->current) return -1;
    if (!answer || answer[0] == '\0')
    {
        copyText(g->feedback, FEEDBACK_LEN, "Type an answer first.");
        g->feedbackOk = 0;
        return 0;
    }

    correct = CheckAnswer(g->current->answer, answer);

    /* Record every submitted answer in the attempt history linked list. */
    g->attempts = AddAttempt(g->attempts, g->current->title, answer, correct);

    if (correct)
    {
        /* Correct: advance the puzzle pointer to the next node. */
        g->current = g->current->next; /* linked-list progression */
        g->score = GetScore(g);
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

    /* Wrong answer: score is recomputed from history (includes -10 penalty). */
    g->score = GetScore(g);
    copyText(g->feedback, FEEDBACK_LEN, "Wrong answer. Try again (-10).");
    g->feedbackOk = 0;
    return 0;
}

int UseHint(Game *g)
{
    int idx;
    if (!g || !g->current) return 0;
    g->hintsUsed++;
    idx = g->currentRoom - 1;
    if (idx >= 0 && idx < MAX_ROOMS) g->hintsPerRoom[idx]++;
    g->score = GetScore(g);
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
    if (g->attempts)
    {
        FreeAttempts(g->attempts);
        g->attempts = NULL;
    }
    g->current = NULL;
}
