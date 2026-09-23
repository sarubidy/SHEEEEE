#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>
#include <string>

extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* hWnd, const char* lpText, const char* lpCaption, unsigned int uType);

static constexpr unsigned int MB_OK = 0x00000000u;
static constexpr unsigned int MB_ICONERROR = 0x00000010u;

// --- ETATS DU JEU ---
enum GameState {
    MENU_MAIN,
    MENU_FREE_FIGHT_CONFIG,
    GAMEPLAY,
    GAME_OVER_MENU,
    MODE_STORY_PLACEHOLDER,
    MODE_LIFE_PLACEHOLDER,
    OPTIONS_PLACEHOLDER
};

// --- STRUCTURES DE DONNÉES ---
struct Fighter {
    Vector2 position;
    Vector2 velocity;
    int width = 50;
    int height = 100;
    float maxHp = 200.0f;
    float hp = 200.0f;
    float maxEnergy = 100.0f;
    float energy = 100.0f;
    float powerMultiplier = 1.0f;
    bool isGrounded = true;
    bool isCrouched = false;
    bool isBlocking = false;
    bool isMeditating = false;
    bool facingRight = true;
    bool isAwakened = false;
    float awakenTimer = 0.0f;
    float awakenCooldown = 0.0f;
    float attackTimer = 0.0f;
    int airJumpsRemaining = 1;
    int wins = 0;
    Color color = RED;
};

struct Projectile {
    Vector2 position;
    Vector2 velocity;
    float damage = 0.0f;
    bool isUltimate = false;
    int owner = 0;
    float radius = 7.0f;
    bool active = true;
    Color color = ORANGE;
};

struct Stage {
    const char* name;
    Color bgColor;
    Color groundColor;
};

// Couleurs & Choix
const Color P_COLORS[] = { RED, BLUE, GREEN, YELLOW, PURPLE, ORANGE };
const char* COLOR_NAMES[] = { "Rouge", "Bleu", "Vert", "Jaune", "Violet", "Orange" };
const int COLOR_COUNT = 6;

// Stages
const Stage STAGES[] = {
    { "Nuit Obscure", { 18, 18, 28, 255 }, { 45, 45, 52, 255 } },
    { "Dojo Bois", { 60, 40, 25, 255 }, { 120, 80, 50, 255 } },
    { "Cyber Neon", { 10, 25, 45, 255 }, { 30, 70, 110, 255 } },
    { "Desert", { 80, 60, 30, 255 }, { 160, 120, 60, 255 } }
};
const int STAGE_COUNT = 4;

// Timers
const float TIMER_OPTIONS[] = { 90.0f, 180.0f, -1.0f }; 
const char* TIMER_NAMES[] = { "1:30", "3:00", "Infini" };
const int TIMER_COUNT = 3;

// --- FONCTIONS AUXILIAIRES ---
Rectangle GetFighterHitbox(const Fighter& fighter) {
    if (fighter.isCrouched) {
        return Rectangle{ fighter.position.x, fighter.position.y + 40.0f, (float)fighter.width, 60.0f };
    }
    return Rectangle{ fighter.position.x, fighter.position.y, (float)fighter.width, (float)fighter.height };
}

void ResetFighter(Fighter& fighter, Vector2 startPosition, Color color, bool facingRight) {
    fighter.position = startPosition;
    fighter.velocity = { 0.0f, 0.0f };
    fighter.hp = fighter.maxHp;
    fighter.energy = fighter.maxEnergy;
    fighter.isGrounded = true;
    fighter.isCrouched = false;
    fighter.isBlocking = false;
    fighter.isMeditating = false;
    fighter.facingRight = facingRight;
    fighter.isAwakened = false;
    fighter.awakenTimer = 0.0f;
    fighter.awakenCooldown = 0.0f;
    fighter.attackTimer = 0.0f;
    fighter.airJumpsRemaining = 1;
    fighter.color = color;
}

