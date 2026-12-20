#include "raylib.h"
#include "ui.h"
#include "game.h"
#include "puzzles.h"
#include "history.h"
#include "save.h"
#include <string.h>
#include <stdio.h>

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

    InitWindow(900, 600, "Cyber Escape Room");
    SetTargetFPS(60);

    while (running && !WindowShouldClose())
    {
        next = screen;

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
                if (game.finished) next = VICTORY;
            }
        }
        else if (screen == VICTORY)
        {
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

        BeginDrawing();
        ClearBackground((Color){ 8, 14, 30, 255 });

        if (screen == MENU)
        {
            DrawCentered("CYBER ESCAPE ROOM", 90, 50, GREEN);
            DrawCentered("Solve the rooms. Escape the system.", 150, 20, LIGHTGRAY);

            if (Button((Rectangle){ 325, 220, 250, 50 }, "New Game")) { nameError = NULL; saveMsg[0] = '\0'; next = USERNAME; }
            if (Button((Rectangle){ 325, 290, 250, 50 }, "Continue"))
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
            if (Button((Rectangle){ 325, 360, 250, 50 }, "Leaderboard")) next = LEADERBOARD;
            if (Button((Rectangle){ 325, 430, 250, 50 }, "Exit"))        running = false;

            if (loadError[0] != '\0')
                DrawCentered(loadError, 510, 20, RED);
            else if (saveMsg[0] != '\0')
                DrawCentered(saveMsg, 510, 20, ORANGE);
        }
        else if (screen == USERNAME)
        {
            DrawCentered("NEW AGENT", 80, 44, GREEN);
            DrawCentered("Enter your agent name (max 29 chars):", 160, 22, RAYWHITE);

            DrawTextInput((Rectangle){ 250, 220, 400, 50 }, &nameInput, true);

            if (Button((Rectangle){ 250, 300, 190, 45 }, "Start"))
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
            if (Button((Rectangle){ 460, 300, 190, 45 }, "Back")) { nameError = NULL; next = MENU; }

            if (nameError)
                DrawCentered(nameError, 370, 20, RED);
            DrawCentered("Press Enter to start, Esc to go back.", 540, 18, GRAY);
        }
        else if (screen == ROOM)
        {
            if (game.current)
            {
                snprintf(roomLabel, sizeof(roomLabel), "ROOM %d: %s", game.currentRoom, game.current->title);
                DrawCentered(roomLabel, 30, 34, GREEN);

                snprintf(scoreLabel, sizeof(scoreLabel), "Score: %d", game.score);
                DrawText(scoreLabel, 30, 35, 20, YELLOW);
                snprintf(hintLabel, sizeof(hintLabel), "Hints: %d", game.hintsUsed);
                DrawText(hintLabel, 760, 35, 20, YELLOW);
                DrawText(game.username, 30, 60, 18, LIGHTGRAY);

                DrawPanel((Rectangle){ 60, 100, 780, 150 }, "MISSION");
                DrawText(game.current->question, 80, 145, 22, RAYWHITE);

                DrawText("Your answer:", 60, 280, 20, SKYBLUE);
                DrawTextInput((Rectangle){ 60, 310, 780, 50 }, &answerInput, true);

                if (Button((Rectangle){ 60, 390, 180, 45 }, "Submit"))
                {
                    SubmitAnswer(&game, answerInput.text);
                    SaveGame(&game, "save/save.txt"); /* save after every answer */
                    TextInputInit(&answerInput, 63);
                    if (game.finished) next = VICTORY;
                }
                if (Button((Rectangle){ 260, 390, 180, 45 }, "Hint"))
                {
                    UseHint(&game);
                    SaveGame(&game, "save/save.txt"); /* persist hint usage too */
                }
                if (Button((Rectangle){ 660, 390, 180, 45 }, "Back")) next = MENU;

                if (game.feedback[0] != '\0')
                    DrawCentered(game.feedback, 470, 22, game.feedbackOk ? GREEN : ORANGE);

                DrawCentered("Enter = submit   Esc = menu", 555, 18, GRAY);
            }
            else
            {
                DrawCentered("No puzzle loaded.", 250, 30, RED);
                if (Button((Rectangle){ 325, 430, 250, 50 }, "Back")) next = MENU;
            }
        }
        else if (screen == VICTORY)
        {
            DrawCentered("SYSTEM ESCAPED!", 40, 40, GREEN);

            snprintf(scoreLabel, sizeof(scoreLabel), "Final score: %d", game.score);
            DrawText(scoreLabel, 70, 100, 28, YELLOW);
            snprintf(hintLabel, sizeof(hintLabel), "Hints used: %d   Attempts: %d", game.hintsUsed, CountAttempts(game.attempts));
            DrawText(hintLabel, 70, 135, 20, SKYBLUE);
            DrawText(game.username, 70, 162, 20, LIGHTGRAY);

            DrawPanel((Rectangle){ 60, 200, 780, 270 }, "HISTORY");
            DrawAttemptHistory(game.attempts, 80, 235, 9);

            if (Button((Rectangle){ 325, 500, 250, 45 }, "Back to Menu")) next = MENU;
        }
        else
        {
            DrawCentered("Coming soon...", 250, 30, RAYWHITE);
            if (Button((Rectangle){ 325, 430, 250, 50 }, "Back")) next = MENU;
        }

        EndDrawing();
        screen = next;
    }

    CleanupGame(&game);
    CloseWindow();
    return 0;
}
