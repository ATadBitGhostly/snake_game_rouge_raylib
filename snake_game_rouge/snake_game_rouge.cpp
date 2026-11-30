#include <raylib.h>

// Defining Grid cell size and the max cells on x and y axis.
#define GRID_CELL_SIZE			24
#define MAX_GRID_CELLS_X		20
#define MAX_GRID_CELLS_Y		20

// Types and Structures Definition
// Point struct, similiar to Vector2 but with int
typedef struct {
	int x;
	int y;
} Point;

typedef struct {
	int score;
	int multiplier;
} Score;

typedef enum GameScreen {
	MAIN,
	GAME,
	SETTINGS
} GameScreen;

// Player State struct
// NOTE: Contains all player data that needs to be affected by undo/redo (This is not needed for my project yet)
typedef struct {
	Point cell;
	Color color;
} PlayerState;

typedef struct {
	Point cell;
	Color color;
	Score value;
} Food;


// Extra functions (May need to make a seperate file to move them)

Point RandomCell() {
	return Point{ GetRandomValue(0, MAX_GRID_CELLS_X - 1), GetRandomValue(0, MAX_GRID_CELLS_Y - 1) };
}

bool SameCell(Point a, Point b) {
	return a.x == b.x && a.y == b.y;
}

bool isCellFree(Point a, Point head, const Point* tail, int nTail) {
	if (SameCell(a, head)) return false;
	for (int i = 0; i < nTail; i++) {
		if (SameCell(a, tail[i])) return false;
	}
	return true;
}

