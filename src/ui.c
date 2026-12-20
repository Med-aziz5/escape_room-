#include "ui.h"
#include <string.h>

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
    DrawText(text, (GetScreenWidth() - MeasureText(text, size)) / 2, y, size, color);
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
