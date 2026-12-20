#include "puzzles.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Copies src into dst safely and always null-terminates. */
static void safeCopy(char *dst, size_t dstSize, const char *src)
{
    size_t i;

    if (!dst || dstSize == 0) return;
    if (!src) { dst[0] = '\0'; return; }

    for (i = 0; i + 1 < dstSize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

/* Removes spaces/tabs and trailing newline from both ends. */
static void trim(char *s)
{
    char *start = s;
    char *end;
    size_t len;

    if (!s) return;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n')
        start++;

    if (start != s)
        memmove(s, start, strlen(start) + 1);

    len = strlen(s);
    if (len == 0) return;
    end = s + len - 1;
    while (end >= s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
    {
        *end = '\0';
        end--;
    }
}

static Puzzle *CreatePuzzle(const char *title, const char *question,
                            const char *answer, const char *hint)
{
    Puzzle *p = (Puzzle *)malloc(sizeof(Puzzle));
    if (!p) return NULL;

    safeCopy(p->title, sizeof(p->title), title);
    safeCopy(p->question, sizeof(p->question), question);
    safeCopy(p->answer, sizeof(p->answer), answer);
    safeCopy(p->hint, sizeof(p->hint), hint);
    p->next = NULL;
    return p;
}

Puzzle *LoadPuzzles(const char *path)
{
    FILE *f;
    char line[512];
    Puzzle *head = NULL;
    Puzzle *tail = NULL;
    Puzzle *node;
    char *title;
    char *question;
    char *answer;
    char *hint;

    f = fopen(path, "r");
    if (!f)
    {
        printf("Warning: could not open puzzle file: %s\n", path);
        return NULL;
    }

    while (fgets(line, sizeof(line), f))
    {
        trim(line);
        if (line[0] == '\0' || line[0] == '#') continue; /* skip blanks/comments */

        /* Split the line into 4 fields separated by '|'. */
        title = strtok(line, "|");
        question = strtok(NULL, "|");
        answer = strtok(NULL, "|");
        hint = strtok(NULL, "|");
        if (!title || !question || !answer || !hint)
        {
            printf("Warning: skipping malformed puzzle line.\n");
            continue;
        }

        trim(title); trim(question); trim(answer); trim(hint);
        if (title[0] == '\0' || question[0] == '\0' || answer[0] == '\0')
        {
            printf("Warning: skipping incomplete puzzle line.\n");
            continue;
        }

        node = CreatePuzzle(title, question, answer, hint);
        if (!node)
        {
            printf("Warning: malloc failed while loading puzzles.\n");
            fclose(f);
            FreePuzzles(head);
            return NULL;
        }

        /* Append to the end so puzzles stay in file order (room 1 -> room 4). */
        if (!head)
        {
            head = node;
            tail = node;
        }
        else
        {
            tail->next = node;
            tail = node;
        }
    }

    fclose(f);
    return head;
}

void FreePuzzles(Puzzle *head)
{
    Puzzle *next;
    while (head)
    {
        next = head->next;
        free(head);
        head = next;
    }
}

int CountPuzzles(const Puzzle *head)
{
    int n = 0;
    while (head)
    {
        n++;
        head = head->next;
    }
    return n;
}

Puzzle *GetPuzzleAt(Puzzle *head, int index)
{
    int i = 0;
    while (head && i < index)
    {
        head = head->next;
        i++;
    }
    return head;
}

int CheckAnswer(const char *correct, const char *player)
{
    /* Compare after trimming spaces and ignoring case. */
    while (*correct == ' ' || *correct == '\t') correct++;
    while (*player == ' ' || *player == '\t') player++;

    while (*correct != '\0' && *player != '\0')
    {
        if (tolower((unsigned char)*correct) != tolower((unsigned char)*player))
            return 0;
        correct++;
        player++;
    }

    /* Skip trailing spaces on either side. */
    while (*correct == ' ' || *correct == '\t') correct++;
    while (*player == ' ' || *player == '\t') player++;

    return (*correct == '\0' && *player == '\0') ? 1 : 0;
}
