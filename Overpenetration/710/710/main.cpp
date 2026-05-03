#include <iostream>
#include <vector>
#include <cmath>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>   // ← 新增：文字渲染
#include <fmod.hpp>   // ← FMOD 头文件

// ==================== FMOD 系统 ====================
FMOD::System* fmodSystem = nullptr;
FMOD::Sound* soundFire = nullptr;
FMOD::Sound* soundHit = nullptr;
FMOD::Sound* soundDeath = nullptr;
FMOD::Sound* soundWin = nullptr;
FMOD::Sound* soundLose = nullptr;
FMOD::Channel* channel = nullptr;

void InitFMOD() {
    FMOD::System_Create(&fmodSystem);
    fmodSystem->init(32, FMOD_INIT_NORMAL, nullptr);

    // 加载音效（请把下面路径改成你实际的音效文件路径）
    fmodSystem->createSound("C:\\Users\\Yuechen\\Desktop\\sounds\\fire.wav", FMOD_DEFAULT, nullptr, &soundFire);
    fmodSystem->createSound("C:\\Users\\Yuechen\\Desktop\\sounds\\hit.wav", FMOD_DEFAULT, nullptr, &soundHit);
    fmodSystem->createSound("C:\\Users\\Yuechen\\Desktop\\sounds\\death.wav", FMOD_DEFAULT, nullptr, &soundDeath);
    fmodSystem->createSound("C:\\Users\\Yuechen\\Desktop\\sounds\\win.wav", FMOD_DEFAULT, nullptr, &soundWin);
    fmodSystem->createSound("C:\\Users\\Yuechen\\Desktop\\sounds\\lose.wav", FMOD_DEFAULT, nullptr, &soundLose);
}

void PlaySound(FMOD::Sound* sound) {
    if (sound && fmodSystem) {
        fmodSystem->playSound(sound, nullptr, false, &channel);
    }
}

void UpdateFMOD() {
    if (fmodSystem) fmodSystem->update();
}

void CleanupFMOD() {
    if (soundFire) soundFire->release();
    if (soundHit) soundHit->release();
    if (soundDeath) soundDeath->release();
    if (soundWin) soundWin->release();
    if (soundLose) soundLose->release();
    if (fmodSystem) fmodSystem->close();
}

// ==================== 其余代码保持不变（从 Particle 开始） ====================
struct Particle { ... };  // 省略，保持你当前代码不变

// ... 所有其他类和函数保持不变 ...

// 在 ProcessInput() 中射击时添加：
// PlaySound(soundFire);

// 在子弹击中时添加：
// PlaySound(soundHit);

// 在敌人死亡时添加：
// PlaySound(soundDeath);

// 在 Win/Lose 时添加：
// if (gameWin) PlaySound(soundWin); else PlaySound(soundLose);

// 在 main() 循环中添加：
// UpdateFMOD();

// 在 CleanUp() 中添加：
// CleanupFMOD();
// ==================== 全局字体指针 ====================
TTF_Font* g_Font = nullptr;

// ==================== Particle 类 ====================
struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float size;
    int type;
};

std::vector<Particle> particles;

void AddParticle(float x, float y, float vx, float vy, float life, float size, int type) {
    particles.push_back({ x, y, vx, vy, life, size, type });
}

void UpdateParticles() {
    for (auto it = particles.begin(); it != particles.end(); ) {
        it->x += it->vx;
        it->y += it->vy;
        it->life -= 0.02f;
        it->vx *= 0.98f;
        it->vy *= 0.98f;
        if (it->life <= 0) it = particles.erase(it);
        else ++it;
    }
}

void RenderParticles(SDL_Renderer* renderer) {
    for (auto& p : particles) {
        int alpha = (int)(p.life * 255);
        if (alpha < 0) alpha = 0;
        if (p.type == 0) SDL_SetRenderDrawColor(renderer, 255, 180, 50, alpha);
        else if (p.type == 1) SDL_SetRenderDrawColor(renderer, 255, 255, 200, alpha);
        else SDL_SetRenderDrawColor(renderer, 200, 30, 30, alpha);
        SDL_Rect r = { (int)p.x - (int)p.size / 2, (int)p.y - (int)p.size / 2, (int)p.size, (int)p.size };
        SDL_RenderFillRect(renderer, &r);
    }
}

// ==================== Weapon 类 ====================
class Weapon {
public:
    std::string name;
    int damage;
    int fireRate;
    float spread;
    bool hasTrueDamage;

    Weapon(std::string n, int d, int fr, float sp, bool td) {
        name = n;
        damage = d;
        fireRate = fr;
        spread = sp;
        hasTrueDamage = td;
    }
};

