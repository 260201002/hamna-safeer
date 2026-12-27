// Name: Hamna Safeer
// Student ID: 260201002
// Section: ____
// Name: safia siyal
// Student ID: 260201056
// Section: cs-07-B

#include "util.h"    // drawing helpers (DrawCircle, DrawSquare, etc.)
#include <iostream>  // for cout / cin
#include <string>    // for string
#include <cmath>     // for cos, sin, sqrt, etc.
#include <cstdlib>   // for rand
#include <fstream>   // for reading and writing files

using namespace std;

// Position of the player's car; (0, 0) is the bottom-left corner
int carX = 0;      // left column
int carY = 760;    // top row (19 * 40)

// The player's score
int score = 0;

// Sets up the coordinate system of the window
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

const int CELL_SIZE = 40;    // size of one cell in pixels
const int BOARD_CELLS = 20;  // board is 20 x 20

// true means that cell is a building: building[row][column]
bool building[BOARD_CELLS][BOARD_CELLS] = {false};

// City map: '#' is a building, '.' is a road (first line = top of screen)
const string CITY_MAP[BOARD_CELLS] = {
    "....................",
    ".###..##...####..#..",
    ".#....##......#..##.",
    ".#..........#.......",
    "......####..#...###.",
    "..##.....#..###...#.",
    "...#.....#..........",
    ".#.#..##....##..#...",
    ".#....#......#..##..",
    ".###.....###........",
    ".....##....#...###..",
    "..#..#..#......#....",
    "..#.....#..##.......",
    "..####..#...#..##.#.",
    ".............#..#.#.",
    ".##..###..#.....#...",
    ".#.....#..###.......",
    ".#..#........##..##.",
    "....##..##....#...#.",
    "....................",
};

// Copies the map into the building array
void setupBuildings() {
    for (int row = 0; row < BOARD_CELLS; row++) {
        for (int col = 0; col < BOARD_CELLS; col++) {
            // row 0 is the bottom of the screen, so read the map backwards
            building[row][col] = CITY_MAP[BOARD_CELLS - 1 - row][col] == '#';
        }
    }
}

const int MAX_PASSENGERS = 5;
int passengerCol[MAX_PASSENGERS];
int passengerRow[MAX_PASSENGERS];
int passengerCount = 0;

// true if a passenger is standing on this cell
bool hasPassengerAt(int col, int row) {
    for (int i = 0; i < passengerCount; i++) {
        if (passengerCol[i] == col && passengerRow[i] == row) {
            return true;
        }
    }
    return false;
}

// Places 3 to 5 passengers on random empty road cells
void spawnPassengers() {
    int total = 3 + rand() % 3;
    while (passengerCount < total) {
        int col = rand() % BOARD_CELLS;
        int row = rand() % BOARD_CELLS;
        bool taxiCell = col == carX / CELL_SIZE && row == carY / CELL_SIZE;

        if (!building[row][col] && !taxiCell && !hasPassengerAt(col, row)) {
            passengerCol[passengerCount] = col;
            passengerRow[passengerCount] = row;
            passengerCount++;
        }
    }
}

// Draws each passenger as a small person: head, body and legs
void drawPassengers() {
    for (int i = 0; i < passengerCount; i++) {
        // bottom-left corner of the passenger's cell
        int x = passengerCol[i] * CELL_SIZE;
        int y = passengerRow[i] * CELL_SIZE;

        DrawCircle(x + 20, y + 30, 6, colors[BLACK]);        // head
        DrawTriangle(x + 9, y + 10,                          // body
                     x + 31, y + 10,
                     x + 20, y + 26, colors[RED]);
        DrawLine(x + 16, y + 10, x + 16, y + 3, 3, colors[BLACK]);  // left leg
        DrawLine(x + 24, y + 10, x + 24, y + 3, 3, colors[BLACK]);  // right leg
    }
}

const int OBSTACLES = 6;
const int START_CARS = 4;   // cars on the board when the game starts
int obstacleCol[OBSTACLES], obstacleRow[OBSTACLES];
// dynamic arrays (pointers), because the number of cars grows during the game
int *otherCol = nullptr;
int *otherRow = nullptr;
int *otherDir = nullptr;
// directions: 0 = right, 1 = left, 2 = up, 3 = down
const int DX[4] = {1, -1, 0, 0};
const int DY[4] = {0, 0, 1, -1};
int lastMoveTick = 0;       // when the taxi last moved
int obstacleCount = 0;
int otherCount = 0;
int timerTicks = 0;
bool yellowTaxi = true;    // color of the player's taxi
int carDelay = 5;          // cars move once every 5 ticks (smaller = faster)
int dropCount = 0;         // passengers dropped so far

