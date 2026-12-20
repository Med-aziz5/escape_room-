#ifndef HISTORY_H
#define HISTORY_H

typedef struct Attempt {
    char room[60];
    char answer[64];
    int correct; /* 1 = correct, 0 = wrong */
    struct Attempt *next;
} Attempt;

/* Adds an attempt to the end of the list. Returns the (possibly new) head. */
Attempt *AddAttempt(Attempt *head, const char *room, const char *answer, int correct);

/* Frees the whole attempt list. */
void FreeAttempts(Attempt *head);

/* Counts attempts in the list. */
int CountAttempts(const Attempt *head);

#endif
