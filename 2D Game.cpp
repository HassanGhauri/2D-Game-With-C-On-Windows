#include <iostream>
#include <vector>
#include <GL/glut.h>
#include <GL/gl.h>
#include <GL/glu.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <string>
#include <ctime>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

const int screenWidth = 900;
const int screenHeight = 700;

const int planeWidth = 80;
const int planeHeight = 80;

const float planeSpeed = 5.0f;
const float bulletSpeed = 8.0f;

const int enemyWidth = 40;
const int enemyHeight = 40;

bool gameOver = false;

// -------------------- DATA STRUCTURES --------------------

struct Bullet {
    float x, y;
    bool isActive;
};

struct Enemy {
    float x, y;
    bool isActive;
};

std::vector<Bullet> bullets;
std::vector<Enemy> enemies;

// -------------------- GAME STATE --------------------

float planeX = (screenWidth - planeWidth) / 2.0f;
float planeY = 50.0f;

bool isMovingLeft = false;
bool isMovingRight = false;

int score = 0;

// -------------------- TEXTURES --------------------

GLuint planeTexture;
GLuint enemyTexture;
GLuint backgroundTexture;

// -------------------- AUDIO (GLOBAL FIX) --------------------

sf::Music backgroundMusic;

// -------------------- TEXTURE LOADER --------------------

GLuint loadTexture(const char* filename)
{
    int width, height, channels;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(filename, &width, &height, &channels, 4);
    // 👆 FORCE 4 CHANNELS (VERY IMPORTANT)

    if (!data)
    {
        std::cerr << "Failed to load texture: " << filename << std::endl;
        exit(1);
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,          // internal format MUST be RGBA
        width,
        height,
        0,
        GL_RGBA,          // input format also RGBA
        GL_UNSIGNED_BYTE,
        data
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    stbi_image_free(data);

    return textureID;
}

// -------------------- LOAD TEXTURES --------------------

void loadTextures()
{
    planeTexture = loadTexture("spaceship.png");
    enemyTexture = loadTexture("enemy_spaceship.png");
    backgroundTexture = loadTexture("spacebackground.jpg");
}

// -------------------- DRAW BULLET --------------------

void drawBullet(float x, float y, float width, float height)
{
    glColor3f(1, 1, 1);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBegin(GL_QUADS);
    glVertex2f(x - width / 2, y - height / 2);
    glVertex2f(x + width / 2, y - height / 2);
    glVertex2f(x + width / 2, y + height / 2);
    glVertex2f(x - width / 2, y + height / 2);
    glEnd();
}

// -------------------- BACKGROUND --------------------

void drawBackground()
{
    glEnable(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, backgroundTexture);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 0); glVertex2f(screenWidth, 0);
    glTexCoord2f(1, 1); glVertex2f(screenWidth, screenHeight);
    glTexCoord2f(0, 1); glVertex2f(0, screenHeight);
    glEnd();
}

// -------------------- ENEMY --------------------

void drawEnemy(float x, float y)
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, enemyTexture);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(x - enemyWidth / 2, y - enemyHeight / 2);
    glTexCoord2f(1, 0); glVertex2f(x + enemyWidth / 2, y - enemyHeight / 2);
    glTexCoord2f(1, 1); glVertex2f(x + enemyWidth / 2, y + enemyHeight / 2);
    glTexCoord2f(0, 1); glVertex2f(x - enemyWidth / 2, y + enemyHeight / 2);
    glEnd();
}

// -------------------- PLAYER --------------------

void drawCharacter()
{
    drawBackground();

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, planeTexture);

    glPushMatrix();
    glTranslatef(planeX, planeY, 0);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(-planeWidth / 2, -planeHeight / 2);
    glTexCoord2f(1, 0); glVertex2f(planeWidth / 2, -planeHeight / 2);
    glTexCoord2f(1, 1); glVertex2f(planeWidth / 2, planeHeight / 2);
    glTexCoord2f(0, 1); glVertex2f(-planeWidth / 2, planeHeight / 2);
    glEnd();

    glPopMatrix();

    for (auto &b : bullets)
        if (b.isActive)
            drawBullet(b.x, b.y, 5, 10);

    for (auto &e : enemies)
        if (e.isActive)
            drawEnemy(e.x, e.y);
}

