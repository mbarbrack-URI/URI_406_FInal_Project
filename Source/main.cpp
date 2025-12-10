//
//  main.cpp
//  Marble Game
//
//  A marble rolling game with physics, collectibles, and procedural levels
//

#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <memory>
#include <sstream>
#include <iomanip>

// OpenGL headers
#include "glPlatform.h"

// Game components
#include "common.h"
#include "Marble.h"
#include "Level.h"
#include "Platform3D.h"
#include "Gem.h"
#include "Physics.h"
#include "TextureManager.h"
#include "OBJLoader.h"
#include "MeshObject3D.h"

using namespace std;
using namespace csc406;

// ============================================================================
// Game State
// ============================================================================

enum class GameState
{
    MENU,
    PLAYING,
    PAUSED,
    LEVEL_COMPLETE,
    GAME_OVER
};

// ============================================================================
// Global Variables
// ============================================================================

// Window settings
int winWidth = 1280;
int winHeight = 720;

// Camera settings
float cameraDistance = 15.0f;
float cameraHeight = 8.0f;
float cameraPitch = -30.0f;
float cameraYaw = 0.0f;
bool cameraFollowMarble = true;

// Game objects
shared_ptr<Marble> marble;
unique_ptr<Level> level;

// Game state
GameState gameState = GameState::MENU;
int currentLevel = 1;
int totalScore = 0;
int lives = 3;

// Timing
float lastTime = 0.0f;
float deltaTime = 0.0f;
const float FIXED_TIMESTEP = 1.0f / 60.0f;
float accumulator = 0.0f;

// Textures
GLuint marbleTexture = 0;
GLuint platformTexture = 0;

// Debug
bool showDebugInfo = false;
bool wireframeMode = false;

// ============================================================================
// Required namespace functions (called by GraphicObject3D)
// ============================================================================

// These functions are declared in GraphicObject3D.h and must be implemented
// in main.cpp because they use local camera variables
void csc406::cameraToWorld()
{
    // For this game, camera follows the marble, so we use identity transform
    // The actual camera positioning is done in renderGame() with gluLookAt
}

void csc406::worldToCamera()
{
    // For this game, we use gluLookAt instead of manual transforms
}

// ============================================================================
// Function Prototypes
// ============================================================================

void initGame();
void initOpenGL();
void setupLighting();
void setupCamera();
void createTextures();
void loadLevel(int levelNum);
void resetMarble();

void displayFunc();
void reshapeFunc(int w, int h);
void keyboardFunc(unsigned char key, int x, int y);
void keyboardUpFunc(unsigned char key, int x, int y);
void specialKeyFunc(int key, int x, int y);
void specialKeyUpFunc(int key, int x, int y);
void mouseFunc(int button, int state, int x, int y);
void timerFunc(int value);

void updateGame(float dt);
void renderGame();
void renderHUD();
void renderMenu();
void renderPauseScreen();
void renderLevelComplete();
void renderGameOver();

void drawText(float x, float y, const string& text, void* font = GLUT_BITMAP_HELVETICA_18);
void drawTextLarge(float x, float y, const string& text);

// ============================================================================
// Initialization
// ============================================================================

void initGame()
{
    // Create marble
    Pose marblePose = {0, 0, 2.0f, 0, 0, 0};
    marble = make_shared<Marble>(marblePose, 0.5f, 32, 64);
    marble->setMoveForce(30.0f);
    marble->setJumpImpulse(6.0f);
    marble->setMaxSpeed(18.0f);
    
    // Set marble material (shiny blue)
    marble->setMaterial(0.2f, 0.3f, 0.6f,
                       0.3f, 0.5f, 0.9f,
                       0.8f, 0.9f, 1.0f,
                       0.05f, 0.1f, 0.2f,
                       0.9f);
    
    // Create level manager
    level = make_unique<Level>();
    
    // Create textures
    createTextures();
    
    // Apply textures
    marble->setTexture(marbleTexture);
    
    // Load first level
    loadLevel(1);
}

void initOpenGL()
{
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);
    glClearColor(0.4f, 0.6f, 0.9f, 1.0f);
    setupLighting();
}

