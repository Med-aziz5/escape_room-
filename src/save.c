/*
 * save.c - file persistence for Cyber Escape Room (no raylib)
 *
 * save/save.txt format (human-readable, one field per line):
 *   USERNAME|<name>
 *   CURRENT_ROOM|<1-based room number>
 *   FINISHED|<0 or 1>
 *   HINTS_TOTAL|<number>
 *   HINTS_PER_ROOM|<r1>,<r2>,<r3>,<r4>
 *   ATTEMPT|<room title>|<0 or 1>|<answer text>
 *
 * Rules:
 * - No pointers are stored.
 * - Continue rebuilds current room by walking CURRENT_ROOM nodes from the
 *   puzzle list head (linked-list traversal).
 * - Attempts are rebuilt by appending nodes to the history linked list.
 * - Missing/empty/malformed files return 0 (caller shows a message); no crash.
 * - Unknown lines are ignored so the format can grow safely.
 */
#include "save.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static void trimNewline(char *s)
{
    size_t len;
    if (!s) return;
    len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r'))
    {
        s[len - 1] = '\0';
        len--;
    }
}

static void safeCopy(char *dst, int dstSize, const char *src)
{
    int i;
    if (!dst || dstSize <= 0) return;
    if (!src) { dst[0] = '\0'; return; }
    for (i = 0; i < dstSize - 1 && src[i] != '\0'; i++) dst[i] = src[i];
    dst[i] = '\0';
}

int SaveGame(const Game *g, const char *path)
{
    FILE *f;
    const Attempt *a;
    int i;
    int count;

    if (!g || !path) return 0;

    f = fopen(path, "w");
    if (!f)
    {
        printf("Warning: could not write save file: %s\n", path);
        return 0;
    }

    fprintf(f, "USERNAME|%s\n", g->username);
    fprintf(f, "CURRENT_ROOM|%d\n", g->currentRoom);
    fprintf(f, "FINISHED|%d\n", g->finished ? 1 : 0);
    fprintf(f, "HINTS_TOTAL|%d\n", g->hintsUsed);

    /* Save hints used per room as a comma list. */
    count = CountPuzzles(g->puzzleHead);
    if (count > MAX_ROOMS) count = MAX_ROOMS;
    fprintf(f, "HINTS_PER_ROOM|");
    for (i = 0; i < count; i++)
    {
        fprintf(f, "%d%s", g->hintsPerRoom[i], (i + 1 < count) ? "," : "");
    }
    fprintf(f, "\n");

    /* Save attempt history (no pointers). */
    for (a = g->attempts; a != NULL; a = a->next)
    {
        fprintf(f, "ATTEMPT|%s|%d|%s\n", a->room, a->correct ? 1 : 0, a->answer);
    }

    fclose(f);
    return 1;
}

static void applyHintsPerRoom(Game *g, const char *value)
{
    char buf[128];
    char *tok;
    int i = 0;

    safeCopy(buf, (int)sizeof(buf), value);
    tok = strtok(buf, ",");
    while (tok && i < MAX_ROOMS)
    {
        g->hintsPerRoom[i] = atoi(tok);
        if (g->hintsPerRoom[i] < 0) g->hintsPerRoom[i] = 0;
        i++;
        tok = strtok(NULL, ",");
    }
}

int LoadGame(Game *g, const char *path)
{
    FILE *f;
    char line[512];
    char nameBuf[MAX_NAME];
    int roomNum = 0;
    int finished = 0;
    int hintsTotal = -1;
    int gotName = 0;
    int gotRoom = 0;
    int i;

    if (!g || !path || !g->puzzleHead) return 0;

    f = fopen(path, "r");
    if (!f)
    {
        /* Missing file is normal (no save yet) - not a crash. */
        return 0;
    }

    /* Reset progress/attempts before rebuilding from file. */
    if (g->attempts) { FreeAttempts(g->attempts); g->attempts = NULL; }
    nameBuf[0] = '\0';
    for (i = 0; i < MAX_ROOMS; i++) g->hintsPerRoom[i] = 0;

    while (fgets(line, sizeof(line), f))
    {
        char *key;
        char *value;
        char *p1;
        char *p2;
        char *p3;

        trimNewline(line);
        if (line[0] == '\0' || line[0] == '#') continue;

        /* Split key|value (value may contain more '|', e.g. attempts). */
        key = strtok(line, "|");
        value = strtok(NULL, "");
        if (!key || !value) continue; /* malformed line -> skip */

        if (strcmp(key, "USERNAME") == 0)
        {
            safeCopy(nameBuf, MAX_NAME, value);
            gotName = 1;
        }
        else if (strcmp(key, "CURRENT_ROOM") == 0)
        {
            roomNum = atoi(value);
            gotRoom = 1;
        }
        else if (strcmp(key, "FINISHED") == 0)
        {
            finished = atoi(value) ? 1 : 0;
        }
        else if (strcmp(key, "HINTS_TOTAL") == 0)
        {
            hintsTotal = atoi(value);
            if (hintsTotal < 0) hintsTotal = 0;
        }
        else if (strcmp(key, "HINTS_PER_ROOM") == 0)
        {
            applyHintsPerRoom(g, value);
        }
        else if (strcmp(key, "ATTEMPT") == 0)
        {
            /* ATTEMPT|room|correct|answer */
            char tmp[512];
            safeCopy(tmp, (int)sizeof(tmp), value);
            p1 = strtok(tmp, "|");   /* room */
            p2 = strtok(NULL, "|");  /* correct */
            p3 = strtok(NULL, "");   /* answer (may be empty) */
            if (p1 && p2)
            {
                g->attempts = AddAttempt(g->attempts, p1, p3 ? p3 : "", atoi(p2));
            }
            /* malformed ATTEMPT line is skipped */
        }
        /* unknown lines are ignored */
    }

    fclose(f);

    /* Validate minimum required fields. */
    if (!gotName || nameBuf[0] == '\0' || !gotRoom)
    {
        /* Damaged/incomplete save: clear partial attempt rebuild. */
        if (g->attempts) { FreeAttempts(g->attempts); g->attempts = NULL; }
        return 0;
    }

    safeCopy(g->username, MAX_NAME, nameBuf);

    /* Rebuild hints total: prefer explicit total, else sum per-room. */
    if (hintsTotal >= 0)
    {
        g->hintsUsed = hintsTotal;
    }
    else
    {
        int sum = 0;
        for (i = 0; i < MAX_ROOMS; i++) sum += g->hintsPerRoom[i];
        g->hintsUsed = sum;
    }

    /* Rebuild current puzzle position by walking N-1 nodes from head. */
    g->finished = finished;
    g->puzzleHead = g->puzzleHead; /* unchanged */
    g->current = g->puzzleHead;
    g->currentRoom = 1;

    if (g->finished)
    {
        g->current = NULL;
        g->currentRoom = CountPuzzles(g->puzzleHead);
    }
    else
    {
        int target = roomNum;
        if (target < 1) target = 1;
        while (g->current && g->currentRoom < target)
        {
            g->current = g->current->next;
            g->currentRoom++;
        }
        /* If room number is beyond the list, treat as finished. */
        if (g->current == NULL)
        {
            g->finished = 1;
            g->currentRoom = CountPuzzles(g->puzzleHead);
        }
    }

    g->score = GetScore(g);
    safeCopy(g->feedback, FEEDBACK_LEN, "Save loaded. Continue your mission.");
    g->feedbackOk = 1;
    return 1;
}
