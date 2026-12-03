#include <raylib.h>

// Defining Grid cell size and the max cells on x and y axis.
#define GRID_CELL_SIZE			24
#define MAX_GRID_CELLS_X		20
#define MAX_GRID_CELLS_Y		25
#define MAX_APPLES				8   // hard cap for now


// Types and Structures Definition
// Point struct, similiar to Vector2 but with int
typedef struct {
	int x;
	int y;
} Point;

typedef struct {
	int score;
	float multiplier;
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
	PAUSE,
	BUFF_SELECT
} RoundState;

// Player State struct
// NOTE: Contains all player data that needs to be affected by undo/redo (This is not needed for my project yet)
typedef struct {
	Point cell;
	Color color;
} PlayerState;

// Food struct
typedef struct {
	Point cell;
	Color color;
	Score value;
} Food;

// Buff enum states
typedef enum BuffType {
	BUFF_SPAWN,
	BUFF_GROW,
	BUFF_MULT,
	BUFF_SPEED,
	BUFF_SCORE,
	BUFF_GOLD,
	BUFF_COUNT
} BuffType;

// Buff struct
typedef struct {
	BuffType buff;
	const char* name;
	const char* description;
} Buff;


// Initalizing buff library and its functions described

// Buff library, keeps enum state, name and description. Based on Buff struct.
const Buff buffLibrary[BUFF_COUNT] = {
	{ BUFF_SPAWN, "MORE FOOOOD!", "Spawns more\nfood" },
	{ BUFF_GROW, "GROW LONGER!", "Increases tail\ngrowth" },
	{ BUFF_MULT, "MORE TIMES!", "Increases point\nscore multipler" },
	{ BUFF_SPEED, "GOTTAGOFAST!", "Increases movement\nspeed" },
	{ BUFF_SCORE, "MORE POINTS!", "Increases point\nscore" },
	{ BUFF_GOLD, "MIDAS TOUCH!", "Chance of gold food\nto spawn" },
};

// Buff rolling, aka randomly pick a buff from available ones
void RollBuffs(int offered[3]) {
	for (int i = 0; i < 3; i++) {
		bool duplicate;
		do {
			offered[i] = GetRandomValue(0, BUFF_COUNT - 1);
			duplicate = false;
			for (int j = 0; j < i; j++) {
				if (offered[j] == offered[i]) duplicate = true;
			}
		} while (duplicate);
	}
}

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

// Checks if an apple is being spawned on top of another apple, returns true if occupied, else false.
bool isOccupiedByApple(Point a, const Food* apples, int appleCount, int skipIndex) {
	
	// Creates a loop to go through each apple
	for (int i = 0; i < appleCount; i++) {
		if (i == skipIndex) continue; // Skips the apple that is being spawned, so it doesn't check itself.
		if (SameCell(a, apples[i].cell)) return true; // If the cell is occupied by another apple, return true.
	}
	return false;
}

// A function that spawns apples
void SpawnApple(Food* apples, int index, int appleCount, Point head, const Point* tail, int nTail) {
	// Checks if there are enough cells to spawn an apple.
	int freeCells = MAX_GRID_CELLS_X * MAX_GRID_CELLS_Y - 1 - nTail - (appleCount - 1); 
	if (freeCells <= 0) return; // if all cells are occupied skips this do condition for do while.
	do {
		apples[index].cell = RandomCell();
		// will keep spawning apples if cells are free and not occupied
	} while (!isCellFree(apples[index].cell, head, tail, nTail) || isOccupiedByApple(apples[index].cell, apples, appleCount, index));
}


// A function that applies buffs depending on the chosen buff
void ApplyBuff(BuffType type, float& moveInterval, Score& appleValue, float& totalScore, Food* apples, int& appleCount, Point head, const Point* tail, int& nTail, int& buffTail) {
	// Using switch case, because using enum typedef
	switch (type) {
		case BUFF_SPAWN:
			if (appleCount < MAX_APPLES) {
				appleCount++;
				SpawnApple(apples, appleCount + 1, appleCount, head, tail, nTail);
			}
			break;
		case BUFF_GROW:
			buffTail++;
			break;
		case BUFF_MULT:
			appleValue.multiplier += 0.5;
			break;
		case BUFF_SPEED:
			if (moveInterval > 0.05f) moveInterval -= 0.02f;
			break;
		case BUFF_SCORE:
			appleValue.score += 10;
			break;
		case BUFF_GOLD:
			for (int a = 0; a < MAX_APPLES; a++) apples[a].color = GOLD;
			break;
		}
}