std::vector<Weapon> weapons = {
    {"Pistol", 20, 250, 0.08f, false},
    {"SMG", 12, 80, 0.15f, false},
    {"Rifle", 35, 180, 0.03f, true}
};

int currentWeapon = 0;

// ==================== Player 类 ====================
class Player {
public:
    float x, y;
    float angle;
    float health;
    float speed;
    float hardPlateDurability;
    float softArmorDurability;
    float softArmorReduction;

    Player() {
        x = 640.0f;
        y = 360.0f;
        angle = 0.0f;
        health = 100.0f;
        speed = 6.0f;
        hardPlateDurability = 100.0f;
        softArmorDurability = 100.0f;
        softArmorReduction = 0.9f;
    }

    void Update(SDL_GameController* controller);
    void TakeDamage(float damage, bool isTrueDamage);
    void Render(SDL_Renderer* renderer);
};

void Player::Update(SDL_GameController* controller) {
    if (!controller) return;
    Sint16 lx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);
    Sint16 ly = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);
    x += (lx / 32767.0f) * speed;
    y += (ly / 32767.0f) * speed;

    Sint16 rx = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX);
    Sint16 ry = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY);
    if (abs(rx) > 8000 || abs(ry) > 8000) {
        angle = atan2(ry, rx) * 180.0f / 3.14159f;
    }
}

void Player::TakeDamage(float damage, bool isTrueDamage) {
    if (isTrueDamage) {
        health -= damage;
        return;
    }
    if (hardPlateDurability > 0) {
        float absorbed = damage * 0.9f;
        hardPlateDurability -= absorbed * 0.2f;
        health -= damage * 0.1f;
        return;
    }
    if (softArmorDurability > 0) {
        float finalDamage = damage * (1.0f - softArmorReduction);
        health -= finalDamage;
        softArmorDurability -= damage * 0.1f;
        softArmorReduction = std::max(0.5f, softArmorReduction - 0.05f);
    }
    else {
        health -= damage;
    }
}

void Player::Render(SDL_Renderer* renderer) {
    SDL_Rect rect = { (int)x - 15, (int)y - 15, 30, 30 };
    SDL_SetRenderDrawColor(renderer, 255, 80, 80, 255);
    SDL_RenderFillRect(renderer, &rect);

    float rad = angle * 3.14159f / 180.0f;
    float ex = x + cos(rad) * 45;
    float ey = y + sin(rad) * 45;
    SDL_SetRenderDrawColor(renderer, 255, 255, 100, 255);
    SDL_RenderDrawLine(renderer, (int)x, (int)y, (int)ex, (int)ey);
}

// ==================== Enemy 类 ====================
class Enemy {
public:
    float x, y;
    float health;
    bool active;

    Enemy(float startX, float startY) {
        x = startX;
        y = startY;
        health = 50.0f;
        active = true;
    }

    void Update(float playerX, float playerY) {
        if (!active) return;
        float dx = playerX - x;
        float dy = playerY - y;
        float dist = sqrt(dx * dx + dy * dy);
        if (dist > 5.0f) {
            x += (dx / dist) * 2.5f;
            y += (dy / dist) * 2.5f;
        }
    }

    void Render(SDL_Renderer* renderer) {
        if (!active) return;
        SDL_Rect rect = { (int)x - 12, (int)y - 12, 24, 24 };
        SDL_SetRenderDrawColor(renderer, 100, 200, 255, 255);
        SDL_RenderFillRect(renderer, &rect);
    }

    bool CheckCollision(float px, float py) {
        float dx = px - x;
        float dy = py - y;
        return (dx * dx + dy * dy < 900);
    }
};

// ==================== Bullet 类 ====================
class Bullet {
public:
    float x, y;
    float vx, vy;
    bool active;
    int damage;
    bool hasTrueDamage;

    Bullet(float startX, float startY, float velX, float velY, int dmg, bool td) {
        x = startX;
        y = startY;
        vx = velX;
        vy = velY;
        active = true;
        damage = dmg;
        hasTrueDamage = td;
    }

    void Update() {
        if (!active) return;
        x += vx;
        y += vy;
        if (x < 0 || x > 1280 || y < 0 || y > 720) active = false;
    }

    void Render(SDL_Renderer* renderer) {
        if (!active) return;
        SDL_Rect rect = { (int)x - 4, (int)y - 4, 8, 8 };
        SDL_SetRenderDrawColor(renderer, 255, 220, 0, 255);
        SDL_RenderFillRect(renderer, &rect);
    }
};

