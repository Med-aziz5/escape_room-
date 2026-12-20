#ifndef HISTORY_H
#define HISTORY_H

/* Step 3 will define the attempt linked list here. */
typedef struct Attempt {
    char room[60];
    char answer[64];
    int correct; /* 1 = correct, 0 = wrong */
    struct Attempt *next;
} Attempt;

#endif
