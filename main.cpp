/**
* Author: Suha Hoque
* Assignment: Pong Clone
* Date due: [02/28/2026]
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "CS3113/cs3113.h"

constexpr int SCREEN_WIDTH = 800;
constexpr int SCREEN_HEIGHT = 450;
constexpr int FPS = 60;

constexpr float BEE_SPEED = 350.0f;
constexpr float FLOWER_SPEED = 320.0f;

constexpr int WIN_SCORE = 5;

constexpr Vector2 ORIGIN = {SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };

constexpr Vector2 BEE_BASE_SIZE = {80.0f, 120.0f};
constexpr Vector2 FLOWER_BASE_SIZE = {45.0f, 45.0f};

constexpr Vector2 BEE1_INIT_POSITION = {60.0f, ORIGIN.y};
constexpr Vector2 BEE2_INIT_POSITION = {SCREEN_WIDTH - 60.0f, ORIGIN.y};

// https://www.vexels.com/png-svg/preview/235688/cute-semi-flat-stroke-bee-top-view
constexpr char BEE_FP[] = "assets/game/bee.png"; 
// https://www.hiclipart.com/search?clipart=cartoon+Flower
constexpr char FLOWER_FP[] = "assets/game/flower.png"; 
// https://www.vectorstock.com/royalty-free-vector/seamless-texture-cartoon-grass-green-plants-vector-37561963
constexpr char BG_FP[] = "assets/game/background.jpeg"; 
// i used camva for the two messages below
constexpr char PLAYER1_WON_FP[] = "assets/game/player1won.png";
constexpr char PLAYER2_WON_FP[] = "assets/game/player2won.png";

AppStatus gAppStatus = RUNNING;

float gAngle = 0.0f;
float gPreviousTicks = 0.0f;

bool gGameOver = false;
bool gOnePlayerMode = false;
int gScoreBee1 = 0;
int gScoreBee2 = 0;
int gActiveCount = 1;

Vector2 gBee1Position = BEE1_INIT_POSITION;
Vector2 gBee1Movement = {0.0f, 0.0f};
Vector2 gBee1Scale = BEE_BASE_SIZE;

Vector2 gBee2Position = BEE2_INIT_POSITION;
Vector2 gBee2Movement = {0.0f, 0.0f};
Vector2 gBee2Scale = BEE_BASE_SIZE;

Vector2 gFlowerPositions[3] = {ORIGIN, ORIGIN, ORIGIN};
Vector2 gFlowerMovements[3] = {{0.0f, 0.0f}, {0.0f, 0.0f}, {0.0f, 0.0f}};
Vector2 gFlowerScale = FLOWER_BASE_SIZE;
bool gFlowerActive[3] = {true, false, false}; // start with one active flower on screen

Texture2D gBeeTexture;
Texture2D gFlowerTexture;
Texture2D gBackgroundTexture;
Texture2D gPlayer1WonTexture;
Texture2D gPlayer2WonTexture;

bool gBee1Won = false; // used for endgame message

void initialise();
void processInput();
void update();
void render();
void shutdown();

bool isColliding(const Vector2 *postionA,  const Vector2 *scaleA,
                const Vector2 *positionB, const Vector2 *scaleB);

void renderObject(const Texture2D *texture, const Vector2 *position,
                const Vector2 *scale);

void setFlowers(int count);

void resetFlower(int index, float directionX);

void boundaryCheck(Vector2 *position, const Vector2 *scale);


// handles box-to-box collision (exercise 3)
bool isColliding(const Vector2 *postionA, const Vector2 *scaleA,
                 const Vector2 *positionB, const Vector2 *scaleB)
{
    float xDistance = fabs(postionA->x - positionB->x) - ((scaleA->x + scaleB->x) / 2.0f);
    float yDistance = fabs(postionA->y - positionB->y) - ((scaleA->y + scaleB->y) / 2.0f);

    if (xDistance < 0.0f && yDistance < 0.0f) return true;
    return false;
}


// used to render objects (exercise 3)
void renderObject(const Texture2D *texture, const Vector2 *position,
                  const Vector2 *scale)
{
    Rectangle textureArea = {
        0.0f, 0.0f,
        static_cast<float>(texture->width),
        static_cast<float>(texture->height)
    };

    Rectangle destinationArea = {
        position->x,
        position->y,
        static_cast<float>(scale->x),
        static_cast<float>(scale->y)
    };

    Vector2 originOffset = {
        static_cast<float>(scale->x) / 2.0f,
        static_cast<float>(scale->y) / 2.0f
    };

    DrawTexturePro(
        *texture,
        textureArea, destinationArea, originOffset,
        gAngle, WHITE
    );
}


// resets a flower to the center with a specified x-direction and normalize the movement
void resetFlower(int index, float directionX)
{
    float offsetsY[3] = {-40.0f, 0.0f, 40.0f}; 
    gFlowerPositions[index] = {ORIGIN.x, ORIGIN.y + offsetsY[index]};

    gFlowerMovements[index] = {directionX, (index == 1) ? 0.0f : (index == 0 ? -0.6f : 0.6f)};
    if (GetLength(&gFlowerMovements[index]) > 0.0f) Normalise(&gFlowerMovements[index]);
}


// sets the number of active flowers and updates the array to display the correct # of flowers
void setFlowers(int count)
{
    gActiveCount = count;

    for (int i = 0; i < 3; i++)
        gFlowerActive[i] = (i < count);

    for (int i = 0; i < count; i++)
        resetFlower(i, 1.0f);
}

// checks the top and bottom boundary of the screen
void boundaryCheck(Vector2 *position, const Vector2 *scale)
{
    float halfHeight = scale->y / 2.0f;
    if (position->y - halfHeight < 0.0f) position->y = halfHeight; // top
    if (position->y + halfHeight > SCREEN_HEIGHT) position->y = SCREEN_HEIGHT - halfHeight; // bottom
}


void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Project 2: Bee Pong");

    gBeeTexture = LoadTexture(BEE_FP);
    gFlowerTexture = LoadTexture(FLOWER_FP);
    gBackgroundTexture = LoadTexture(BG_FP);
    gPlayer1WonTexture = LoadTexture(PLAYER1_WON_FP);
    gPlayer2WonTexture = LoadTexture(PLAYER2_WON_FP);

    setFlowers(1); // start with 1 flower
    SetTargetFPS(FPS);
}


void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose())
        gAppStatus = TERMINATED;

    // end game
    if (gGameOver) return;    

    // set # of flowers based on user input
    if (IsKeyPressed(KEY_ONE)) setFlowers(1);
    if (IsKeyPressed(KEY_TWO)) setFlowers(2);
    if (IsKeyPressed(KEY_THREE)) setFlowers(3);    

    // one-player mode (player 2 is toggled off)
    if (IsKeyPressed(KEY_T))
    {
        gOnePlayerMode = !gOnePlayerMode;

        if (gOnePlayerMode) gBee2Movement.y = 1.0f;
    }

    // player 1 controls
    gBee1Movement.y = 0.0f;
    if (IsKeyDown(KEY_W)) gBee1Movement.y = -1.0f;
    if (IsKeyDown(KEY_S)) gBee1Movement.y =  1.0f;

    // player 2 controls
    if (!gOnePlayerMode)
    {
        gBee2Movement.y = 0.0f;
        if (IsKeyDown(KEY_UP)) gBee2Movement.y = -1.0f;
        if (IsKeyDown(KEY_DOWN)) gBee2Movement.y = 1.0f;
    }
}


void update()
{
    // delta time
    float ticks = (float) GetTime();
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks = ticks;

    if (gGameOver) return;

    // player 2 movement in one-player mode (up/down)
    if (gOnePlayerMode)
    {
        if (gBee2Movement.y == 0.0f) gBee2Movement.y = 1.0f;

        float nextYPos = gBee2Position.y + BEE_SPEED * deltaTime * gBee2Movement.y;
        float halfHeight = gBee2Scale.y / 2.0f;

        if (nextYPos - halfHeight < 0.0f) gBee2Movement.y = 1.0f;
        if (nextYPos + halfHeight > SCREEN_HEIGHT) gBee2Movement.y = -1.0f;
    }

    // change positions of bees based on user-input
    gBee1Position.y += BEE_SPEED * deltaTime * gBee1Movement.y;
    gBee2Position.y += BEE_SPEED * deltaTime * gBee2Movement.y;

    // ensure players are within the boundaries of the game 
    boundaryCheck(&gBee1Position, &gBee1Scale);
    boundaryCheck(&gBee2Position, &gBee2Scale);

    // change positions of flowers if active
    for (int i = 0; i < 3; i++)
    {
        if (!gFlowerActive[i]) continue;

        gFlowerPositions[i].x += FLOWER_SPEED * deltaTime * gFlowerMovements[i].x;
        gFlowerPositions[i].y += FLOWER_SPEED * deltaTime * gFlowerMovements[i].y;

        float halfFlowerHeight = gFlowerScale.y / 2.0f;
        if (gFlowerPositions[i].y + halfFlowerHeight > SCREEN_HEIGHT)
        {
            gFlowerPositions[i].y = SCREEN_HEIGHT - halfFlowerHeight;
            gFlowerMovements[i].y *= -1.0f;
        }

        if (gFlowerPositions[i].y - halfFlowerHeight < 0.0f)
        {
            gFlowerPositions[i].y = halfFlowerHeight;
            gFlowerMovements[i].y *= -1.0f;
        }

        // collision detection and bouncing
        if (isColliding(&gFlowerPositions[i], &gFlowerScale, &gBee1Position, &gBee1Scale))
        {
            gFlowerMovements[i].x *= -1.0f;
            gFlowerPositions[i].x = gBee1Position.x + (gBee1Scale.x / 2.0f) + (gFlowerScale.x / 2.0f);
        }

        if (isColliding(&gFlowerPositions[i], &gFlowerScale, &gBee2Position, &gBee2Scale))
        {
            gFlowerMovements[i].x *= -1.0f;
            gFlowerPositions[i].x = gBee2Position.x - (gBee2Scale.x / 2.0f) - (gFlowerScale.x / 2.0f);
        }

        float halfFlowerWidth = gFlowerScale.x / 2.0f;

       // player 1 update score
        if (gFlowerPositions[i].x - halfFlowerWidth > SCREEN_WIDTH)
        {
            gScoreBee1 += 1;
            resetFlower(i, -1.0f);
        }
       
        // player 2 update score
        if (gFlowerPositions[i].x + halfFlowerWidth < 0.0f)
        {
            gScoreBee2 += 1;
            resetFlower(i, 1.0f);
        }

        // game over check
        if (gScoreBee1 >= WIN_SCORE)
        {
            gGameOver = true;
            gBee1Won = true;
        }
        else if (gScoreBee2 >= WIN_SCORE)
        {
            gGameOver = true;
            gBee1Won = false;
        }
    }
}


void render()
{
    BeginDrawing();

    Rectangle bgSource = {0.0f, 0.0f, (float) gBackgroundTexture.width, (float) gBackgroundTexture.height};
    Rectangle bgDestination = {0.0f, 0.0f, (float) SCREEN_WIDTH + 3.0f, (float) SCREEN_HEIGHT};
    Vector2 bgOrigin = {0.0f, 0.0f};
    DrawTexturePro(gBackgroundTexture, bgSource, bgDestination, bgOrigin, 0.0f, WHITE);

    renderObject(&gBeeTexture, &gBee1Position, &gBee1Scale);
    renderObject(&gBeeTexture, &gBee2Position, &gBee2Scale);

    // render only active flowers
    if (!gGameOver)
    {
        for (int i = 0; i < 3; i++)
        {
            if (!gFlowerActive[i]) continue;
            renderObject(&gFlowerTexture, &gFlowerPositions[i], &gFlowerScale);
        }
    }

    if (gGameOver)
        {
            Vector2 winPos = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
            Vector2 winScale = { 200.0f, 80.0f };

            if (gBee1Won)
                renderObject(&gPlayer1WonTexture, &winPos, &winScale);
            else
                renderObject(&gPlayer2WonTexture, &winPos, &winScale);
        }

    DrawText(TextFormat("Player 1 Score: %d", gScoreBee1), 30, 20, 30, WHITE);
    DrawText(TextFormat("Player 2 Score: %d", gScoreBee2), SCREEN_WIDTH -300, 20, 30, WHITE);
    EndDrawing();
}


void shutdown()
{
    UnloadTexture(gBeeTexture);
    UnloadTexture(gFlowerTexture);
    UnloadTexture(gBackgroundTexture);
    UnloadTexture(gPlayer1WonTexture);
    UnloadTexture(gPlayer2WonTexture);
    CloseWindow();
}


int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();
        render();
    }

    shutdown();
    return 0;
}