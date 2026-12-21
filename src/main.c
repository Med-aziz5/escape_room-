#include "raylib.h"
#include "ui.h"
#include "game.h"
#include "puzzles.h"
#include "history.h"
#include "save.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

typedef enum { MENU, USERNAME, ROOM, VICTORY, CONTINUE_GAME, LEADERBOARD } Screen;

/* Draws a simple labeled panel area for readable terminal-like UI. */
static void DrawPanel(Rectangle r, const char *title)
{
    DrawRectangleRec(r, (Color){ 12, 22, 40, 240 });
    DrawRectangleLinesEx(r, 2, (Color){ 0, 180, 180, 255 });
    DrawText(title, (int)r.x + 12, (int)r.y + 10, 20, SKYBLUE);
}

/* Returns 1 if the name is empty or only spaces. */
static int IsBlankName(const char *s)
{
    int i = 0;
    if (!s) return 1;
    while (s[i] == ' ') i++;
    return s[i] == '\0';
}

/* Draws attempt history on the victory screen (walks the linked list). */
static void DrawAttemptHistory(const Attempt *head, int x, int y, int maxLines)
{
    const Attempt *a = head;
    char line[180];
    int shown = 0;
    int total = 0;

    /* Count total so we can show the last N entries if the list is long. */
    while (a) { total++; a = a->next; }

    a = head;
    /* Skip older entries when there are more than maxLines. */
    while (a && total > maxLines)
    {
        a = a->next;
        total--;
    }

    DrawText("Attempt history:", x, y, 20, SKYBLUE);
    y += 28;
    if (!head)
    {
        DrawText("(no attempts)", x, y, 18, GRAY);
        return;
    }

    while (a && shown < maxLines)
    {
        snprintf(line, sizeof(line), "%-14s | %-18s | %s",
                 a->room, a->answer, a->correct ? "CORRECT" : "WRONG");
        DrawText(line, x, y, 18, a->correct ? GREEN : (Color){ 220, 120, 120, 255 });
        y += 22;
        shown++;
        a = a->next;
    }
}