// true if the cell is a road with nothing standing on it
bool isFree(int col, int row) {
    if (col < 0 || col >= BOARD_CELLS || row < 0 || row >= BOARD_CELLS) return false;
    if (building[row][col] || hasPassengerAt(col, row)) return false;
    if (col == carX / CELL_SIZE && row == carY / CELL_SIZE) return false;

    for (int i = 0; i < obstacleCount; i++) {
        if (obstacleCol[i] == col && obstacleRow[i] == row) return false;
    }
    for (int i = 0; i < otherCount; i++) {
        if (otherCol[i] == col && otherRow[i] == row) return false;
    }
    return true;
}
// Makes a bigger array, copies the old values and adds one new value at the end
void growArray(int *&list, int size, int value) {
    int *bigger = new int[size + 1];
    for (int i = 0; i < size; i++) {
        bigger[i] = list[i];
    }
    bigger[size] = value;
    delete[] list;          // free the old memory
    list = bigger;
}

// Adds one car on a random free cell
void addCar() {
    int col, row;
    do {
        col = rand() % BOARD_CELLS;
        row = rand() % BOARD_CELLS;
    } while (!isFree(col, row));

    growArray(otherCol, otherCount, col);
    growArray(otherRow, otherCount, row);
    growArray(otherDir, otherCount, rand() % 4);
    otherCount++;
}

// Frees the memory used by the cars
void deleteCars() {
    delete[] otherCol;
    delete[] otherRow;
    delete[] otherDir;
    otherCol = otherRow = otherDir = nullptr;
    otherCount = 0;
}
// Places obstacles and other cars on random free cells
void spawnObstaclesAndCars() {
    while (obstacleCount < OBSTACLES) {
        int col = rand() % BOARD_CELLS;
        int row = rand() % BOARD_CELLS;
        if (isFree(col, row)) {
            obstacleCol[obstacleCount] = col;
            obstacleRow[obstacleCount] = row;
            obstacleCount++;
        }
    }
        while (otherCount < START_CARS) {
        addCar();
    }
}

// Each car moves one cell; if the way is blocked it picks another direction
void moveOtherCars() {
    for (int i = 0; i < otherCount; i++) {
        int dir = otherDir[i];

        if (!isFree(otherCol[i] + DX[dir], otherRow[i] + DY[dir])) {
            // check all four directions, starting from a random one
            int start = rand() % 4;
            for (int k = 0; k < 4; k++) {
                dir = (start + k) % 4;
                if (isFree(otherCol[i] + DX[dir], otherRow[i] + DY[dir])) break;
            }
            otherDir[i] = dir;
        }

        if (isFree(otherCol[i] + DX[dir], otherRow[i] + DY[dir])) {
            otherCol[i] += DX[dir];
            otherRow[i] += DY[dir];
        }
    }
}

// Obstacles are trees, other cars are blue with two wheels
void drawObstaclesAndCars() {
    for (int i = 0; i < obstacleCount; i++) {
        int x = obstacleCol[i] * CELL_SIZE;
        int y = obstacleRow[i] * CELL_SIZE;
        DrawLine(x + 20, y + 4, x + 20, y + 18, 6, colors[BLACK]);
        DrawCircle(x + 20, y + 24, 12, colors[DARK_OLIVE_GREEN]);
    }
    for (int i = 0; i < otherCount; i++) {
        int x = otherCol[i] * CELL_SIZE;
        int y = otherRow[i] * CELL_SIZE;
        DrawRoundRect(x + 3, y + 10, 34, 20, colors[BLUE], 6);
        DrawCircle(x + 11, y + 10, 5, colors[BLACK]);
        DrawCircle(x + 29, y + 10, 5, colors[BLACK]);
    }
}

const int DROP_POINTS = 10;       // change according to instructions
const int OBSTACLE_PENALTY = 2;
const int CAR_PENALTY = 3;
bool carrying = false;            // is a passenger in the taxi?
int destCol = -1, destRow = -1;   // drop-off cell

// Picks a random free cell that is not the drop-off cell
void randomFreeCell(int &col, int &row) {
    do {
        col = rand() % BOARD_CELLS;
        row = rand() % BOARD_CELLS;
    } while (!isFree(col, row) || (col == destCol && row == destRow));
}

