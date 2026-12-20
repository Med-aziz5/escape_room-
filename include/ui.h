#ifndef UI_H
#define UI_H
#include <stdbool.h>
#include "raylib.h"

#define MAX_INPUT 64

typedef struct {
    char text[MAX_INPUT];
    int maxLen; /* maximum characters, not counting '\0' */
} TextInput;

/* Draws a button and returns true when it is clicked */
bool Button(Rectangle r, const char *label);
void DrawCentered(const char *text, int y, int size, Color color);

/* Text input: typing, backspace, max length */
void TextInputInit(TextInput *in, int maxLen);
void TextInputUpdate(TextInput *in); /* call every frame while the box is active */
void DrawTextInput(Rectangle box, const TextInput *in, bool active);

#endif
