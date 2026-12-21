#include "ui.h"
#include <string.h>
#include <stdio.h>

bool Button(Rectangle r, const char *label)
{
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    Color edge = hover ? GREEN : SKYBLUE;

    DrawRectangleRec(r, hover ? DARKBLUE : BLACK);
    DrawRectangleLinesEx(r, 2, edge);
    DrawText(label, (int)(r.x + (r.width - MeasureText(label, 24)) / 2),
             (int)(r.y + (r.height - 24) / 2), 24, edge);

    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

void DrawCentered(const char *text, int y, int size, Color color)
{
    /* Use fixed UI width so text stays centered in fullscreen render texture. */
    DrawText(text, (SCREEN_W - MeasureText(text, size)) / 2, y, size, color);
}

/* Draws text inside a max width by wrapping on spaces (simple, no raylib extras). */
void DrawTextWrapped(const char *text, int x, int y, int maxWidth, int fontSize, Color color)
{
    char line[600];
    int lineLen = 0;
    int i = 0;
    int lineHeight = fontSize + 8;

    if (!text) return;
    line[0] = '\0';

    while (1)
    {
        char word[160];
        int w = 0;
        int hasWord = 0;
        int forceBreak = 0;

        /* Handle spaces: double-space means a forced line break. */
        while (text[i] == ' ')
        {
            if (text[i] == ' ' && text[i + 1] == ' ') forceBreak = 1;
            i++;
        }
        if (forceBreak && lineLen > 0)
        {
            DrawText(line, x, y, fontSize, color);
            y += lineHeight;
            line[0] = '\0';
            lineLen = 0;
        }

        if (text[i] == '\0')
        {
            if (lineLen > 0) DrawText(line, x, y, fontSize, color);
            return;
        }

        /* Read next word. */
        while (text[i] != '\0' && text[i] != ' ' && w < (int)sizeof(word) - 1)
        {
            word[w++] = text[i++];
            hasWord = 1;
        }
        word[w] = '\0';
        if (!hasWord) return;

        if (lineLen == 0)
        {
            snprintf(line, sizeof(line), "%s", word);
            lineLen = (int)strlen(line);
        }
        else
        {
            char test[800];
            int n = snprintf(test, sizeof(test), "%s %s", line, word);
            if (n < 0) n = 0;
            if (n >= (int)sizeof(test)) test[sizeof(test) - 1] = '\0';

            if (MeasureText(test, fontSize) <= maxWidth)
            {
                strncpy(line, test, sizeof(line) - 1);
                line[sizeof(line) - 1] = '\0';
                lineLen = (int)strlen(line);
            }
            else
            {
                /* If a single word is too long, draw the current line and force the word. */
                if (lineLen > 0) DrawText(line, x, y, fontSize, color);
                y += lineHeight;
                strncpy(line, word, sizeof(line) - 1);
                line[sizeof(line) - 1] = '\0';
                lineLen = (int)strlen(line);
            }
        }
    }
}

void TextInputInit(TextInput *in, int maxLen)
{
    if (!in) return;
    in->text[0] = '\0';
    in->maxLen = maxLen;
    if (in->maxLen < 1) in->maxLen = 1;
    if (in->maxLen >= MAX_INPUT) in->maxLen = MAX_INPUT - 1;
}

void TextInputUpdate(TextInput *in)
{
    int key;
    int len;

    if (!in) return;

    /* Read typed characters. GetCharPressed returns 0 when none are queued. */
    key = GetCharPressed();
    while (key > 0)
    {
        if (key >= 32 && key <= 126)
        {
            len = (int)strlen(in->text);
            if (len < in->maxLen)
            {
                in->text[len] = (char)key;
                in->text[len + 1] = '\0';
            }
        }
        key = GetCharPressed();
    }

    /* Backspace removes the last character. */
    if (IsKeyPressed(KEY_BACKSPACE))
    {
        len = (int)strlen(in->text);
        if (len > 0) in->text[len - 1] = '\0';
    }
}

void DrawTextInput(Rectangle box, const TextInput *in, bool active)
{
    const char *text = (in && in->text[0]) ? in->text : "Type here...";
    Color textColor = (in && in->text[0]) ? RAYWHITE : GRAY;
    int textX = (int)box.x + 12;
    int textY = (int)box.y + (int)(box.height - 24) / 2;
    int cursorX;

    DrawRectangleRec(box, (Color){ 20, 30, 50, 255 });
    DrawRectangleLinesEx(box, 2, active ? GREEN : DARKGRAY);
    DrawText(text, textX, textY, 24, textColor);

    /* Blinking cursor while the box is active. */
    if (active && ((int)(GetTime() * 2.0) % 2 == 0))
    {
        cursorX = textX;
        if (in && in->text[0]) cursorX += MeasureText(in->text, 24) + 2;
        DrawText("_", cursorX, textY, 24, GREEN);
    }
}