// Space: pick up a neighbouring passenger, or drop at the green square
void pickOrDrop() {
    int taxiCol = carX / CELL_SIZE;
    int taxiRow = carY / CELL_SIZE;

    if (carrying) {
        if (taxiCol == destCol && taxiRow == destRow) {
            carrying = false;
            score += DROP_POINTS;
            
            // after every 2 drops, the other cars get faster
            dropCount++;
            if (dropCount % 2 == 0 && carDelay > 1) {
                carDelay--;
            }
                        // and one more car joins the road
            if (dropCount % 2 == 0) {
                addCar();
            }
            destCol = destRow = -1;
        }
        return;
    }
    for (int i = 0; i < passengerCount; i++) {
        if (abs(passengerCol[i] - taxiCol) + abs(passengerRow[i] - taxiRow) == 1) {
                        // remember where the passenger was standing
            int pickCol = passengerCol[i];
            int pickRow = passengerRow[i];
            // remove this passenger by moving the last one into its place
            passengerCount--;
            passengerCol[i] = passengerCol[passengerCount];
            passengerRow[i] = passengerRow[passengerCount];
            carrying = true;
                        // the destination must not be the pickup cell
            // (use new variables here, otherwise randomFreeCell never stops)
            int newCol, newRow;
            do {
                randomFreeCell(newCol, newRow);
            } while (newCol == pickCol && newRow == pickRow);
            destCol = newCol;
            destRow = newRow;

            // there must always be at least 3 passengers
            if (passengerCount < 3) {
                int col, row;
                randomFreeCell(col, row);
                passengerCol[passengerCount] = col;
                passengerRow[passengerCount] = row;
                passengerCount++;
            }
            return;
        }
    }
}

// Draws roads in white and buildings in black
void drawBoard() {
    for (int row = 0; row < BOARD_CELLS; row++) {
        for (int col = 0; col < BOARD_CELLS; col++) {
            if (building[row][col]) {
                DrawSquare(col * CELL_SIZE, row * CELL_SIZE, CELL_SIZE - 1, colors[BLACK]);
                // four windows on every building
                DrawSquare(col * CELL_SIZE + 8,  row * CELL_SIZE + 8,  8, colors[YELLOW]);
                DrawSquare(col * CELL_SIZE + 24, row * CELL_SIZE + 8,  8, colors[YELLOW]);
                DrawSquare(col * CELL_SIZE + 8,  row * CELL_SIZE + 24, 8, colors[YELLOW]);
                DrawSquare(col * CELL_SIZE + 24, row * CELL_SIZE + 24, 8, colors[YELLOW]);
            } else {
                DrawSquare(col * CELL_SIZE, row * CELL_SIZE, CELL_SIZE - 1, colors[WHITE]);
            }
        }
    }
}

// Which screen is showing right now
const int MENU = 0, COLOR_SELECT = 1, NAME_ENTRY = 2, PLAYING = 3, GAME_OVER = 4, LEADERBOARD = 5;
const int GAME_TICKS = 1800;   // 3 minutes (1 tick = 100 ms)
int ticksUsed = 0;
int screen = MENU;
string playerName = "";

// Top 5 names and scores
string topNames[5];
int topScores[5];
int topCount = 0;

// Reads highscores.txt; the list stays empty if the file does not exist
void loadScores() {
    ifstream file("highscores.txt");
    topCount = 0;
    while (topCount < 5 && file >> topNames[topCount] >> topScores[topCount]) {
        topCount++;
    }
}

// Adds the current score if it makes the top 5 and rewrites the file
void saveScore() {
    loadScores();
    int position = 0;
    while (position < topCount && topScores[position] >= score) {
        position++;
    }
    if (position == 5) return;        // not good enough

    if (topCount < 5) topCount++;
    for (int i = topCount - 1; i > position; i--) {
        topNames[i] = topNames[i - 1];
        topScores[i] = topScores[i - 1];
    }
    topNames[position] = playerName;
    topScores[position] = score;

    ofstream file("highscores.txt");
    for (int i = 0; i < topCount; i++) {
        file << topNames[i] << " " << topScores[i] << endl;
    }
}

// A rounded button with text on it
void drawButton(int y, string label, int color) {
    DrawRoundRect(360, y, 300, 50, colors[color], 15);
    DrawString(400, y + 18, label, colors[BLACK]);
}