void setupLighting()
{
    glEnable(GL_LIGHTING);
    
    GLfloat light0Position[] = {5.0f, 5.0f, 10.0f, 0.0f};
    GLfloat light0Ambient[] = {0.3f, 0.3f, 0.35f, 1.0f};
    GLfloat light0Diffuse[] = {0.9f, 0.9f, 0.85f, 1.0f};
    GLfloat light0Specular[] = {1.0f, 1.0f, 0.95f, 1.0f};
    
    glLightfv(GL_LIGHT0, GL_POSITION, light0Position);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light0Ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0Specular);
    glEnable(GL_LIGHT0);
    
    GLfloat light1Position[] = {-3.0f, -2.0f, 5.0f, 0.0f};
    GLfloat light1Diffuse[] = {0.3f, 0.35f, 0.4f, 1.0f};
    
    glLightfv(GL_LIGHT1, GL_POSITION, light1Position);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diffuse);
    glEnable(GL_LIGHT1);
    
    GLfloat globalAmbient[] = {0.2f, 0.2f, 0.25f, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
}

void setupCamera()
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspectRatio = (float)winWidth / (float)winHeight;
    gluPerspective(60.0f, aspectRatio, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

void createTextures()
{
    marbleTexture = TextureManager::createMarbleTexture(256);
    platformTexture = TextureManager::createCheckerTexture(256, 32, 180, 180, 190, 140, 140, 150);
}

void loadLevel(int levelNum)
{
    currentLevel = levelNum;
    level->generate(levelNum);
    level->setPlatformTexture(platformTexture);
    resetMarble();
    gameState = GameState::PLAYING;
}

void resetMarble()
{
    if (level && marble)
        marble->reset(level->getSpawnPoint());
}

// ============================================================================
// Game Loop
// ============================================================================

void updateGame(float dt)
{
    if (gameState != GameState::PLAYING) return;
    
    marble->updatePhysics(dt);
    level->update(dt);
    level->checkCollisions(*marble);
    
    int points = level->checkGemCollection(*marble);
    if (points > 0) totalScore += points;
    
    if (level->checkPortal(*marble))
        gameState = GameState::LEVEL_COMPLETE;
    
    if (level->checkFall(*marble))
    {
        lives--;
        if (lives <= 0)
            gameState = GameState::GAME_OVER;
        else
            resetMarble();
    }
}

void renderGame()
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    Point3D marblePos = marble->getPosition();
    float camAngle = cameraYaw * DEG_TO_RAD;
    float camX = marblePos.sXYZ.X - sinf(camAngle) * cameraDistance;
    float camY = marblePos.sXYZ.Y - cosf(camAngle) * cameraDistance;
    float camZ = marblePos.sXYZ.Z + cameraHeight;
    
    gluLookAt(camX, camY, camZ,
              marblePos.sXYZ.X, marblePos.sXYZ.Y, marblePos.sXYZ.Z,
              0, 0, 1);
    
    level->draw();
    marble->draw();
}