// -------------------- SCORE --------------------

void drawScore()
{
    glColor3f(1, 1, 1);

    glRasterPos2f(10, screenHeight - 30);

    glDisable(GL_TEXTURE_2D);

    std::string text = "Score: " + std::to_string(score);

    for (char c : text)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glEnable(GL_TEXTURE_2D);
}

// -------------------- GAME OVER --------------------

void drawGameOverScreen()
{
    glColor3f(1, 1, 1);

    glDisable(GL_TEXTURE_2D);

    glRasterPos2f(350, 350);
    std::string msg = "GAME OVER";
    for (char c : msg)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glRasterPos2f(320, 320);
    std::string scoreText = "Final Score: " + std::to_string(score);
    for (char c : scoreText)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glRasterPos2f(300, 290);
    std::string restart = "Press R to Restart";
    for (char c : restart)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);

    glEnable(GL_TEXTURE_2D);
}

// -------------------- UPDATE --------------------

void update(int)
{
    if (!gameOver)
    {
        if (isMovingLeft) planeX -= planeSpeed;
        if (isMovingRight) planeX += planeSpeed;

        if (planeX < planeWidth / 2) planeX = planeWidth / 2;
        if (planeX > screenWidth - planeWidth / 2)
            planeX = screenWidth - planeWidth / 2;

        for (auto &b : bullets)
            if (b.isActive)
                b.y += bulletSpeed;

        for (auto &e : enemies)
        {
            if (e.isActive)
            {
                e.y -= 2.0f;

                for (auto &b : bullets)
                {
                    if (b.isActive &&
                        b.x >= e.x - enemyWidth / 2 &&
                        b.x <= e.x + enemyWidth / 2 &&
                        b.y >= e.y - enemyHeight / 2 &&
                        b.y <= e.y + enemyHeight / 2)
                    {
                        b.isActive = false;
                        e.isActive = false;
                        score++;
                    }
                }

                if (e.y < 0)
                    gameOver = true;
            }
        }

        if (rand() % 100 < 2)
        {
            enemies.push_back({(float)(rand() % screenWidth), (float)screenHeight, true});
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// -------------------- DISPLAY --------------------

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    if (gameOver)
        drawGameOverScreen();
    else
        drawCharacter();

    drawScore();

    glutSwapBuffers();
}

// -------------------- INPUT --------------------

void specialKeys(int key, int, int)
{
    if (key == GLUT_KEY_LEFT) isMovingLeft = true;
    if (key == GLUT_KEY_RIGHT) isMovingRight = true;
}

void specialKeysUp(int key, int, int)
{
    if (key == GLUT_KEY_LEFT) isMovingLeft = false;
    if (key == GLUT_KEY_RIGHT) isMovingRight = false;
}

void keyboard(unsigned char key, int, int)
{
    if (key == 27) exit(0);

    if (key == ' ')
        bullets.push_back({planeX, planeY + planeHeight / 2, true});

    if ((key == 'r' || key == 'R') && gameOver)
    {
        gameOver = false;
        bullets.clear();
        enemies.clear();
        score = 0;
        planeX = screenWidth / 2;
    }
}

// -------------------- INIT --------------------

void init()
{
    glEnable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, screenWidth, 0, screenHeight);
    glMatrixMode(GL_MODELVIEW);

    loadTextures();

    srand(time(0));
}

// -------------------- MAIN --------------------

int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(screenWidth, screenHeight);
    glutCreateWindow("Space Wars");

    glutDisplayFunc(display);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutKeyboardFunc(keyboard);

    init();
    glutTimerFunc(0, update, 0);

    if (!backgroundMusic.openFromFile("background_music.wav"))
        return -1;

    backgroundMusic.setLooping(true);
    backgroundMusic.play();

    glutMainLoop();
}