// A small taxi picture: body, roof and two wheels
void drawTaxiPicture(int x, int y, int color) {
    DrawRoundRect(x, y, 120, 40, colors[color], 12);
    DrawRoundRect(x + 25, y + 30, 70, 35, colors[color], 12);
    DrawCircle(x + 28, y, 14, colors[MISTY_ROSE]);
    DrawCircle(x + 92, y, 14, colors[MISTY_ROSE]);
}

// Draws the screens shown before the game
void drawMenuScreens() {
    DrawString(440, 720, "RUSH HOUR", colors[YELLOW]);

    if (screen == GAME_OVER) {
               if (score >= 100) {
            DrawString(430, 550, "YOU WIN!", colors[LIME_GREEN]);
        } else {
            DrawString(430, 550, "GAME OVER", colors[RED]);
        }
        DrawString(430, 490, "Score = " + Num2Str(score), colors[MISTY_ROSE]);
        drawButton(380, "M.  Main Menu", LIME_GREEN);
    } else if (screen == LEADERBOARD) {
        DrawString(460, 640, "TOP 5", colors[MISTY_ROSE]);
        if (topCount == 0) {
            DrawString(430, 560, "No scores yet", colors[MISTY_ROSE]);
        }
        for (int i = 0; i < topCount; i++) {
            DrawString(400, 580 - i * 45, topNames[i] + "    " + Num2Str(topScores[i]), colors[MISTY_ROSE]);
        }
        drawButton(280, "M.  Main Menu", LIME_GREEN);
    } else if (screen == MENU) {
        drawTaxiPicture(450, 580, YELLOW);
        drawButton(440, "1.  Start Game", LIME_GREEN);
        drawButton(370, "2.  Leaderboard", YELLOW);
        drawButton(300, "Esc.  Exit", MISTY_ROSE);
    } else if (screen == COLOR_SELECT) {
        DrawString(420, 620, "Choose your taxi", colors[MISTY_ROSE]);
        drawTaxiPicture(330, 510, YELLOW);
        drawTaxiPicture(570, 510, RED);
        drawButton(410, "Y.  Yellow", YELLOW);
        drawButton(340, "R.  Red", RED);
        drawButton(270, "A.  Random", MISTY_ROSE);
    } else {
        drawTaxiPicture(450, 580, yellowTaxi ? YELLOW : RED);
        DrawString(350, 500, "Type your name and press Enter", colors[MISTY_ROSE]);
        drawButton(420, playerName + "_", MISTY_ROSE);
    }
}

// Draws the taxi in the chosen color
void drawCar() {
    DrawSquare(carX, carY, CELL_SIZE - 1, colors[yellowTaxi ? YELLOW : RED]);
}

// Draws everything on screen
void GameDisplay() {
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glClear(GL_COLOR_BUFFER_BIT);

    if (screen != PLAYING) {
        drawMenuScreens();
        glutSwapBuffers();
        return;
    }

    drawBoard();
    if (carrying) {
        DrawSquare(destCol * CELL_SIZE + 3, destRow * CELL_SIZE + 3, 34, colors[LIME_GREEN]);
    }
    drawPassengers();
    drawObstaclesAndCars();
    DrawString(830, 800, "Score = " + Num2Str(score), colors[MISTY_ROSE]);
    DrawString(830, 750, playerName, colors[MISTY_ROSE]);
    DrawString(830, 700, "Time = " + Num2Str((GAME_TICKS - ticksUsed) / 10), colors[MISTY_ROSE]);
    drawCar();

    glutSwapBuffers();
}