int main() {
	// Initialization

	// -- Boolean variables for checks
	// Game Over check
	bool gameOver = false;
	
	// Check for food collision with snake check
	bool foodCol = false;

	float moveTimer = 0.0f;
	const float moveInterval = 0.12f;

	// -- Screen height and Width definition
	const int gridWidth = MAX_GRID_CELLS_X * GRID_CELL_SIZE;
	const int gridHeight = MAX_GRID_CELLS_Y * GRID_CELL_SIZE;
	const int margin = 40;

	const int screenWidth = gridWidth + margin * 2;
	const int screenHeight = gridHeight + margin * 2;

	InitWindow(screenWidth, screenHeight, "Snake Game - Rougelike");

	GameScreen currentScreen = MAIN;


	// Player setup
	PlayerState player = { 0 };
	player.cell = Point{ MAX_GRID_CELLS_X / 2, MAX_GRID_CELLS_Y / 2 };
	player.color = RED;


	// Tail setup
	Point dir = { 1, 0 };
	Point tail[MAX_GRID_CELLS_X * MAX_GRID_CELLS_Y];
	int nTail = 0;
	

	// Score setup
	int totalScore = 0;


	// Food setup
	Food apple = { 0 };
	apple.cell = Point{ GetRandomValue(0, MAX_GRID_CELLS_X), GetRandomValue(0, MAX_GRID_CELLS_Y) };
	//apple.cell = Point{ -1, MAX_GRID_CELLS_Y / 2 }; // USED FOR DEBUGGING
	apple.color = GREEN;
	apple.value = Score{ 10, 1 };

	Vector2 gridPosition = { float(margin), float(margin) };
 
	int framesCounter = 0;

	SetTargetFPS(60);

	while (!WindowShouldClose()) {
		// Update

		switch (currentScreen) 
		{
			case MAIN: {

				framesCounter++; // Counts frames

				if (framesCounter > 120) {
					currentScreen = GAME;
				}
			} break;

			case GAME: {
				// Player movement Logic
				if (IsKeyPressed(KEY_RIGHT) && dir.x != -1) dir = Point{ 1, 0 };
				else if (IsKeyPressed(KEY_LEFT) && dir.x != 1) dir = Point{ -1, 0 };
				if (IsKeyPressed(KEY_UP) && dir.y != 1) dir = Point{ 0, -1 };
				else if (IsKeyPressed(KEY_DOWN) && dir.y != -1) dir = Point{ 0, 1 };

				if (gameOver && IsKeyPressed(KEY_R)) {
					// player reset
					player.cell = Point{ MAX_GRID_CELLS_X / 2, MAX_GRID_CELLS_Y / 2 };
					nTail = 0;
					dir = Point{ 1, 0 };

					// food reset
					apple.cell = RandomCell();

					// timer reset and gameOver status reset
					moveTimer = 0;
					gameOver = false;

					// score reset
					totalScore = 0;
				}

				if (!gameOver) {
					moveTimer += GetFrameTime();

					if (moveTimer >= moveInterval) {
						moveTimer = 0.0f;

						Point next = { player.cell.x + dir.x, player.cell.y + dir.y };

						for (int i = nTail - 1; i > 0; i--) {
							tail[i] = tail[i - 1];
						}

						if (nTail > 0) tail[0] = player.cell;

						player.cell.x += dir.x;
						player.cell.y += dir.y;

						if (player.cell.x < 0 || player.cell.x >= MAX_GRID_CELLS_X || player.cell.y < 0 || player.cell.y >= MAX_GRID_CELLS_Y) {
							gameOver = true;
						}

						for (int i = 0; i < nTail; i++) {
							if (SameCell(player.cell, tail[i])) gameOver = true;
						}

						// Collision
						if (!gameOver && SameCell(player.cell, apple.cell)) {
							tail[nTail] = next;
							nTail++;

							totalScore += apple.value.score * apple.value.multiplier;

							do {
								apple.cell = RandomCell();
							} while (!isCellFree(apple.cell, player.cell, tail, nTail));
						}
					}
				}

				// Boundary checking (PLAYER)
				if (player.cell.x < 0) player.cell.x = 0;
				else if (player.cell.x >= MAX_GRID_CELLS_X) player.cell.x = MAX_GRID_CELLS_X - 1;
				if (player.cell.y < 0) player.cell.y = 0;
				else if (player.cell.y >= MAX_GRID_CELLS_Y) player.cell.y = MAX_GRID_CELLS_Y - 1;

				// Boundary checking (FRUITS)
				if (apple.cell.x < 0) apple.cell.x = 0;
				else if (apple.cell.x >= MAX_GRID_CELLS_X) apple.cell.x = MAX_GRID_CELLS_X - 1;
				if (apple.cell.y < 0) apple.cell.y = 0;
				else if (apple.cell.y >= MAX_GRID_CELLS_Y) apple.cell.y = MAX_GRID_CELLS_Y - 1;
			} break;

			case SETTINGS: {

			}
		}

		// Draw
		// ------------------------------------------------------------------------------------

		BeginDrawing();
			ClearBackground(RAYWHITE);

			switch (currentScreen)
			{
				case MAIN: {
					DrawText("LOGO SCREEN", 20, 20, 40, LIGHTGRAY);
					DrawText("WAIT for 2 SECONDS...", 290, 220, 20, GRAY);

				} break;
				case GAME: {
					// Draw controls info
					DrawText(" [ARROWS] Move Player", 40, 20, 20, LIGHTGRAY);

					// Draw score
					DrawText(TextFormat("Score :%d", totalScore), margin, 10, 20, DARKGRAY);

					// Draw square grid aka play area
					for (int y = 0; y <= MAX_GRID_CELLS_Y; y++) {
						DrawLine(
							(int)gridPosition.x, (int)gridPosition.y + y * GRID_CELL_SIZE,
							(int)gridPosition.x + MAX_GRID_CELLS_X * GRID_CELL_SIZE,
							(int)gridPosition.y + y * GRID_CELL_SIZE,
							GRAY
						);
					}
					for (int x = 0; x <= MAX_GRID_CELLS_X; x++) {
						DrawLine(
							(int)gridPosition.x + x * GRID_CELL_SIZE,
							(int)gridPosition.y, (int)gridPosition.x + x * GRID_CELL_SIZE,
							(int)gridPosition.y + MAX_GRID_CELLS_Y * GRID_CELL_SIZE,
							GRAY
						);
					}

					// head
					DrawRectangle(
						(int)gridPosition.x + player.cell.x * GRID_CELL_SIZE,
						(int)gridPosition.y + player.cell.y * GRID_CELL_SIZE,
						GRID_CELL_SIZE + 1,
						GRID_CELL_SIZE + 1,
						player.color
					);
					// tail
					for (int i = 0; i < nTail; i++) {
						DrawRectangle(
							(int)gridPosition.x + tail[i].x * GRID_CELL_SIZE,
							(int)gridPosition.y + tail[i].y * GRID_CELL_SIZE,
							GRID_CELL_SIZE + 1, GRID_CELL_SIZE + 1,
							MAROON
						);
					}

					DrawRectangle(
						(int)gridPosition.x + apple.cell.x * GRID_CELL_SIZE,
						(int)gridPosition.y + apple.cell.y * GRID_CELL_SIZE,
						GRID_CELL_SIZE + 1,
						GRID_CELL_SIZE + 1,
						apple.color
					);

					if (gameOver) DrawText("GAME OVER - press R", 40, 20, 20, RED);
				}
				case SETTINGS: {

				} break;
			}
			
		EndDrawing();
	}

	CloseWindow();

	return 0;
}