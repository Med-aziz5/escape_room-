#include "history.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void safeCopy(char *dst, size_t dstSize, const char *src)
{
    size_t i;
    if (!dst || dstSize == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    for (i = 0; i + 1 < dstSize && src[i] != '\0'; i++)
        dst[i] = src[i];
    dst[i] = '\0';
}

Attempt *AddAttempt(Attempt *head, const char *room, const char *answer, int correct)
{
    Attempt *node = (Attempt *)malloc(sizeof(Attempt));
    Attempt *cur;

    if (!node)
    {
        printf("Warning: malloc failed while recording attempt.\n");
        return head; /* keep existing list */
    }

    safeCopy(node->room, sizeof(node->room), room);
    safeCopy(node->answer, sizeof(node->answer), answer);
    node->correct = correct ? 1 : 0;
    node->next = NULL;

    /* Append to the end so history stays in submission order. */
    if (!head) return node;
    cur = head;
    while (cur->next) cur = cur->next;
    cur->next = node;
    return head;
}

void FreeAttempts(Attempt *head)
{
    Attempt *next;
    while (head)
    {
        next = head->next;
        free(head);
        head = next;
    }
}

int CountAttempts(const Attempt *head)
{
    int n = 0;
    while (head)
    {
        n++;
        head = head->next;
    }
    return n;
}