void renderHUD()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winWidth, 0, winHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    glColor3f(1, 1, 1);
    stringstream ss;
    
    ss << "Level: " << currentLevel;
    drawText(20, winHeight - 30, ss.str());
    
    ss.str(""); ss << "Score: " << totalScore;
    drawText(20, winHeight - 50, ss.str());
    
    ss.str(""); ss << "Gems: " << level->getCollectedGems() << "/" << level->getTotalGems();
    drawText(20, winHeight - 70, ss.str());
    
    ss.str(""); ss << "Lives: " << lives;
    drawText(150, winHeight - 30, ss.str());
    
    if (showDebugInfo)
    {
        Point3D pos = marble->getPosition();
        Vector3D vel = marble->getVelocity();
        ss.str(""); ss << fixed << setprecision(1);
        ss << "Pos: " << pos.sXYZ.X << ", " << pos.sXYZ.Y << ", " << pos.sXYZ.Z;
        drawText(20, 50, ss.str());
        ss.str(""); ss << "Vel: " << vel.sXYZ.X << ", " << vel.sXYZ.Y << ", " << vel.sXYZ.Z;
        drawText(20, 30, ss.str());
    }
    
    glColor3f(0.7f, 0.7f, 0.7f);
    drawText(winWidth - 200, 20, "WASD: Move | Space: Jump");
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void renderMenu()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winWidth, 0, winHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    glColor3f(0.2f, 0.3f, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winWidth, 0);
    glVertex2f(winWidth, winHeight); glVertex2f(0, winHeight);
    glEnd();
    
    glColor3f(1, 1, 1);
    drawTextLarge(winWidth/2 - 100, winHeight - 150, "MARBLE GAME");
    
    glColor3f(0.8f, 0.8f, 0.8f);
    drawText(winWidth/2 - 80, winHeight/2, "Press ENTER to Start");
    drawText(winWidth/2 - 100, 150, "Controls: WASD - Move, Space - Jump, P - Pause");
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void renderPauseScreen()
{
    renderGame();
    renderHUD();
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winWidth, 0, winHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winWidth, 0);
    glVertex2f(winWidth, winHeight); glVertex2f(0, winHeight);
    glEnd();
    glDisable(GL_BLEND);
    
    glColor3f(1, 1, 1);
    drawTextLarge(winWidth/2 - 50, winHeight/2 + 20, "PAUSED");
    drawText(winWidth/2 - 80, winHeight/2 - 30, "Press P to Resume");
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void renderLevelComplete()
{
    renderGame();
    
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winWidth, 0, winHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0, 0.2f, 0, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winWidth, 0);
    glVertex2f(winWidth, winHeight); glVertex2f(0, winHeight);
    glEnd();
    glDisable(GL_BLEND);
    
    glColor3f(1, 1, 0);
    drawTextLarge(winWidth/2 - 100, winHeight/2 + 40, "LEVEL COMPLETE!");
    
    stringstream ss;
    ss << "Score: " << totalScore;
    glColor3f(1, 1, 1);
    drawText(winWidth/2 - 50, winHeight/2, ss.str());
    drawText(winWidth/2 - 100, winHeight/2 - 80, "Press ENTER for Next Level");
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void renderGameOver()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winWidth, 0, winHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    
    glColor3f(0.3f, 0, 0);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winWidth, 0);
    glVertex2f(winWidth, winHeight); glVertex2f(0, winHeight);
    glEnd();
    
    glColor3f(1, 0, 0);
    drawTextLarge(winWidth/2 - 80, winHeight/2 + 40, "GAME OVER");
    
    stringstream ss;
    ss << "Final Score: " << totalScore;
    glColor3f(1, 1, 1);
    drawText(winWidth/2 - 60, winHeight/2, ss.str());
    drawText(winWidth/2 - 80, winHeight/2 - 50, "Press ENTER to Restart");
    
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

void drawText(float x, float y, const string& text, void* font)
{
    glRasterPos2f(x, y);
    for (char c : text)
        glutBitmapCharacter(font, c);
}

void drawTextLarge(float x, float y, const string& text)
{
    drawText(x, y, text, GLUT_BITMAP_TIMES_ROMAN_24);
}

// ============================================================================
// GLUT Callbacks
// ============================================================================

void displayFunc()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    setupCamera();
    
    switch (gameState)
    {
        case GameState::MENU: renderMenu(); break;
        case GameState::PLAYING: renderGame(); renderHUD(); break;
        case GameState::PAUSED: renderPauseScreen(); break;
        case GameState::LEVEL_COMPLETE: renderLevelComplete(); break;
        case GameState::GAME_OVER: renderGameOver(); break;
    }
    
    glutSwapBuffers();
}

void reshapeFunc(int w, int h)
{
    if (h == 0) h = 1;
    winWidth = w;
    winHeight = h;
    glViewport(0, 0, w, h);
    setupCamera();
    glutPostRedisplay();
}