void ApplyDamage(Fighter& attacker, Fighter& defender, float baseDamage, bool isRanged = false, bool isUltimate = false) {
    float actualDamage = baseDamage * attacker.powerMultiplier;
    if (attacker.isAwakened) actualDamage *= 1.5f;

    if (defender.isBlocking) {
        if (isUltimate) actualDamage *= 0.50f;
        else if (isRanged) actualDamage *= 0.25f;
        else actualDamage = 0.0f;
    }

    defender.hp = std::max(0.0f, defender.hp - actualDamage);
}

void SpawnProjectile(std::vector<Projectile>& projectiles, const Fighter& owner, int ownerId, bool isUltimate = false) {
    Projectile projectile;
    projectile.owner = ownerId;
    projectile.isUltimate = isUltimate;
    
    projectile.damage = isUltimate ? 50.0f : 25.0f;
    projectile.radius = isUltimate ? 22.0f : 12.0f;
    projectile.color = isUltimate ? GOLD : SKYBLUE;

    float direction = owner.facingRight ? 1.0f : -1.0f;
    projectile.position = {
        owner.position.x + (owner.facingRight ? (float)owner.width + 10.0f : -10.0f),
        owner.position.y + (owner.isCrouched ? 40.0f : 30.0f)
    };
    projectile.velocity = { direction * (isUltimate ? 900.0f : 600.0f), 0.0f };

    projectiles.push_back(projectile);
}

void UpdateProjectiles(std::vector<Projectile>& projectiles, Fighter& p1, Fighter& p2, float deltaTime, float arenaLeft, float arenaRight) {
    for (auto& projectile : projectiles) {
        if (!projectile.active) continue;

        projectile.position.x += projectile.velocity.x * deltaTime;

        if (projectile.position.x < arenaLeft - 100.0f || projectile.position.x > arenaRight + 100.0f) {
            projectile.active = false;
            continue;
        }

        Fighter* target = (projectile.owner == 1) ? &p2 : &p1;
        Fighter* owner = (projectile.owner == 1) ? &p1 : &p2;
        Rectangle targetHitbox = GetFighterHitbox(*target);
        Rectangle projectileHitbox = Rectangle{
            projectile.position.x - projectile.radius,
            projectile.position.y - projectile.radius,
            projectile.radius * 2.0f,
            projectile.radius * 2.0f
        };

        if (CheckCollisionRecs(projectileHitbox, targetHitbox)) {
            ApplyDamage(*owner, *target, projectile.damage, true, projectile.isUltimate);
            projectile.active = false;
        }
    }

    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& projectile) { return !projectile.active; }),
        projectiles.end()
    );
}

bool TryMeleeHit(Fighter& attacker, Fighter& defender, float damage, float reach, float hitboxHeight, float hitboxOffsetY) {
    Rectangle attackBox;
    if (attacker.facingRight) {
        attackBox = Rectangle{ attacker.position.x + attacker.width, attacker.position.y + hitboxOffsetY, reach, hitboxHeight };
    } else {
        attackBox = Rectangle{ attacker.position.x - reach, attacker.position.y + hitboxOffsetY, reach, hitboxHeight };
    }

    if (CheckCollisionRecs(attackBox, GetFighterHitbox(defender))) {
        bool headshot = (!attacker.isGrounded || defender.isCrouched);
        ApplyDamage(attacker, defender, headshot ? damage * 2.0f : damage);
        return true;
    }
    return false;
}

void ResetRound(Fighter& p1, Fighter& p2, std::vector<Projectile>& projectiles, const Vector2& p1Start, const Vector2& p2Start, Color c1, Color c2, float initialTime, float& currentMatchTime) {
    ResetFighter(p1, p1Start, c1, true);
    ResetFighter(p2, p2Start, c2, false);
    projectiles.clear();
    currentMatchTime = initialTime;
}

void FullMatchReset(Fighter& p1, Fighter& p2, std::vector<Projectile>& projectiles, const Vector2& p1Start, const Vector2& p2Start, Color c1, Color c2, float initialTime, float& currentMatchTime) {
    p1.wins = 0;
    p2.wins = 0;
    ResetRound(p1, p2, projectiles, p1Start, p2Start, c1, c2, initialTime, currentMatchTime);
}