// ==================== 全局变量 ====================
SDL_Window* g_Window = nullptr;
SDL_Renderer* g_Renderer = nullptr;
SDL_GameController* g_Controller = nullptr;
bool isGameRunning = true;
bool gameOver = false;
bool gameWin = false;

Player player;
std::vector<Enemy> enemies;
std::vector<Bullet> bullets;

// ==================== 初始化游戏 ====================
void InitGame() {
    player = Player();
    enemies.clear();
    bullets.clear();
    particles.clear();
    currentWeapon = 0;

    for (int i = 0; i < 5; ++i) {
        enemies.emplace_back(300.0f + i * 120, 180.0f + (i % 3) * 80);
    }
    gameOver = false;
    gameWin = false;
}

// ==================== 初始化 ====================
bool Initialize() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) {
        std::cout << "SDL 初始化失败! " << SDL_GetError() << std::endl;
        return false;
    }

    g_Window = SDL_CreateWindow("Project Overpenetration",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_FULLSCREEN_DESKTOP);

    g_Renderer = SDL_CreateRenderer(g_Window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    // 初始化 TTF
    if (TTF_Init() == -1) {
        std::cout << "TTF 初始化失败! " << TTF_GetError() << std::endl;
        return false;
    }

    g_Font = TTF_OpenFont("C:\\Windows\\Fonts\\arial.ttf", 24);  // ← 改成你电脑上存在的字体路径
    if (!g_Font) {
        std::cout << "字体加载失败! " << TTF_GetError() << std::endl;
    }

    InitGame();
    std::cout << "[System] 初始化完成！" << std::endl;
    return true;
}

// ==================== 处理输入 ====================
void ProcessInput() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) isGameRunning = false;
        if (e.type == SDL_CONTROLLERBUTTONDOWN) {
            if (e.cbutton.button == SDL_CONTROLLER_BUTTON_START) {
                isGameRunning = false;
            }
            if ((gameOver || gameWin) && e.cbutton.button == SDL_CONTROLLER_BUTTON_A) {
                InitGame();
            }
            if (e.cbutton.button == SDL_CONTROLLER_BUTTON_X) {
                currentWeapon = (currentWeapon + 1) % weapons.size();
            }
        }
    }

    if (!gameOver && !gameWin) {
        player.Update(g_Controller);

        if (g_Controller && SDL_GameControllerGetAxis(g_Controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 10000) {
            static Uint32 lastShot = 0;
            Uint32 now = SDL_GetTicks();
            if (now - lastShot > weapons[currentWeapon].fireRate) {
                float rad = player.angle * 3.14159f / 180.0f;
                bullets.emplace_back(player.x, player.y,
                    cos(rad) * 18.0f, sin(rad) * 18.0f,
                    weapons[currentWeapon].damage, weapons[currentWeapon].hasTrueDamage);

                for (int i = 0; i < 8; i++) {
                    float s = (rand() % 60 - 30) * 0.02f;
                    AddParticle(player.x, player.y, cos(rad + s) * 8, sin(rad + s) * 8, 0.6f, 6, 0);
                }
                lastShot = now;
            }
        }
    }
}

// ==================== 更新 ====================
void Update() {
    if (gameOver || gameWin) return;

    for (auto& b : bullets) b.Update();
    UpdateParticles();

    for (auto& e : enemies) {
        e.Update(player.x, player.y);
    }

    for (auto& b : bullets) {
        if (!b.active) continue;
        for (auto& e : enemies) {
            if (!e.active) continue;
            float dx = b.x - e.x;
            float dy = b.y - e.y;
            if (dx * dx + dy * dy < 400) {
                e.health -= b.damage;
                b.active = false;

                for (int i = 0; i < 12; i++) {
                    float s = (rand() % 360) * 0.01745f;
                    AddParticle(e.x, e.y, cos(s) * 4, sin(s) * 4, 0.8f, 4, 1);
                }
                for (int i = 0; i < 6; i++) {
                    float s = (rand() % 360) * 0.01745f;
                    AddParticle(e.x, e.y, cos(s) * 2.5f, sin(s) * 2.5f, 1.2f, 5, 2);
                }

                if (e.health <= 0) {
                    e.active = false;
                    for (int i = 0; i < 25; i++) {
                        float s = (rand() % 360) * 0.01745f;
                        AddParticle(e.x, e.y, cos(s) * 6, sin(s) * 6, 1.0f, 5, 1);
                    }
                }
                break;
            }
        }
    }

    for (auto& e : enemies) {
        if (e.active && e.CheckCollision(player.x, player.y)) {
            player.TakeDamage(15.0f, false);
        }
    }

    if (player.x < 15) player.x = 15;
    if (player.x > 1265) player.x = 1265;
    if (player.y < 15) player.y = 15;
    if (player.y > 705) player.y = 705;

    bool allDead = true;
    for (auto& e : enemies) {
        if (e.active) {
            allDead = false;
            break;
        }
    }

    if (player.health <= 0) {
        gameOver = true;
    }
    else if (allDead) {
        gameWin = true;
    }
}

