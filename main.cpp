#include <SDL.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>

const int SCREEN_WIDTH = 1500;
const int SCREEN_HEIGHT = 1000;
const int FOREST_WIDTH = 5000;
const int FOREST_HEIGHT = 5000;
const int TREE_COUNT = 200;
const int PEOPLE_COUNT = 50;

// Global color for the player (modifiable)
SDL_Color PLAYER_COLOR = {173, 216, 230, 255}; // Light Blue

float playerStamina = 100.0f;       // max stamina
const float maxStamina = 100.0f;
const float staminaDepletionRate = 30.0f; // stamina points depleted per second while running
const float staminaRecoveryRate = 10.0f;  // stamina points recovered per second while resting

const float maxHealth = 100.0f;
float playerHealth = maxHealth;
const float enemyDamage = 10.0f;  // Damage per collision

const int ENEMY_SIZE = 10;
const int ENEMY_COUNT = 200;
const float ENEMY_SPEED = 2.0f;

struct Tree {
    int x, y;
    int height;
    int width;
};

struct Person {
    float x, y;
    float vx, vy;
    int size;
    int animFrame = 0; // For animation
};

std::vector<Person> enemies;


// SDL Init
bool init(SDL_Window*& window, SDL_Renderer*& renderer) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << "\n";
        return false;
    }

    window = SDL_CreateWindow("Forest with People and Player",
                              SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                              SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (!window) {
        std::cerr << "Window creation failed! SDL_Error: " << SDL_GetError() << "\n";
        return false;
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    return renderer != nullptr;
}

// Clamp helper
float clamp(float val, float min, float max) {
    return std::max(min, std::min(max, val));
}

// Tree generation
Tree generateTree() {
    Tree tree;
    tree.x = rand() % FOREST_WIDTH;
    tree.y = rand() % FOREST_HEIGHT;
    tree.width = 20 + rand() % 10;
    tree.height = tree.width * 6;
    return tree;
}

// Simple filled triangle drawing
void drawFilledTriangle(SDL_Renderer* renderer, SDL_Point top, SDL_Point left, SDL_Point right) {
    for (int y = left.y; y >= top.y; --y) {
        float t = (float)(y - top.y) / ((left.y - top.y) + 0.00001f);
        int x1 = top.x + (int)((left.x - top.x) * t);
        int x2 = top.x + (int)((right.x - top.x) * t);
        if (x1 > x2) std::swap(x1, x2);
        SDL_RenderDrawLine(renderer, x1, y, x2, y);
    }
}

void drawTree(SDL_Renderer* renderer, const Tree& tree, int camX, int camY) {
    SDL_Point top    = { tree.x - camX, tree.y - camY };
    SDL_Point left   = { tree.x - tree.width / 2 - camX, tree.y + tree.height - camY };
    SDL_Point right  = { tree.x + tree.width / 2 - camX, tree.y + tree.height - camY };

    SDL_SetRenderDrawColor(renderer, 34, 139, 34, 255); // forest green
    drawFilledTriangle(renderer, top, left, right);
}

// Collision detection
bool collidesWithTree(const Person& p, const Tree& t) {
    return !(p.x + p.size < t.x ||
             p.x > t.x + t.width ||
             p.y + p.size < t.y ||
             p.y > t.y + t.height);
}

// Person
Person generatePerson() {
    Person p;
    p.x = rand() % FOREST_WIDTH;
    p.y = rand() % FOREST_HEIGHT;
    p.vx = ((rand() % 3) - 1) * 0.5f;
    p.vy = ((rand() % 3) - 1) * 0.5f;
    p.size = 5;
    return p;
}
void updatePerson(Person& p, const std::vector<Tree>& trees) {
    float oldX = p.x, oldY = p.y;
    p.x += p.vx;
    p.y += p.vy;

    // Bounce off edges
    if (p.x < 0 || p.x > FOREST_WIDTH - p.size) {
        p.x = clamp(p.x, 0.0f, FOREST_WIDTH - p.size);
        p.vx = -p.vx;
    }
    if (p.y < 0 || p.y > FOREST_HEIGHT - p.size) {
        p.y = clamp(p.y, 0.0f, FOREST_HEIGHT - p.size);
        p.vy = -p.vy;
    }

    for (const auto& t : trees) {
        if (collidesWithTree(p, t)) {
            p.x = oldX;
            p.y = oldY;

            float angle = static_cast<float>((rand() % 360) * (M_PI / 180.0f));
            float speed = 1.0f;
            p.vx = speed * std::cos(angle);
            p.vy = speed * std::sin(angle);
            break;
        }
    }

    // 🔁 Increment animation frame counter
    p.animFrame++;
}

void drawPerson(SDL_Renderer* renderer, const Person& p, int camX, int camY, SDL_Color color, bool isPlayer = false) {
    int baseX = static_cast<int>(p.x) - camX;
    int baseY = static_cast<int>(p.y) - camY;

    int bodyWidth = p.size;
    int bodyHeight = static_cast<int>(p.size * 2.2f);
    int headSize = p.size;
    int legWidth = p.size / 3;
    int legHeight = static_cast<int>(p.size * 1.5f);

    if (isPlayer) {
        int leftLegOffsetY = 0;
        int rightLegOffsetY = 0;

        if (p.animFrame > 0) {
            // Swing legs only if animFrame > 0 (player is moving)
            int swingAmount = 5;
            int phase = (p.animFrame / 10) % 2;

            if (phase == 0) {
                leftLegOffsetY = -swingAmount;  // left leg up
                rightLegOffsetY = swingAmount;  // right leg down
            } else {
                leftLegOffsetY = swingAmount;   // left leg down
                rightLegOffsetY = -swingAmount; // right leg up
            }
        }

        SDL_Rect bodyRect = {
                baseX,
                baseY - legHeight - bodyHeight,
                bodyWidth,
                bodyHeight
        };

        SDL_Rect headRect = {
                baseX + bodyWidth / 4,
                baseY - legHeight - bodyHeight - headSize,
                headSize / 2,
                headSize / 2
        };

        SDL_Rect leftLegRect = {
                baseX,
                baseY - legHeight + leftLegOffsetY,
                legWidth,
                legHeight
        };

        SDL_Rect rightLegRect = {
                baseX + bodyWidth - legWidth,
                baseY - legHeight + rightLegOffsetY,
                legWidth,
                legHeight
        };

        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &leftLegRect);
        SDL_RenderFillRect(renderer, &rightLegRect);

        SDL_RenderFillRect(renderer, &bodyRect);

        SDL_SetRenderDrawColor(renderer,
                               std::min(color.r + 80, 255),
                               std::min(color.g + 80, 255),
                               std::min(color.b + 80, 255),
                               color.a);
        SDL_RenderFillRect(renderer, &headRect);

    } else {
        SDL_Rect rect = {
                baseX,
                baseY - p.size,
                p.size,
                p.size
        };
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRect(renderer, &rect);
    }
}