int main() {
	// Initialization

	// -- Boolean variables for checks
	// Game Over check
	bool gameOver = false;
	
	// Check for food collision with snake check
	bool foodCol = false;

	// -- Screen height and Width definition
	const int gridWidth = MAX_GRID_CELLS_X * GRID_CELL_SIZE;
	const int gridHeight = MAX_GRID_CELLS_Y * GRID_CELL_SIZE;
	const int margin = 80; // margin for grid, so that there is free space for controls or score

	// Defines window screen size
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

	// Player movement
	float moveTimer = 0.0f;
	const float baseMoveInterval = 0.12f;
	float moveInterval = baseMoveInterval;

	// Tail setup
	Point dir = { 1, 0 };
	Point tail[MAX_GRID_CELLS_X * MAX_GRID_CELLS_Y];
	int nTail = 0;
	int buffTail = 1;
	int allowSacrifice = 1;
	int timesSacrificed = 0;

	// Score setup
	float totalScore = 0.0f;

	// Food setup
	Food apples[MAX_APPLES] = { 0 };
	int appleCount = 1;

	Score appleValue = { 10, 1.0f };

	for (int i = 0; i < MAX_APPLES; i++) apples[i].color = GREEN;
	SpawnApple(apples, 0, appleCount, player.cell, tail, nTail);

	// buff array for selection
	int offered[3];
	Rectangle cards[3];
	
	// Keeping these for debug;
	//cards[0] = { gridX / 2 - 30 , 150, 230, 100 };
	//cards[1] = { gridX / 2 - 30 , 300, 230, 100 };
	//cards[2] = { gridX / 2 - 30 , 450, 230, 100 };
	
	// For loop to generate buff cards
	for (int i = 1; i < 4; i++) {
		cards[i - 1] = { gridX / 2 - 30 , (float)i * 150, 230, 100 };
	}

	// exit check
	bool exit = false;

	// Grid position setup
	Vector2 gridPosition = { float(margin), float(margin) };
 
	// frame counter for the main screen
	int framesCounter = 0;

	// Setting target fps 60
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

				// Checks collision of mouse and if it is clicked while in the specified area, the screen will change or game exit.
				if (CheckCollisionPointRec(mousePosition, startButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = GAME;
				}

				if (CheckCollisionPointRec(mousePosition, settingsButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = SETTINGS;
				}

				if (CheckCollisionPointRec(mousePosition, exitButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					exit = true;
				}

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
					buffTail = 1;
					dir = Point{ 1, 0 };

					// player movement reset
					moveInterval = baseMoveInterval;

					// food reset
					appleCount = 1;
					appleValue = { 10, 1.0f };
					SpawnApple(apples, 0, appleCount, player.cell, tail, nTail);

					// timer reset and gameOver status reset
					moveTimer = 0;
					gameOver = false;

					// score reset
					totalScore = 0.0f;

					// game state reset
					roundState = WAIT;
				}

				// Game logic
				// Waits for the user to be ready, if ready press space and game starts countdown
				if (roundState == WAIT && IsKeyPressed(KEY_SPACE)) {
					roundState = COUNTDOWN; // changes round state to countdown
					countdownTimer = 3.0f;
				}
				else if (roundState == COUNTDOWN) {
					// subtracts countdown timer from GetFrameTime() function
					countdownTimer -= GetFrameTime();
					// if the timer ends, changes round State to running and sets the moveTimer and countdownTimer to 0.0f
					if (countdownTimer <= 0.0f) {
						roundState = RUNNING;
						moveTimer = 0.0f;
						countdownTimer = 0.0f;
					}
				}

				// Game pause for settings screen (nothing in it currently) when pressing key P
				if (roundState == RUNNING && IsKeyPressed(KEY_SPACE)) {
					roundState = PAUSE;
				}
				// Game unpauses if key P is pressed again
				else if (roundState == PAUSE && IsKeyPressed(KEY_SPACE)) {
					roundState = RUNNING;
				}

				// Game pause for buff selection when pressing C key in the running state. 
				// Also checks if the player tail is long enough
				if (roundState == RUNNING && IsKeyPressed(KEY_C) && nTail > allowSacrifice) {
					roundState = BUFF_SELECT;
					// increases tail sacrifice allowance, or required length of tail to sacrifice it.
					allowSacrifice += 1 + (1 * timesSacrificed);
					timesSacrificed++;
					// 1st time 2: 2nd time 4: 3rd time 7: 4th time 11:
					// calls fucnction RollBuffs to pick random buffs from the buff library.
					RollBuffs(offered);
				}
				// In the BUFF SELECT screen gives 3 buffs and resets the nTail array to 0
				if (roundState == BUFF_SELECT) {
					for (int i = 0; i < 3; i++) {
						// Click handling
						if (CheckCollisionPointRec(mousePosition, cards[i]) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
							ApplyBuff(buffLibrary[offered[i]].buff, moveInterval, appleValue, totalScore, apples, appleCount, player.cell, tail, nTail, buffTail);
							nTail = 0;
							roundState = RUNNING;
						}
					}
				}

				// Game Logic when game Running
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
						for (int a = 0; a < appleCount; a++) {
							if (!gameOver && SameCell(player.cell, apples[a].cell)) {
								for (int i = 0; i < buffTail; i++) {
									tail[nTail] = next;
									nTail++;
								}

								totalScore += appleValue.score * appleValue.multiplier;

								do {
									apples[a].cell = RandomCell();
								} while (!isCellFree(apples[a].cell, player.cell, tail, nTail));
							}
						}
					}
				}

				// Boundary checking (PLAYER)
				if (player.cell.x < 0) player.cell.x = 0;
				else if (player.cell.x >= MAX_GRID_CELLS_X) player.cell.x = MAX_GRID_CELLS_X - 1;
				if (player.cell.y < 0) player.cell.y = 0;
				else if (player.cell.y >= MAX_GRID_CELLS_Y) player.cell.y = MAX_GRID_CELLS_Y - 1;

				// Boundary checking (FRUITS)
				for (int a = 0; a < appleCount; a++) {
					if (apples[a].cell.x < 0) apples[a].cell.x = 0;
					else if (apples[a].cell.x >= MAX_GRID_CELLS_X) apples[a].cell.x = MAX_GRID_CELLS_X - 1;
					if (apples[a].cell.y < 0) apples[a].cell.y = 0;
					else if (apples[a].cell.y >= MAX_GRID_CELLS_Y) apples[a].cell.y = MAX_GRID_CELLS_Y - 1;
				}
			} break;

			// Settings screen with logic for changing settings and returning to main screen.
			case SETTINGS: {

				// Nothing is here so a MAIN screen button is here to go back to main screen
				if (CheckCollisionPointRec(mousePosition, backButton) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
					currentScreen = MAIN;
				}

			}
		}

		// ------------------------------------------------------------------------------------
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

					// Draws the main menu buttons
					DrawRectangleRec(startButton, GRAY);
					DrawText("START GAME", startButton.x + 17, startButton.y + 10, 20, LIGHTGRAY);

					DrawRectangleRec(settingsButton, GRAY);
					DrawText("SETTINGS", settingsButton.x + 17, settingsButton.y + 10, 20, LIGHTGRAY);

					DrawRectangleRec(exitButton, GRAY);
					DrawText("EXIT", exitButton.x + 17, exitButton.y + 10, 20, MAROON);

				} break;

				// Game screen drawing.
				case GAME: {

					// Draw score info
					DrawText(TextFormat("Score: %.1f", totalScore), margin, (int)gridPosition.y + MAX_GRID_CELLS_Y * GRID_CELL_SIZE + 10, 20, DARKGRAY);

					// Draw controls info
					DrawText(
						TextFormat("[ARROWS] Move Player \n[SPACEBAR] Pause Game \n[C] Sacrifice Tail (Needed length: %d)", allowSacrifice),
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

					// Apple drawing
					for (int a = 0; a < appleCount; a++) {
						DrawRectangle(
							(int)gridPosition.x + apples[a].cell.x * GRID_CELL_SIZE,
							(int)gridPosition.y + apples[a].cell.y * GRID_CELL_SIZE,
							GRID_CELL_SIZE + 1,
							GRID_CELL_SIZE + 1,
							apples[a].color
						);
					}

					// BUFF Card drawing
					if (roundState == BUFF_SELECT) {
						DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));

						// For each select buff (3 selected in total) draws corresponding cards with buff name and description 
						for (int i = 0; i < 3; i++) {
							const Buff& b = buffLibrary[offered[i]];
							bool hovered = CheckCollisionPointRec(mousePosition, cards[i]);

							DrawRectangleRec(cards[i], hovered ? LIGHTGRAY : GRAY);
							DrawText(b.name, (int)cards[i].x + 10, (int)cards[i].y + 10, 20, BLACK);
							DrawText(b.description, (int)cards[i].x + 10, (int)cards[i].y + 50, 20, DARKGRAY);
						}
					}

					// If game over draws black square with restart prompt
					if (gameOver) {
						DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText("GAME OVER\nPress R to restart", backgroundBlock.x + 10, backgroundBlock.y + 10, 28, RED);

					}

					// if roundState is WAIT draws black square with start prompt
					if (roundState == WAIT) {
						DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText("Press SPACEBAR\nto start the game!", backgroundBlock.x + 10, backgroundBlock.y + 10, 30, RED);

					}
					// if roundState is COUNTDOWN draws black square with the countdown
					else if (roundState == COUNTDOWN) {

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText(TextFormat("Game starts in: %.1f", countdownTimer), backgroundBlock.x + 10, backgroundBlock.y + 10, 30, RED);

					}
					else if (roundState == PAUSE) {
						DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));

						DrawRectangleRec(backgroundBlock, BLACK);
						DrawText("Press SPACEBAR to\nto unpause!", backgroundBlock.x + 10, backgroundBlock.y + 10, 30, RED);
					}

				} break;
			
				// Settings screen drawing.
				case SETTINGS: {

					DrawText("Work In Progress...", gridX / 2 - 25, gridY / 2, 20, GRAY);

					DrawRectangleRec(backButton, GRAY);
					DrawText("<- BACK", backButton.x + 17, backButton.y + 10, 20, LIGHTGRAY);
					
				} break;
			}
			
		EndDrawing();
	}

	CloseWindow();

	return 0;
}