// ==================== 渲染 ====================
void Render() {
    SDL_SetRenderDrawColor(g_Renderer, 25, 25, 35, 255);
    SDL_RenderClear(g_Renderer);

    if (!gameOver && !gameWin) {
        player.Render(g_Renderer);
        for (auto& e : enemies) e.Render(g_Renderer);
        for (auto& b : bullets) b.Render(g_Renderer);
        RenderParticles(g_Renderer);

        // 玩家血条
        SDL_Rect healthBar = { 20, 20, (int)(player.health * 2), 20 };
        SDL_SetRenderDrawColor(g_Renderer, 0, 255, 0, 255);
        SDL_RenderFillRect(g_Renderer, &healthBar);
        SDL_SetRenderDrawColor(g_Renderer, 255, 255, 255, 255);
        SDL_RenderDrawRect(g_Renderer, &healthBar);

        // 护甲状态
        SDL_Rect plateBar = { 20, 50, (int)(player.hardPlateDurability * 1.5f), 8 };
        SDL_SetRenderDrawColor(g_Renderer, 255, 200, 0, 255);
        SDL_RenderFillRect(g_Renderer, &plateBar);

        SDL_Rect softBar = { 20, 62, (int)(player.softArmorDurability * 1.5f), 8 };
        SDL_SetRenderDrawColor(g_Renderer, 100, 200, 255, 255);
        SDL_RenderFillRect(g_Renderer, &softBar);

        // 武器名称（文字）
        if (g_Font) {
            SDL_Color white = { 255, 255, 255, 255 };
            SDL_Surface* textSurface = TTF_RenderText_Solid(g_Font, weapons[currentWeapon].name.c_str(), white);
            SDL_Texture* textTexture = SDL_CreateTextureFromSurface(g_Renderer, textSurface);
            SDL_Rect textRect = { 25, 82, textSurface->w, textSurface->h };
            SDL_RenderCopy(g_Renderer, textTexture, NULL, &textRect);
            SDL_FreeSurface(textSurface);
            SDL_DestroyTexture(textTexture);
        }

        // 剩余敌人数量
        int alive = 0;
        for (auto& e : enemies) if (e.active) alive++;
        for (int i = 0; i < alive; i++) {
            SDL_Rect dot = { 20 + i * 18, 50, 12, 12 };
            SDL_SetRenderDrawColor(g_Renderer, 100, 200, 255, 255);
            SDL_RenderFillRect(g_Renderer, &dot);
        }
    }
    else {
        if (gameWin) {
            SDL_SetRenderDrawColor(g_Renderer, 0, 100, 0, 255);
            SDL_RenderClear(g_Renderer);
            SDL_Rect winBox = { 350, 250, 580, 120 };
            SDL_SetRenderDrawColor(g_Renderer, 255, 255, 255, 255);
            SDL_RenderFillRect(g_Renderer, &winBox);
        }
        else {
            SDL_SetRenderDrawColor(g_Renderer, 100, 0, 0, 255);
            SDL_RenderClear(g_Renderer);
            SDL_Rect loseBox = { 350, 250, 580, 120 };
            SDL_SetRenderDrawColor(g_Renderer, 255, 255, 255, 255);
            SDL_RenderFillRect(g_Renderer, &loseBox);
        }
        SDL_Rect restartBox = { 420, 420, 440, 50 };
        SDL_SetRenderDrawColor(g_Renderer, 255, 255, 0, 255);
        SDL_RenderFillRect(g_Renderer, &restartBox);
    }

    SDL_RenderPresent(g_Renderer);
}

// ==================== 清理 ====================
void CleanUp() {
    if (g_Controller) SDL_GameControllerClose(g_Controller);
    if (g_Renderer) SDL_DestroyRenderer(g_Renderer);
    if (g_Window) SDL_DestroyWindow(g_Window);
    if (g_Font) TTF_CloseFont(g_Font);
    TTF_Quit();
    SDL_Quit();
}

// ==================== 主函数 ====================
int main(int argc, char* argv[]) {
    if (!Initialize()) return -1;

    while (isGameRunning) {
        ProcessInput();
        Update();
        Render();
        SDL_Delay(16);
    }

    CleanUp();
    return 0;
}