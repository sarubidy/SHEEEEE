#include "raylib.h"

int main() {
    // Initialisation de la fenêtre (800x600)
    InitWindow(800, 600, "Tana Street 90s - Test Raylib");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){ 20, 20, 35, 255 }); // Fond arcade sombre

        DrawText("TANA STREET 90s", 240, 200, 40, YELLOW);
        DrawText("Appuie sur ECHAP pour quitter", 260, 300, 20, LIGHTGRAY);

        // Petit carré vert représentatif
        DrawRectangle(380, 380, 40, 60, GREEN);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}