// Arrow keys move the taxi one cell, only onto a road
void NonPrintableKeys(int key, int x, int y) {
    if (screen != PLAYING) return;
    
    // yellow taxi is faster: it can move every tick, red every 2 ticks
    int wait = yellowTaxi ? 1 : 2;
    if (timerTicks - lastMoveTick < wait) return;
    lastMoveTick = timerTicks;

    int col = carX / CELL_SIZE;
    int row = carY / CELL_SIZE;

    if (key == GLUT_KEY_LEFT) {
        col--;
    }
    else if (key == GLUT_KEY_RIGHT) {
        col++;
    }
    else if (key == GLUT_KEY_UP) {
        row++;
    }
    else if (key == GLUT_KEY_DOWN) {
        row--;
    }

    bool onBoard = col >= 0 && col < BOARD_CELLS && row >= 0 && row < BOARD_CELLS;
       // lose points on collision, depending on taxi colour
    for (int i = 0; i < obstacleCount; i++) {
        if (obstacleCol[i] == col && obstacleRow[i] == row) score -= yellowTaxi ? 4 : 2;
    }
    for (int i = 0; i < otherCount; i++) {
        if (otherCol[i] == col && otherRow[i] == row) score -= yellowTaxi ? 2 : 3;
    }
    if (onBoard && hasPassengerAt(col, row)) score -= 5;   // hit a person

       if (onBoard && isFree(col, row)) {
        int oldCol = carX / CELL_SIZE;
        int oldRow = carY / CELL_SIZE;
        carX = col * CELL_SIZE;
        carY = row * CELL_SIZE;

        // +1 point for every car the taxi overtakes
        for (int i = 0; i < otherCount; i++) {
            int dir = otherDir[i];
            // the car must be going the same way as the taxi
            bool sameWay = DX[dir] == col - oldCol && DY[dir] == row - oldRow;
            // and it was right beside the taxi before this move
            bool beside;
            if (col != oldCol) {
                beside = otherCol[i] == oldCol && abs(otherRow[i] - oldRow) == 1;
            } else {
                beside = otherRow[i] == oldRow && abs(otherCol[i] - oldCol) == 1;
            }
            if (sameWay && beside) score += 1;
        }
    }
    glutPostRedisplay();
}

// Puts everything back to the start for a new game
void startGame() {
    carX = 0;
    carY = 760;
    score = 0;
    ticksUsed = 0;
        carDelay = 5;    // cars start slow again
    dropCount = 0;
    carrying = false;
    destCol = destRow = -1;
    passengerCount = 0;
    obstacleCount = 0;
        deleteCars();      // remove the cars of the last game
    spawnPassengers();
    spawnObstaclesAndCars();
    screen = PLAYING;
}

// Letter keys do different things on each screen
void PrintableKeys(unsigned char key, int x, int y) {
    if (key == 27) {          deleteCars();         // Escape closes the game
        exit(0);
    }

    if (screen == MENU) {
        if (key == '1') screen = COLOR_SELECT;
        if (key == '2') {
            loadScores();
            screen = LEADERBOARD;
        }
    }
    else if (screen == COLOR_SELECT) {
        if (key == 'y' || key == 'Y') {
            yellowTaxi = true;
            screen = NAME_ENTRY;
        } else if (key == 'r' || key == 'R') {
            yellowTaxi = false;
            screen = NAME_ENTRY;
        } else if (key == 'a' || key == 'A') {
            yellowTaxi = rand() % 2 == 0;
            screen = NAME_ENTRY;
        }
    }
    else if (screen == NAME_ENTRY) {
        if (key == 13 && playerName != "") {          // Enter
            startGame();
        } else if (key == 8 && playerName != "") {    // Backspace
            playerName.erase(playerName.size() - 1);
        } else if (isalnum(key) && playerName.size() < 12) {
            playerName += key;
        }
    }
    else if (screen == PLAYING && key == ' ') {
        pickOrDrop();
    }
    else if ((screen == GAME_OVER || screen == LEADERBOARD) && (key == 'm' || key == 'M')) {
        playerName = "";
        screen = MENU;
    }
    glutPostRedisplay();
}

// Runs every 100 ms
void Timer(int unused) {
    timerTicks++;
    if (screen == PLAYING) {
        ticksUsed++;
        if (ticksUsed >= GAME_TICKS) {
            saveScore();
            screen = GAME_OVER;
        }
    }
        if (screen == PLAYING && timerTicks % carDelay == 0) {   // move the other cars
        moveOtherCars();
    }
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int x, int y) {
    glutPostRedisplay();
}

void MousePressedAndMoved(int x, int y) {
    glutPostRedisplay();
}

void MouseClicked(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        cout << "Left click at (" << x << ", " << y << ")" << endl;
    }
    else if (button == GLUT_RIGHT_BUTTON && state == GLUT_DOWN) {
        cout << "Right click at (" << x << ", " << y << ")" << endl;
    }
    glutPostRedisplay();
}

int main(int argc, char* argv[]) {
    int windowWidth  = 1020;
    int windowHeight = 840;

    InitRandomizer();
    setupBuildings();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Rush Hour - Department of Computing");
    SetCanvasSize(windowWidth, windowHeight);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(100, Timer, 0);

    glutMainLoop();
    return 0;
}