int main() {
    InitWindow(1000, 600, "SHEEEEE");
    if (!IsWindowReady()) {
        MessageBoxA(nullptr, "Impossible de créer la fenêtre.", "Erreur", MB_OK | MB_ICONERROR);
        return 1;
    }

    SetTargetFPS(60);

    // --- CHARGEMENT DES TEXTURES ---
    Texture2D villainIdleTex = LoadTexture("assets/villain_idle.png");

    // Variables d'animation pour le Vilain (P2 Idle)
    int p2IdleFrameCount = 4;
    int p2IdleCurrentFrame = 0;
    float p2IdleTimer = 0.0f;
    float p2IdleSpeed = 0.15f; // Vitesse de l'animation de respiration

    const float groundY = 400.0f;
    const float gravity = 1200.0f;
    const float arenaLeft = 20.0f;
    const float arenaRight = 980.0f;
    const Vector2 p1Start = { 200.0f, groundY };
    const Vector2 p2Start = { 750.0f, groundY };

    int p1ColorIndex = 0; 
    int p2ColorIndex = 1; 
    int selectedStage = 0;
    int selectedTimerIndex = 0; 

    GameState currentState = MENU_MAIN;
    int mainMenuOption = 0; 
    int gameOverOption = 0; 

    Fighter p1;
    Fighter p2;
    std::vector<Projectile> projectiles;

    float matchTimer = 90.0f;
    float roundResetTimer = -1.0f;
    float sheeeeScrollX = 1000.0f;
    int matchWinner = 0;

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        switch (currentState) {
            case MENU_MAIN: {
                if (IsKeyPressed(KEY_UP)) mainMenuOption = (mainMenuOption - 1 + 4) % 4;
                if (IsKeyPressed(KEY_DOWN)) mainMenuOption = (mainMenuOption + 1) % 4;

                if (IsKeyPressed(KEY_ENTER)) {
                    if (mainMenuOption == 0) currentState = MODE_STORY_PLACEHOLDER;
                    else if (mainMenuOption == 1) currentState = MENU_FREE_FIGHT_CONFIG;
                    else if (mainMenuOption == 2) currentState = MODE_LIFE_PLACEHOLDER;
                    else if (mainMenuOption == 3) currentState = OPTIONS_PLACEHOLDER;
                }
                break;
            }

            case MENU_FREE_FIGHT_CONFIG: {
                if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_Q)) p1ColorIndex = (p1ColorIndex - 1 + COLOR_COUNT) % COLOR_COUNT;
                if (IsKeyPressed(KEY_D)) p1ColorIndex = (p1ColorIndex + 1) % COLOR_COUNT;

                if (IsKeyPressed(KEY_LEFT)) p2ColorIndex = (p2ColorIndex - 1 + COLOR_COUNT) % COLOR_COUNT;
                if (IsKeyPressed(KEY_RIGHT)) p2ColorIndex = (p2ColorIndex + 1) % COLOR_COUNT;

                if (IsKeyPressed(KEY_S)) selectedStage = (selectedStage + 1) % STAGE_COUNT;
                if (IsKeyPressed(KEY_T)) selectedTimerIndex = (selectedTimerIndex + 1) % TIMER_COUNT;

                if (IsKeyPressed(KEY_ENTER)) {
                    FullMatchReset(p1, p2, projectiles, p1Start, p2Start, P_COLORS[p1ColorIndex], P_COLORS[p2ColorIndex], TIMER_OPTIONS[selectedTimerIndex], matchTimer);
                    roundResetTimer = -1.0f;
                    sheeeeScrollX = 1000.0f;
                    matchWinner = 0;
                    currentState = GAMEPLAY;
                }
                if (IsKeyPressed(KEY_ESCAPE)) currentState = MENU_MAIN;
                break;
            }

            case MODE_STORY_PLACEHOLDER:
            case MODE_LIFE_PLACEHOLDER:
            case OPTIONS_PLACEHOLDER: {
                if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) currentState = MENU_MAIN;
                break;
            }

            case GAMEPLAY: {
                if (IsKeyPressed(KEY_ESCAPE)) {
                    currentState = MENU_MAIN;
                    break;
                }

                // Orientation des personnages
                p1.facingRight = (p1.position.x < p2.position.x);
                p2.facingRight = (p2.position.x < p1.position.x);

                // --- MISE À JOUR DE L'ANIMATION P2 IDLE ---
                p2IdleTimer += deltaTime;
                if (p2IdleTimer >= p2IdleSpeed) {
                    p2IdleTimer = 0.0f;
                    p2IdleCurrentFrame = (p2IdleCurrentFrame + 1) % p2IdleFrameCount;
                }

                if (roundResetTimer >= 0.0f) {
                    roundResetTimer -= deltaTime;

                    if (roundResetTimer <= 0.0f) {
                        if (p1.wins >= 2 || p2.wins >= 2) {
                            matchWinner = (p1.wins >= 2) ? 1 : 2;
                            gameOverOption = 0;
                            currentState = GAME_OVER_MENU;
                        } else {
                            ResetRound(p1, p2, projectiles, p1Start, p2Start, P_COLORS[p1ColorIndex], P_COLORS[p2ColorIndex], TIMER_OPTIONS[selectedTimerIndex], matchTimer);
                            roundResetTimer = -1.0f;
                        }
                    }
                } else {
                    bool anyAwakened = p1.isAwakened || p2.isAwakened;
                    if (matchTimer > 0.0f && !anyAwakened) {
                        matchTimer -= deltaTime;
                        if (matchTimer <= 0.0f) {
                            matchTimer = 0.0f;
                            if (p1.hp > p2.hp) p1.wins++;
                            else if (p2.hp > p1.hp) p2.wins++;
                            roundResetTimer = 2.5f;
                        }
                    }

                    // Recharge Passive & Timers
                    for (auto* fighter : { &p1, &p2 }) {
                        float passiveRate = fighter->isAwakened ? 1.5f : 1.0f;
                        fighter->energy = std::min(fighter->maxEnergy, fighter->energy + passiveRate * deltaTime);

                        if (fighter->isAwakened) {
                            fighter->awakenTimer -= deltaTime;
                            if (fighter->awakenTimer <= 0.0f) fighter->isAwakened = false;
                        }
                        if (fighter->awakenCooldown > 0.0f) fighter->awakenCooldown -= deltaTime;
                    }

                    // --- CONTROLES JOUEUR 1 ---
                    p1.isCrouched = IsKeyDown(KEY_S);
                    p1.isBlocking = IsKeyDown(KEY_A);
                    p1.isMeditating = IsKeyDown(KEY_T) && p1.isGrounded;

                    if (p1.isMeditating) {
                        float rate = p1.isAwakened ? (12.5f * 1.5f) : 12.5f;
                        p1.energy = std::min(p1.maxEnergy, p1.energy + rate * deltaTime);

                        if ((p1.hp / p1.maxHp <= 0.25f) && !p1.isAwakened && p1.awakenCooldown <= 0.0f) {
                            if (p1.energy >= p1.maxEnergy) {
                                p1.isAwakened = true;
                                p1.awakenTimer = 30.0f;
                                p1.awakenCooldown = 90.0f;
                            }
                        }
                    } else {
                        if (IsKeyDown(KEY_Q)) p1.position.x -= 250.0f * deltaTime;
                        if (IsKeyDown(KEY_D)) p1.position.x += 250.0f * deltaTime;

                        if (IsKeyPressed(KEY_W)) {
                            if (p1.isGrounded && p1.energy >= 1.0f) {
                                p1.velocity.y = -550.0f;
                                p1.isGrounded = false;
                                p1.airJumpsRemaining = 1;
                                p1.energy -= 1.0f;
                            } else if (!p1.isGrounded && p1.airJumpsRemaining > 0 && p1.energy >= 2.0f) {
                                p1.velocity.y = -500.0f;
                                p1.airJumpsRemaining -= 1;
                                p1.energy -= 2.0f;
                            }
                        }

                        if (IsKeyPressed(KEY_F) && p1.energy >= 1.0f) {
                            p1.energy -= 1.0f;
                            p1.attackTimer = 0.18f;
                            TryMeleeHit(p1, p2, 5.0f, 60.0f, 45.0f, 18.0f);
                        }

                        if (IsKeyPressed(KEY_G) && p1.energy >= 1.0f) {
                            p1.energy -= 1.0f;
                            p1.attackTimer = 0.20f;
                            TryMeleeHit(p1, p2, 10.0f, 70.0f, 40.0f, 42.0f);
                        }

                        if (IsKeyPressed(KEY_E) && p1.energy >= 25.0f) {
                            p1.energy -= 25.0f;
                            p1.attackTimer = 0.25f;
                            SpawnProjectile(projectiles, p1, 1, false);
                        }

                        if (IsKeyPressed(KEY_R) && p1.energy >= 50.0f) {
                            p1.energy -= 50.0f;
                            p1.attackTimer = 0.40f;
                            SpawnProjectile(projectiles, p1, 1, true);
                        }
                    }

                    // --- CONTROLES JOUEUR 2 ---
                    p2.isCrouched = IsKeyDown(KEY_DOWN);
                    p2.isBlocking = IsKeyDown(KEY_M);
                    p2.isMeditating = IsKeyDown(KEY_O) && p2.isGrounded;

                    if (p2.isMeditating) {
                        float rate = p2.isAwakened ? (12.5f * 1.5f) : 12.5f;
                        p2.energy = std::min(p2.maxEnergy, p2.energy + rate * deltaTime);

                        if ((p2.hp / p2.maxHp <= 0.25f) && !p2.isAwakened && p2.awakenCooldown <= 0.0f) {
                            if (p2.energy >= p2.maxEnergy) {
                                p2.isAwakened = true;
                                p2.awakenTimer = 30.0f;
                                p2.awakenCooldown = 90.0f;
                            }
                        }
                    } else {
                        if (IsKeyDown(KEY_LEFT)) p2.position.x -= 250.0f * deltaTime;
                        if (IsKeyDown(KEY_RIGHT)) p2.position.x += 250.0f * deltaTime;

                        if (IsKeyPressed(KEY_UP)) {
                            if (p2.isGrounded && p2.energy >= 1.0f) {
                                p2.velocity.y = -550.0f;
                                p2.isGrounded = false;
                                p2.airJumpsRemaining = 1;
                                p2.energy -= 1.0f;
                            } else if (!p2.isGrounded && p2.airJumpsRemaining > 0 && p2.energy >= 2.0f) {
                                p2.velocity.y = -500.0f;
                                p2.airJumpsRemaining -= 1;
                                p2.energy -= 2.0f;
                            }
                        }

                        if (IsKeyPressed(KEY_J) && p2.energy >= 1.0f) {
                            p2.energy -= 1.0f;
                            p2.attackTimer = 0.18f;
                            TryMeleeHit(p2, p1, 5.0f, 60.0f, 45.0f, 18.0f);
                        }

                        if (IsKeyPressed(KEY_K) && p2.energy >= 1.0f) {
                            p2.energy -= 1.0f;
                            p2.attackTimer = 0.20f;
                            TryMeleeHit(p2, p1, 10.0f, 70.0f, 40.0f, 42.0f);
                        }

                        if (IsKeyPressed(KEY_U) && p2.energy >= 25.0f) {
                            p2.energy -= 25.0f;
                            p2.attackTimer = 0.25f;
                            SpawnProjectile(projectiles, p2, 2, false);
                        }

                        if (IsKeyPressed(KEY_I) && p2.energy >= 50.0f) {
                            p2.energy -= 50.0f;
                            p2.attackTimer = 0.40f;
                            SpawnProjectile(projectiles, p2, 2, true);
                        }
                    }

                    // Physique
                    for (auto* fighter : { &p1, &p2 }) {
                        if (!fighter->isGrounded) {
                            fighter->velocity.y += gravity * deltaTime;
                            fighter->position.y += fighter->velocity.y * deltaTime;

                            if (fighter->position.y >= groundY) {
                                fighter->position.y = groundY;
                                fighter->velocity.y = 0.0f;
                                fighter->isGrounded = true;
                                fighter->airJumpsRemaining = 1;
                            }
                        }
                        fighter->position.x = std::clamp(fighter->position.x, arenaLeft, arenaRight - (float)fighter->width);
                        if (fighter->attackTimer > 0.0f) fighter->attackTimer -= deltaTime;
                    }

                    UpdateProjectiles(projectiles, p1, p2, deltaTime, arenaLeft, arenaRight);

                    // Fin de manche si un joueur n'a plus de PV
                    if (p1.hp <= 0.0f || p2.hp <= 0.0f) {
                        if (p1.hp <= 0.0f && p2.hp > 0.0f) p2.wins++;
                        else if (p2.hp <= 0.0f && p1.hp > 0.0f) p1.wins++;
                        
                        roundResetTimer = 2.5f;
                    }
                }
                break;
            }

            case GAME_OVER_MENU: {
                sheeeeScrollX -= 450.0f * deltaTime;
                if (sheeeeScrollX < -1200.0f) sheeeeScrollX = 1000.0f;

                if (IsKeyPressed(KEY_UP)) gameOverOption = (gameOverOption - 1 + 3) % 3;
                if (IsKeyPressed(KEY_DOWN)) gameOverOption = (gameOverOption + 1) % 3;

                if (IsKeyPressed(KEY_ENTER)) {
                    if (gameOverOption == 0) {
                        FullMatchReset(p1, p2, projectiles, p1Start, p2Start, P_COLORS[p1ColorIndex], P_COLORS[p2ColorIndex], TIMER_OPTIONS[selectedTimerIndex], matchTimer);
                        roundResetTimer = -1.0f;
                        sheeeeScrollX = 1000.0f;
                        currentState = GAMEPLAY;
                    }
                    else if (gameOverOption == 1) {
                        currentState = MENU_FREE_FIGHT_CONFIG;
                    }
                    else if (gameOverOption == 2) {
                        currentState = MENU_MAIN;
                    }
                }
                break;
            }
        }

        // --- AFFICHAGE ---
        BeginDrawing();

        if (currentState == MENU_MAIN) {
            ClearBackground((Color){ 20, 20, 30, 255 });
            DrawText("SHEEEEE GAME", 330, 80, 50, GOLD);

            const char* options[] = { "Mode Histoire", "Combat Libre", "Mode Life", "Options" };
            for (int i = 0; i < 4; i++) {
                Color color = (i == mainMenuOption) ? YELLOW : RAYWHITE;
                int fontSize = (i == mainMenuOption) ? 32 : 24;
                DrawText(options[i], 400, 220 + i * 60, fontSize, color);
            }
            DrawText("[HAUT/BAS] Choisir   [ENTREE] Valider", 300, 520, 18, GRAY);
        }
        else if (currentState == MENU_FREE_FIGHT_CONFIG) {
            ClearBackground((Color){ 25, 30, 45, 255 });
            DrawText("SELECTION COMBAT LIBRE", 260, 40, 36, GOLD);

            DrawText("Joueur 1 (A / D)", 150, 140, 22, RAYWHITE);
            DrawRectangle(150, 180, 120, 120, P_COLORS[p1ColorIndex]);
            DrawRectangleLines(150, 180, 120, 120, RAYWHITE);
            DrawText(COLOR_NAMES[p1ColorIndex], 150, 310, 20, P_COLORS[p1ColorIndex]);

            DrawText("Joueur 2 (G/D Flèches)", 650, 140, 22, RAYWHITE);
            DrawRectangle(650, 180, 120, 120, P_COLORS[p2ColorIndex]);
            DrawRectangleLines(650, 180, 120, 120, RAYWHITE);
            DrawText(COLOR_NAMES[p2ColorIndex], 650, 310, 20, P_COLORS[p2ColorIndex]);

            DrawText("Arène (Touche [S]) :", 380, 180, 20, RAYWHITE);
            DrawText(STAGES[selectedStage].name, 380, 210, 24, YELLOW);

            DrawText("Durée (Touche [T]) :", 380, 270, 20, RAYWHITE);
            DrawText(TIMER_NAMES[selectedTimerIndex], 380, 300, 24, YELLOW);

            DrawText("[ENTREE] Lancer le combat !   [ECHAP] Retour", 250, 500, 20, GREEN);
        }
        else if (currentState == MODE_STORY_PLACEHOLDER || currentState == MODE_LIFE_PLACEHOLDER || currentState == OPTIONS_PLACEHOLDER) {
            ClearBackground(BLACK);
            DrawText("MODE EN COURS DE DEVELOPPEMENT", 220, 260, 30, RED);
            DrawText("Appuie sur ENTREE pour revenir", 320, 320, 20, RAYWHITE);
        }
        else if (currentState == GAMEPLAY || currentState == GAME_OVER_MENU) {
            ClearBackground(STAGES[selectedStage].bgColor);

            DrawRectangle(0, (int)groundY + 50, 1000, 100, STAGES[selectedStage].groundColor);
            DrawLine(0, (int)groundY + 50, 1000, (int)groundY + 50, RAYWHITE);

            // Dessin des Projectiles
            for (const auto& projectile : projectiles) {
                DrawCircleV(projectile.position, projectile.radius, projectile.color);
            }

            // --- DESSIN DU JOUEUR 1 ---
            Rectangle p1Hitbox = GetFighterHitbox(p1);
            Color p1BodyColor = p1.isAwakened ? GOLD : p1.color;
            DrawRectangleRec(p1Hitbox, p1BodyColor);
            if (p1.isMeditating) DrawCircleLines((int)(p1Hitbox.x + p1Hitbox.width / 2.0f), (int)(p1Hitbox.y + p1Hitbox.height / 2.0f), 40.0f, YELLOW);
            if (p1.isBlocking) DrawRectangleLines((int)p1Hitbox.x - 4, (int)p1Hitbox.y - 4, (int)p1Hitbox.width + 8, (int)p1Hitbox.height + 8, SKYBLUE);
            if (p1.attackTimer > 0.0f) {
                int fx = p1.facingRight ? (int)(p1Hitbox.x + p1Hitbox.width) : (int)(p1Hitbox.x - 12);
                DrawRectangle(fx, (int)p1Hitbox.y + 18, 12, 18, WHITE);
            }

            // --- DESSIN DU JOUEUR 2 (AVEC TEXTURE SPRITE SI AU REPOS) ---
            bool isP2Moving = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT) || !p2.isGrounded;
            bool isP2DoingAction = p2.isCrouched || p2.isBlocking || p2.isMeditating || (p2.attackTimer > 0.0f);

            if (!isP2Moving && !isP2DoingAction && villainIdleTex.id > 0) {
                // Utilisation du Sprite pour le Repos
                Rectangle sourceRec = { (float)(p2IdleCurrentFrame * 128), 0.0f, 128.0f, 128.0f };
                if (!p2.facingRight) sourceRec.width = -sourceRec.width; // Flip Horizontal si regarde à gauche

                // Offset de centrage pour faire correspondre le Sprite (128x128) avec la Hitbox (50x100)
                Vector2 drawPos = { p2.position.x - 39.0f, p2.position.y - 28.0f };
                DrawTextureRec(villainIdleTex, sourceRec, drawPos, WHITE);

                if (p2.isAwakened) {
                    DrawCircleLines((int)(p2.position.x + p2.width / 2.0f), (int)(p2.position.y + p2.height / 2.0f), 55.0f, GOLD);
                }
            } else {
                // Fallback sur le rectangle classique si en mouvement / action
                Rectangle p2Hitbox = GetFighterHitbox(p2);
                Color p2BodyColor = p2.isAwakened ? GOLD : p2.color;
                DrawRectangleRec(p2Hitbox, p2BodyColor);
                if (p2.isMeditating) DrawCircleLines((int)(p2Hitbox.x + p2Hitbox.width / 2.0f), (int)(p2Hitbox.y + p2Hitbox.height / 2.0f), 40.0f, YELLOW);
                if (p2.isBlocking) DrawRectangleLines((int)p2Hitbox.x - 4, (int)p2Hitbox.y - 4, (int)p2Hitbox.width + 8, (int)p2Hitbox.height + 8, SKYBLUE);
                if (p2.attackTimer > 0.0f) {
                    int fx = p2.facingRight ? (int)(p2Hitbox.x + p2Hitbox.width) : (int)(p2Hitbox.x - 12);
                    DrawRectangle(fx, (int)p2Hitbox.y + 18, 12, 18, WHITE);
                }
            }

            // Interface P1
            DrawRectangle(30, 30, 350, 20, RED);
            DrawRectangle(30, 30, (int)(350 * (p1.hp / p1.maxHp)), 20, GREEN);
            DrawRectangleLines(30, 30, 350, 20, WHITE);
            DrawRectangle(30, 55, 250, 10, DARKBLUE);
            DrawRectangle(30, 55, (int)(250 * (p1.energy / p1.maxEnergy)), 10, SKYBLUE);
            DrawText("P1", 30, 10, 18, RAYWHITE);
            if (p1.isAwakened) DrawText("EVEIL", 30, 70, 16, GOLD);

            // Scores / Victoires P1
            for (int i = 0; i < 2; i++) {
                Color roundColor = (i < p1.wins) ? GOLD : DARKGRAY;
                DrawCircle(395 + i * 20, 40, 7, roundColor);
                DrawCircleLines(395 + i * 20, 40, 7, RAYWHITE);
            }

            // Interface P2
            DrawRectangle(620, 30, 350, 20, RED);
            DrawRectangle(620 + (350 - (int)(350 * (p2.hp / p2.maxHp))), 30, (int)(350 * (p2.hp / p2.maxHp)), 20, GREEN);
            DrawRectangleLines(620, 30, 350, 20, WHITE);
            DrawRectangle(720, 55, 250, 10, DARKBLUE);
            DrawRectangle(720 + (250 - (int)(250 * (p2.energy / p2.maxEnergy))), 55, (int)(250 * (p2.energy / p2.maxEnergy)), 10, SKYBLUE);
            DrawText("P2", 940, 10, 18, RAYWHITE);
            if (p2.isAwakened) DrawText("EVEIL", 905, 70, 16, GOLD);

            // Scores / Victoires P2
            for (int i = 0; i < 2; i++) {
                Color roundColor = (i < p2.wins) ? GOLD : DARKGRAY;
                DrawCircle(585 - i * 20, 40, 7, roundColor);
                DrawCircleLines(585 - i * 20, 40, 7, RAYWHITE);
            }

            // Timer Central
            if (matchTimer < 0.0f) {
                DrawText("INF", 475, 25, 30, YELLOW);
            } else {
                int mins = (int)matchTimer / 60;
                int secs = (int)matchTimer % 60;
                DrawText(TextFormat("%02d:%02d", mins, secs), 460, 25, 30, (p1.isAwakened || p2.isAwakened) ? RED : RAYWHITE);
            }

            // --- ÉCRAN DE VICTOIRE DÉFINITIVE / GAME OVER ---
            if (currentState == GAME_OVER_MENU) {
                DrawRectangle(0, 0, 1000, 600, Fade(BLACK, 0.6f));

                DrawRectangle(0, 120, 1000, 90, Fade(BLACK, 0.8f));
                DrawText("SHEEEEEEEEEEEEEEEEEEEEEE", (int)sheeeeScrollX, 130, 70, GOLD);

                const char* winnerText = (matchWinner == 1) ? "VICTOIRE DE JOUEUR 1 !" : "VICTOIRE DE JOUEUR 2 !";
                DrawText(winnerText, 280, 240, 36, (matchWinner == 1) ? p1.color : p2.color);

                const char* endOptions[] = { "Reessayer", "Selection des Personnages", "Menu Principal" };
                for (int i = 0; i < 3; i++) {
                    Color color = (i == gameOverOption) ? YELLOW : RAYWHITE;
                    int fontSize = (i == gameOverOption) ? 28 : 22;
                    DrawText(endOptions[i], 330, 330 + i * 50, fontSize, color);
                }

                DrawText("[HAUT/BAS] Navigation   [ENTREE] Valider", 310, 500, 18, GRAY);
            }
        }

        EndDrawing();
    }

    // Unload textures
    UnloadTexture(villainIdleTex);

    CloseWindow();
    return 0;
}