// =============================
//             MAIN
// =============================
int main(int argc, char* argv[]) {
    srand(static_cast<unsigned int>(time(0)));

    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!init(window, renderer)) return 1;

    std::vector<Tree> forest;
    for (int i = 0; i < TREE_COUNT; ++i) forest.push_back(generateTree());

    std::vector<Person> people;
    for (int i = 0; i < PEOPLE_COUNT; ++i) people.push_back(generatePerson());

    std::vector<Person> enemies;
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        Person enemy = generatePerson();
        enemy.size = ENEMY_SIZE;  // Make enemy same size as player
        enemies.push_back(enemy);
    }

    Person player{ FOREST_WIDTH / 2.0f, FOREST_HEIGHT / 2.0f, 0, 0, 10, 0 };

    float playerStamina = 100.0f;
    const float maxStamina = 100.0f;
    const float staminaDepletionRate = 30.0f;
    const float staminaRecoveryRate = 15.0f;
    const float playerSpeed = 4.0f;

    bool quit = false;
    SDL_Event e;

    while (!quit) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = true;
        }

        const Uint8* keys = SDL_GetKeyboardState(NULL);


        player.vx = 0;
        player.vy = 0;
        float speed = playerSpeed;

        bool isRunning = (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]);
        const float deltaTime = 0.016f;

        if (isRunning && (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_DOWN]) && playerStamina > 0.0f) {
            speed *= 2.0f;
            playerStamina -= staminaDepletionRate * deltaTime;
            if (playerStamina < 0.0f) playerStamina = 0.0f;
        } else {
            playerStamina += staminaRecoveryRate * deltaTime;
            if (playerStamina > maxStamina) playerStamina = maxStamina;
        }

        if (playerStamina == 0.0f) speed = playerSpeed;

        if (keys[SDL_SCANCODE_LEFT])  player.vx = -speed;
        if (keys[SDL_SCANCODE_RIGHT]) player.vx =  speed;
        if (keys[SDL_SCANCODE_UP])    player.vy = -speed;
        if (keys[SDL_SCANCODE_DOWN])  player.vy =  speed;
        if (player.vx != 0 && player.vy != 0) {
            player.vx *= 0.7071f;
            player.vy *= 0.7071f;
        }

        if (player.vx != 0 || player.vy != 0) player.animFrame++;
        else player.animFrame = 0;

        float oldX = player.x, oldY = player.y;
        player.x += player.vx;
        player.y += player.vy;
        player.x = clamp(player.x, 0.0f, FOREST_WIDTH - player.size);
        player.y = clamp(player.y, 0.0f, FOREST_HEIGHT - player.size);

        for (const auto& tree : forest) {
            if (collidesWithTree(player, tree)) {
                player.x = oldX;
                player.y = oldY;
                break;
            }
        }

        for (auto& person : people) updatePerson(person, forest);

        int camX = static_cast<int>(player.x + player.size / 2 - SCREEN_WIDTH / 2);
        int camY = static_cast<int>(player.y + player.size / 2 - SCREEN_HEIGHT / 2);
        camX = static_cast<int>(clamp(camX, 0, FOREST_WIDTH - SCREEN_WIDTH));
        camY = static_cast<int>(clamp(camY, 0, FOREST_HEIGHT - SCREEN_HEIGHT));

        // Update enemies
        for (auto& enemy : enemies) {
            int screenX = static_cast<int>(enemy.x) - camX;
            int screenY = static_cast<int>(enemy.y) - camY;

            if (screenX >= 0 && screenX <= SCREEN_WIDTH &&
                screenY >= 0 && screenY <= SCREEN_HEIGHT) {
                // Enemy is visible — chase player
                float dx = player.x - enemy.x;
                float dy = player.y - enemy.y;
                float len = sqrt(dx * dx + dy * dy);
                if (len > 0) {
                    dx /= len;
                    dy /= len;
                    enemy.vx = dx * ENEMY_SPEED;
                    enemy.vy = dy * ENEMY_SPEED;
                }
            } else {
                // Enemy is idle
                enemy.vx = 0;
                enemy.vy = 0;
            }

            if (enemy.vx != 0 || enemy.vy != 0) {
                enemy.animFrame++;
            } else {
                enemy.animFrame = 0;
            }

            enemy.x += enemy.vx;
            enemy.y += enemy.vy;
            enemy.x = clamp(enemy.x, 0.0f, FOREST_WIDTH - enemy.size);
            enemy.y = clamp(enemy.y, 0.0f, FOREST_HEIGHT - enemy.size);

            // 👇 Add this part for enemy touching player
            SDL_Rect playerRect = {
                    static_cast<int>(player.x),
                    static_cast<int>(player.y),
                    player.size,
                    player.size * 2
            };
            SDL_Rect enemyRect = {
                    static_cast<int>(enemy.x),
                    static_cast<int>(enemy.y),
                    enemy.size,
                    enemy.size * 2
            };

            if (SDL_HasIntersection(&playerRect, &enemyRect)) {
                playerHealth -= enemyDamage * deltaTime;
                if (playerHealth < 0.0f) playerHealth = 0.0f;
            }
        }


        // Draw
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        for (const auto& tree : forest)
            drawTree(renderer, tree, camX, camY);
        for (const auto& person : people)
            drawPerson(renderer, person, camX, camY, {255, 200, 200});
        for (const auto& enemy : enemies)
            drawPerson(renderer, enemy, camX, camY, {255, 0, 0}, true);  // ✅ Animate enemy like player
        drawPerson(renderer, player, camX, camY, PLAYER_COLOR, true);

        // Draw stamina bar
        SDL_Rect staminaBarBg = {20, 20, 200, 20};
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderFillRect(renderer, &staminaBarBg);
        int staminaWidth = static_cast<int>((playerStamina / maxStamina) * staminaBarBg.w);
        SDL_Rect staminaBarFg = {20, 20, staminaWidth, 20};
        SDL_SetRenderDrawColor(renderer, 50, 255, 50, 255);
        SDL_RenderFillRect(renderer, &staminaBarFg);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &staminaBarBg);


        // Draw Health Bar

        // Health bar background
        SDL_Rect healthBarBg = {20, 50, 200, 20};
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderFillRect(renderer, &healthBarBg);

        // Health bar foreground (red)
        int healthWidth = static_cast<int>((playerHealth / maxHealth) * healthBarBg.w);
        SDL_Rect healthBarFg = {20, 50, healthWidth, 20};
        SDL_SetRenderDrawColor(renderer, 255, 50, 50, 255);
        SDL_RenderFillRect(renderer, &healthBarFg);

        // Health bar border
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(renderer, &healthBarBg);


        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}