int main(void)
{
    Screen screen = MENU;
    Screen next;
    bool running = true;
    Game game;
    TextInput nameInput;
    TextInput answerInput;
    char roomLabel[80];
    char scoreLabel[40];
    char hintLabel[40];
    char loadError[FEEDBACK_LEN];
    char saveMsg[FEEDBACK_LEN];
    const char *nameError = NULL;
    int sw;
    int sh;
    int uiW;
    int uiH;
    float scale;
    float ox;
    float oy;
    float winTime;
    RenderTexture2D target;

    loadError[0] = '\0';
    saveMsg[0] = '\0';
    InitGame(&game);
    TextInputInit(&nameInput, MAX_NAME - 1);
    TextInputInit(&answerInput, 63);

    /* Load the puzzle linked list from file at startup. */
    if (!LoadGameData(&game, "data/puzzles.txt"))
    {
        snprintf(loadError, sizeof(loadError), "%s", game.feedback); /* shown on menu; game still runs */
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Cyber Escape Room");
    SetTargetFPS(60);
    ToggleFullscreen(); /* start in full screen as requested */

    uiW = SCREEN_W;
    uiH = SCREEN_H;
    target = LoadRenderTexture(uiW, uiH);
    SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
    winTime = 0.0f;

    while (running && !WindowShouldClose())
    {
        next = screen;

        /* Keep fullscreen toggle available (F11). */
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();

        /* Compute scale/offset so the fixed UI fits the current window. */
        sw = GetScreenWidth();
        sh = GetScreenHeight();
        scale = (float)sw / (float)uiW;
        if ((float)sh / (float)uiH < scale) scale = (float)sh / (float)uiH;
        if (scale <= 0.0f) scale = 1.0f;
        ox = ((float)sw - (float)uiW * scale) * 0.5f;
        oy = ((float)sh - (float)uiH * scale) * 0.5f;

        /* Map real mouse position to virtual UI coordinates (1280x720).
           GetMousePosition() becomes (real + offset) * scale. */
        SetMouseOffset(-(int)ox, -(int)oy);
        SetMouseScale(1.0f / scale, 1.0f / scale);

        /* --- input / state updates (before drawing) --- */
        if (screen == USERNAME)
        {
            TextInputUpdate(&nameInput);
            if (IsKeyPressed(KEY_ENTER))
            {
                /* Validate: name must not be empty (spaces don't count). */
                if (IsBlankName(nameInput.text))
                    nameError = "Name cannot be empty.";
                else if (game.puzzleHead == NULL)
                    nameError = "Cannot start: puzzles not loaded.";
                else
                {
                    StartNewGame(&game, nameInput.text);
                    TextInputInit(&answerInput, 63);
                    nameError = NULL;
                    SaveGame(&game, "save/save.txt"); /* create initial save */
                    next = ROOM;
                }
            }
            if (IsKeyPressed(KEY_ESCAPE)) next = MENU;
        }
        else if (screen == ROOM)
        {
            TextInputUpdate(&answerInput);
            if (IsKeyPressed(KEY_ESCAPE)) next = MENU;

            /* Enter submits the answer (same as Submit button). */
            if (IsKeyPressed(KEY_ENTER) && !game.finished && game.current)
            {
                SubmitAnswer(&game, answerInput.text);
                SaveGame(&game, "save/save.txt"); /* save after every answer */
                TextInputInit(&answerInput, 63); /* clear box after submit */
                if (game.finished) { winTime = 0.0f; next = VICTORY; }
            }
        }
        else if (screen == VICTORY)
        {
            winTime += GetFrameTime();
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) next = MENU;
        }
        else if (screen == CONTINUE_GAME)
        {
            if (IsKeyPressed(KEY_ESCAPE)) next = MENU;
        }
        else if (screen == LEADERBOARD)
        {
            if (IsKeyPressed(KEY_ESCAPE)) next = MENU;
        }

        BeginTextureMode(target);
        ClearBackground((Color){ 8, 14, 30, 255 });

        if (screen == MENU)
        {
            DrawCentered("CYBER ESCAPE ROOM", 110, 56, GREEN);
            DrawCentered("Solve the rooms. Escape the system.", 180, 22, LIGHTGRAY);

            if (Button((Rectangle){ 515, 270, 250, 55 }, "New Game")) { nameError = NULL; saveMsg[0] = '\0'; next = USERNAME; }
            if (Button((Rectangle){ 515, 345, 250, 55 }, "Continue"))
            {
                if (game.puzzleHead == NULL)
                {
                    snprintf(saveMsg, sizeof(saveMsg), "Cannot continue: puzzles not loaded.");
                }
                else if (LoadGame(&game, "save/save.txt"))
                {
                    TextInputInit(&answerInput, 63);
                    saveMsg[0] = '\0';
                    next = game.finished ? VICTORY : ROOM;
                }
                else
                {
                    snprintf(saveMsg, sizeof(saveMsg), "No valid save found. Start a New Game.");
                }
            }
            if (Button((Rectangle){ 515, 420, 250, 55 }, "Leaderboard")) next = LEADERBOARD;
            if (Button((Rectangle){ 515, 495, 250, 55 }, "Exit"))        running = false;

            if (loadError[0] != '\0')
                DrawCentered(loadError, 590, 22, RED);
            else if (saveMsg[0] != '\0')
                DrawCentered(saveMsg, 590, 22, ORANGE);
        }
        else if (screen == USERNAME)
        {
            DrawCentered("NEW AGENT", 100, 48, GREEN);
            DrawCentered("Enter your agent name (max 29 chars):", 180, 24, RAYWHITE);

            DrawTextInput((Rectangle){ 390, 260, 500, 56 }, &nameInput, true);

            if (Button((Rectangle){ 390, 350, 240, 50 }, "Start"))
            {
                if (IsBlankName(nameInput.text))
                    nameError = "Name cannot be empty.";
                else if (game.puzzleHead == NULL)
                    nameError = "Cannot start: puzzles not loaded.";
                else
                {
                    StartNewGame(&game, nameInput.text);
                    TextInputInit(&answerInput, 63);
                    nameError = NULL;
                    SaveGame(&game, "save/save.txt"); /* create initial save */
                    next = ROOM;
                }
            }
            if (Button((Rectangle){ 650, 350, 240, 50 }, "Back")) { nameError = NULL; next = MENU; }

            if (nameError)
                DrawCentered(nameError, 430, 22, RED);
            DrawCentered("Press Enter to start, Esc to go back.", 640, 20, GRAY);
        }
        else if (screen == ROOM)
        {
            if (game.current)
            {
                snprintf(roomLabel, sizeof(roomLabel), "ROOM %d: %s", game.currentRoom, game.current->title);
                DrawCentered(roomLabel, 30, 38, GREEN);

                snprintf(scoreLabel, sizeof(scoreLabel), "Score: %d", game.score);
                DrawText(scoreLabel, 40, 40, 22, YELLOW);
                snprintf(hintLabel, sizeof(hintLabel), "Hints: %d", game.hintsUsed);
                DrawText(hintLabel, 1110, 40, 22, YELLOW);
                DrawText(game.username, 40, 68, 20, LIGHTGRAY);

                DrawPanel((Rectangle){ 80, 110, 1120, 260 }, "MISSION");
                DrawTextWrapped(game.current->question, 110, 155, 1060, 24, RAYWHITE);

                DrawText("Your answer:", 80, 400, 22, SKYBLUE);
                DrawTextInput((Rectangle){ 80, 435, 1120, 56 }, &answerInput, true);

                if (Button((Rectangle){ 80, 525, 200, 52 }, "Submit"))
                {
                    SubmitAnswer(&game, answerInput.text);
                    SaveGame(&game, "save/save.txt"); /* save after every answer */
                    TextInputInit(&answerInput, 63);
                    if (game.finished) { winTime = 0.0f; next = VICTORY; }
                }
                if (Button((Rectangle){ 310, 525, 200, 52 }, "Hint"))
                {
                    UseHint(&game);
                    SaveGame(&game, "save/save.txt"); /* persist hint usage too */
                }
                if (Button((Rectangle){ 1000, 525, 200, 52 }, "Back")) next = MENU;

                if (game.feedback[0] != '\0')
                    DrawCentered(game.feedback, 610, 24, game.feedbackOk ? GREEN : ORANGE);

                DrawCentered("Enter = submit   Esc = menu   F11 = fullscreen", 670, 20, GRAY);
            }
            else
            {
                DrawCentered("No puzzle loaded.", 300, 30, RED);
                if (Button((Rectangle){ 515, 500, 250, 55 }, "Back")) next = MENU;
            }
        }
        else if (screen == VICTORY)
        {
            int i;
            float pulse = 1.0f + 0.05f * sinf(winTime * 3.0f);
            int titleSize = (int)(48 * pulse);
            Color glow = (Color){ 0, 255, 160, (unsigned char)(140 + 60 * (sinf(winTime * 2.5f) * 0.5f + 0.5f)) };

            /* Simple celebration animation: pulsing title + falling confetti. */
            for (i = 0; i < 60; i++)
            {
                int x = (i * 97) % SCREEN_W;
                int y = (int)(winTime * (40 + (i % 7) * 12) + i * 37) % SCREEN_H;
                Color c = (i % 3 == 0) ? GREEN : ((i % 3 == 1) ? SKYBLUE : YELLOW);
                DrawRectangle(x, y, 6, 10, c);
            }

            DrawCentered("SYSTEM ESCAPED!", 46, titleSize, glow);
            DrawCentered("ACCESS GRANTED - YOU WIN!", 100, 24, RAYWHITE);

            snprintf(scoreLabel, sizeof(scoreLabel), "Final score: %d", game.score);
            DrawText(scoreLabel, 100, 145, 30, YELLOW);
            snprintf(hintLabel, sizeof(hintLabel), "Hints used: %d   Attempts: %d", game.hintsUsed, CountAttempts(game.attempts));
            DrawText(hintLabel, 100, 182, 22, SKYBLUE);
            DrawText(game.username, 100, 210, 22, LIGHTGRAY);

            DrawPanel((Rectangle){ 90, 250, 1100, 320 }, "HISTORY");
            DrawAttemptHistory(game.attempts, 120, 290, 10);

            if (Button((Rectangle){ 515, 600, 250, 52 }, "Back to Menu")) next = MENU;
        }
        else
        {
            DrawCentered("Coming soon...", 300, 30, RAYWHITE);
            if (Button((Rectangle){ 515, 500, 250, 55 }, "Back")) next = MENU;
        }

        EndTextureMode();

        /* Draw the UI texture scaled to the actual (fullscreen) window. */
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(target.texture,
                       (Rectangle){ 0, 0, (float)uiW, -(float)uiH },
                       (Rectangle){ ox, oy, (float)uiW * scale, (float)uiH * scale },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        EndDrawing();

        screen = next;
    }

    /* Restore mouse mapping before exit. */
    SetMouseOffset(0, 0);
    SetMouseScale(1.0f, 1.0f);
    UnloadRenderTexture(target);
    CleanupGame(&game);
    CloseWindow();
    return 0;
}