void keyboardFunc(unsigned char key, int x, int y)
{
    switch (key)
    {
        case 27:  // ESC
            if (gameState == GameState::PLAYING) gameState = GameState::PAUSED;
            else if (gameState == GameState::PAUSED) gameState = GameState::PLAYING;
            else if (gameState == GameState::MENU) exit(0);
            break;
            
        case 13:  // ENTER
            if (gameState == GameState::MENU) { loadLevel(1); lives = 3; totalScore = 0; }
            else if (gameState == GameState::LEVEL_COMPLETE) loadLevel(currentLevel + 1);
            else if (gameState == GameState::GAME_OVER) { loadLevel(1); lives = 3; totalScore = 0; }
            break;
            
        case 'p': case 'P':
            if (gameState == GameState::PLAYING) gameState = GameState::PAUSED;
            else if (gameState == GameState::PAUSED) gameState = GameState::PLAYING;
            break;
            
        case 'w': case 'W': if (gameState == GameState::PLAYING) marble->setInputForward(true); break;
        case 's': case 'S': if (gameState == GameState::PLAYING) marble->setInputBackward(true); break;
        case 'a': case 'A': if (gameState == GameState::PLAYING) marble->setInputLeft(true); break;
        case 'd': case 'D': if (gameState == GameState::PLAYING) marble->setInputRight(true); break;
        case ' ': if (gameState == GameState::PLAYING) marble->jump(); break;
        case 'r': case 'R': if (gameState == GameState::PLAYING) resetMarble(); break;
        case 'g': case 'G': showDebugInfo = !showDebugInfo; break;
        case 'v': case 'V':
            wireframeMode = !wireframeMode;
            glPolygonMode(GL_FRONT_AND_BACK, wireframeMode ? GL_LINE : GL_FILL);
            break;
        case 'q': case 'Q': cameraYaw -= 5.0f; break;
        case 'e': case 'E': cameraYaw += 5.0f; break;
    }
    glutPostRedisplay();
}

void keyboardUpFunc(unsigned char key, int x, int y)
{
    switch (key)
    {
        case 'w': case 'W': marble->setInputForward(false); break;
        case 's': case 'S': marble->setInputBackward(false); break;
        case 'a': case 'A': marble->setInputLeft(false); break;
        case 'd': case 'D': marble->setInputRight(false); break;
    }
}

void specialKeyFunc(int key, int x, int y)
{
    if (gameState != GameState::PLAYING) return;
    switch (key)
    {
        case GLUT_KEY_UP: marble->setInputForward(true); break;
        case GLUT_KEY_DOWN: marble->setInputBackward(true); break;
        case GLUT_KEY_LEFT: marble->setInputLeft(true); break;
        case GLUT_KEY_RIGHT: marble->setInputRight(true); break;
    }
    glutPostRedisplay();
}

void specialKeyUpFunc(int key, int x, int y)
{
    switch (key)
    {
        case GLUT_KEY_UP: marble->setInputForward(false); break;
        case GLUT_KEY_DOWN: marble->setInputBackward(false); break;
        case GLUT_KEY_LEFT: marble->setInputLeft(false); break;
        case GLUT_KEY_RIGHT: marble->setInputRight(false); break;
    }
}

void mouseFunc(int button, int state, int x, int y) { }

void timerFunc(int value)
{
    glutTimerFunc(16, timerFunc, 0);
    
    float currentTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    deltaTime = currentTime - lastTime;
    lastTime = currentTime;
    if (deltaTime > 0.1f) deltaTime = 0.1f;
    
    accumulator += deltaTime;
    while (accumulator >= FIXED_TIMESTEP)
    {
        updateGame(FIXED_TIMESTEP);
        accumulator -= FIXED_TIMESTEP;
    }
    
    glutPostRedisplay();
}

// ============================================================================
// Main
// ============================================================================

int main(int argc, char** argv)
{
    cout << "==================================" << endl;
    cout << "       MARBLE GAME" << endl;
    cout << "==================================" << endl;
    cout << "Controls:" << endl;
    cout << "  WASD / Arrows - Move" << endl;
    cout << "  Space - Jump" << endl;
    cout << "  Q/E - Rotate camera" << endl;
    cout << "  P - Pause, R - Reset, G - Debug" << endl;
    cout << "  V - Wireframe, ESC - Quit" << endl;
    cout << endl;
    
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(winWidth, winHeight);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("Marble Game");
    
    glutDisplayFunc(displayFunc);
    glutReshapeFunc(reshapeFunc);
    glutKeyboardFunc(keyboardFunc);
    glutKeyboardUpFunc(keyboardUpFunc);
    glutSpecialFunc(specialKeyFunc);
    glutSpecialUpFunc(specialKeyUpFunc);
    glutMouseFunc(mouseFunc);
    glutTimerFunc(16, timerFunc, 0);
    
    initOpenGL();
    initGame();
    
    cout << "Starting game..." << endl;
    glutMainLoop();
    
    TextureManager::cleanup();
    return 0;
}
