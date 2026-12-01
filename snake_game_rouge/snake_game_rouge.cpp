#include <raylib.h>

// Defining Grid cell size and the max cells on x and y axis.
#define GRID_CELL_SIZE			24
#define MAX_GRID_CELLS_X		20
#define MAX_GRID_CELLS_Y		25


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

// Struct for the game screen enum and countdown enum.

typedef enum GameScreen {
	MAIN,
	GAME,
	SETTINGS
} GameScreen;

typedef enum RoundState {
	WAIT,
	COUNTDOWN,
	RUNNING,
	PAUSE
} RoundState;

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

// Random cell gen function
Point RandomCell() {
	return Point{ GetRandomValue(0, MAX_GRID_CELLS_X - 1), GetRandomValue(0, MAX_GRID_CELLS_Y - 1) };
}

// Check for checking if two cells are in the same position
bool SameCell(Point a, Point b) {
	return a.x == b.x && a.y == b.y;
}

// Checks if the cell is free from players head and tail, returns true if free, else false.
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
	const int margin = 80;

	const int screenWidth = gridWidth + margin * 2;
	const int screenHeight = gridHeight + margin * 2;

	// Window intialization
	InitWindow(screenWidth, screenHeight, "Snake Game - Rougelike");

	// -- Game screen enum variable
	// Starting screen is MAIN
	GameScreen currentScreen = MAIN;

	// -- Round state enum variable
	// Starting round state is WAIT
	RoundState roundState = WAIT;
	float countdownTimer = 0.0f;

	// New variables for menu buttons
	const int gridX = gridWidth;
	const int gridY = gridHeight;

	// Main menu buttons
	Rectangle startButton = { gridX / 2, gridY / 2, 175, 35 };
	Rectangle settingsButton = { gridX / 2, gridY / 2 + 50, 175, 35 };
	Rectangle exitButton = { gridX / 2, gridY / 2 + 100, 175, 35 };
	
	// Back button for settings screen.
	Rectangle backButton = { gridX / 2, gridY / 2 + 150, 175, 35 };

	Rectangle backgroundBlock = { gridX / 2 - 60, gridY / 2, 295, 80 };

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

	// exit check
	bool exit = false;

	// Grid position setup
	Vector2 gridPosition = { float(margin), float(margin) };
 
	// frame counter for the main screen
	int framesCounter = 0;

	SetTargetFPS(60);

	// Main game loop
	while (!WindowShouldClose() && !exit) {
		
		Vector2 mousePosition = GetMousePosition();

		// Update
		
		// Screen change logic
		// Using switch and case to interchange between screens.
		switch (currentScreen) 
		{
			// Main screen with logic for changing to other screens or exiting game.
			case MAIN: {

				//framesCounter++; // Counts frames

				if (CheckCollisionPointRec(mousePosition, startButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = GAME;
				}

				if (CheckCollisionPointRec(mousePosition, settingsButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = SETTINGS;
				}

				if (CheckCollisionPointRec(mousePosition, exitButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					exit = true;
				}

				//if (framesCounter > 120) {
				//	currentScreen = GAME;
				//}
			} break;

			// Game screen with the logic for the player, tail and food. Later some rougelike elements
			case GAME: {
				// Player movement Logic
				if (IsKeyPressed(KEY_RIGHT) && dir.x != -1) dir = Point{ 1, 0 };
				else if (IsKeyPressed(KEY_LEFT) && dir.x != 1) dir = Point{ -1, 0 };
				if (IsKeyPressed(KEY_UP) && dir.y != 1) dir = Point{ 0, -1 };
				else if (IsKeyPressed(KEY_DOWN) && dir.y != -1) dir = Point{ 0, 1 };

				// Restart game after game over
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

					// game state reset
					roundState = WAIT;
				}

				// Game logic
				if (roundState == WAIT && IsKeyPressed(KEY_SPACE)) {
					roundState = COUNTDOWN;
					countdownTimer = 3.0f;
				}
				else if (roundState == COUNTDOWN) {
					countdownTimer -= GetFrameTime();
					if (countdownTimer <= 0.0f) {
						roundState = RUNNING;
						moveTimer = 0.0f;
						countdownTimer = 0.0f;
					}
				}

				if (!gameOver && roundState == RUNNING) {
					
					// move timer for the snake per second
					moveTimer += GetFrameTime();

					// Snake movement logic
					if (moveTimer >= moveInterval) {
						moveTimer = 0.0f;

						// Tail movement
						Point next = { player.cell.x + dir.x, player.cell.y + dir.y };

						for (int i = nTail - 1; i > 0; i--) {
							tail[i] = tail[i - 1];
						}
						
						// Moves the first tail part to the player head position, if there is a tail that is.
						if (nTail > 0) tail[0] = player.cell;

						// Player movement
						player.cell.x += dir.x;
						player.cell.y += dir.y;

						// Collision check 
						if (player.cell.x < 0 || player.cell.x >= MAX_GRID_CELLS_X || player.cell.y < 0 || player.cell.y >= MAX_GRID_CELLS_Y) {
							gameOver = true;
						}

						// Tail collision check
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

			// Settings screen with logic for changing settings and returning to main screen.
			case SETTINGS: {

				if (CheckCollisionPointRec(mousePosition, backButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = MAIN;
				}

			}
		}

		// Draw
		// ------------------------------------------------------------------------------------

		BeginDrawing();
			// Background color is white, later could be changed in the settings.
			ClearBackground(RAYWHITE);

			switch (currentScreen)
			{
				// Main screen drawing.
				case MAIN: {
					//DrawText("LOGO SCREEN", 20, 20, 40, LIGHTGRAY);
					//DrawText("WAIT for 2 SECONDS...", 290, 220, 20, GRAY);

					DrawRectangleRec(startButton, GRAY);
					DrawText("START GAME", startButton.x + 17, startButton.y + 10, 20, LIGHTGRAY);

					DrawRectangleRec(settingsButton, GRAY);
					DrawText("SETTINGS", settingsButton.x + 17, settingsButton.y + 10, 20, LIGHTGRAY);

					DrawRectangleRec(exitButton, GRAY);
					DrawText("EXIT", exitButton.x + 17, exitButton.y + 10, 20, MAROON);

				} break;

				// Game screen drawing.
				case GAME: {

					if (roundState == WAIT) {

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText("Press SPACEBAR\nto start the game!", backgroundBlock.x + 10, backgroundBlock.y + 10, 30, RED);
						
					}
					else if (roundState == COUNTDOWN) {
					
						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText(TextFormat("Game starts in: %.1f", countdownTimer), backgroundBlock.x + 10, backgroundBlock.y + 10, 30, RED);
					
					}

					// Draw score info
					DrawText(TextFormat("Score: %d", totalScore), margin, (int)gridPosition.y + MAX_GRID_CELLS_Y * GRID_CELL_SIZE + 10, 20, DARKGRAY);

					// Draw controls info
					DrawText(
						"[ARROWS] Move Player \n[SPACEBAR] Pause Game \n[C] Sacrifice Tail",
						margin,
						10,
						20,
						DARKGRAY
					);

					// Draw square grid aka play area
					// Horizontal lines
					for (int y = 0; y <= MAX_GRID_CELLS_Y; y++) {
						DrawLine(
							(int)gridPosition.x, // start position x
							(int)gridPosition.y + y * GRID_CELL_SIZE, // start position y
							(int)gridPosition.x + MAX_GRID_CELLS_X * GRID_CELL_SIZE, // end position x
							(int)gridPosition.y + y * GRID_CELL_SIZE, // end position y
							GRAY
						);
					}

					// Vertical lines
					for (int x = 0; x <= MAX_GRID_CELLS_X; x++) {
						DrawLine(
							(int)gridPosition.x + x * GRID_CELL_SIZE,
							(int)gridPosition.y,
							(int)gridPosition.x + x * GRID_CELL_SIZE,
							(int)gridPosition.y + MAX_GRID_CELLS_Y * GRID_CELL_SIZE,
							GRAY
						);
					}

					// head
					DrawRectangle(
						(int)gridPosition.x + player.cell.x * GRID_CELL_SIZE, // Position x
						(int)gridPosition.y + player.cell.y * GRID_CELL_SIZE, // Position y
						GRID_CELL_SIZE + 1, // Width
						GRID_CELL_SIZE + 1, // Height
						player.color // Color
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

					if (gameOver) {

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText("GAME OVER\nPress R to restart", backgroundBlock.x + 10, backgroundBlock.y + 10, 28, RED);

					}
				} break;
			
				// Settings screen drawing.
				case SETTINGS: {

					DrawRectangleRec(backButton, GRAY);
					DrawText("<- BACK", backButton.x + 17, backButton.y + 10, 20, LIGHTGRAY);

				} break;
			}
			
		EndDrawing();
	}

	CloseWindow();

	return 0;
}