#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdio>

extern "C" __declspec(dllimport) int __stdcall MessageBoxA(void* hWnd, const char* lpText, const char* lpCaption, unsigned int uType);

static constexpr unsigned int MB_OK = 0x00000000u;
static constexpr unsigned int MB_ICONERROR = 0x00000010u;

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
    Color color = WHITE;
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

    if (attacker.isAwakened) {
        actualDamage *= 1.5f;
    }

    if (defender.isBlocking) {
        if (isUltimate) {
            actualDamage *= 0.50f;
        } else if (isRanged) {
            actualDamage *= 0.25f;
        } else {
            actualDamage = 0.0f;
        }
    }

    defender.hp = std::max(0.0f, defender.hp - actualDamage);
}

void SpawnProjectile(std::vector<Projectile>& projectiles, const Fighter& owner, int ownerId, bool isUltimate = false) {
    Projectile projectile;
    projectile.owner = ownerId;
    projectile.isUltimate = isUltimate;
    projectile.damage = isUltimate ? 25.0f : 10.0f;
    projectile.radius = isUltimate ? 11.0f : 7.0f;
    projectile.color = isUltimate ? GOLD : ORANGE;

    float direction = owner.facingRight ? 1.0f : -1.0f;
    projectile.position = {
        owner.position.x + (owner.facingRight ? (float)owner.width + 6.0f : -6.0f),
        owner.position.y + (owner.isCrouched ? 40.0f : 35.0f)
    };
    projectile.velocity = { direction * (isUltimate ? 720.0f : 520.0f), 0.0f };

    projectiles.push_back(projectile);
}

void UpdateProjectiles(std::vector<Projectile>& projectiles, Fighter& p1, Fighter& p2, float deltaTime, float arenaLeft, float arenaRight) {
    for (auto& projectile : projectiles) {
        if (!projectile.active) {
            continue;
        }

        projectile.position.x += projectile.velocity.x * deltaTime;

        if (projectile.position.x < arenaLeft - 40.0f || projectile.position.x > arenaRight + 40.0f) {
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

void ClampFighterToArena(Fighter& fighter, float arenaLeft, float arenaRight) {
    fighter.position.x = std::clamp(fighter.position.x, arenaLeft, arenaRight - (float)fighter.width);
}

bool TryMeleeHit(Fighter& attacker, Fighter& defender, float damage, float reach, float hitboxHeight, float hitboxOffsetY) {
    Rectangle attackBox;
    if (attacker.facingRight) {
        attackBox = Rectangle{
            attacker.position.x + attacker.width,
            attacker.position.y + hitboxOffsetY,
            reach,
            hitboxHeight
        };
    } else {
        attackBox = Rectangle{
            attacker.position.x - reach,
            attacker.position.y + hitboxOffsetY,
            reach,
            hitboxHeight
        };
    }

    if (CheckCollisionRecs(attackBox, GetFighterHitbox(defender))) {
        bool headshot = (!attacker.isGrounded || defender.isCrouched);
        ApplyDamage(attacker, defender, headshot ? damage * 2.0f : damage);
        return true;
    }

    return false;
}

void ResetRound(Fighter& p1, Fighter& p2, std::vector<Projectile>& projectiles, const Vector2& p1Start, const Vector2& p2Start) {
    ResetFighter(p1, p1Start, RED, true);
    ResetFighter(p2, p2Start, BLUE, false);
    projectiles.clear();
}

int main() {
    FILE* startupLog = std::fopen("bin/startup.log", "w");
    if (startupLog != nullptr) {
        std::fputs("main reached\n", startupLog);
        std::fflush(startupLog);
    }

    InitWindow(1000, 600, "SHEEEEE");
    if (startupLog != nullptr) {
        std::fputs("after InitWindow\n", startupLog);
        std::fflush(startupLog);
    }
    if (!IsWindowReady()) {
        if (startupLog != nullptr) {
            std::fputs("window not ready\n", startupLog);
            std::fflush(startupLog);
            std::fclose(startupLog);
        }
        MessageBoxA(nullptr, "Impossible de creer la fenetre de jeu. Verifie l'installation graphique ou le DLL raylib.", "Erreur de lancement", MB_OK | MB_ICONERROR);
        return 1;
    }

    if (startupLog != nullptr) {
        std::fputs("window ready\n", startupLog);
        std::fflush(startupLog);
        std::fclose(startupLog);
    }

    SetTargetFPS(60);

    const float groundY = 400.0f;
    const float gravity = 1200.0f;
    const float arenaLeft = 20.0f;
    const float arenaRight = 980.0f;
    const Vector2 p1Start = { 200.0f, groundY };
    const Vector2 p2Start = { 750.0f, groundY };

    Fighter p1;
    Fighter p2;
    std::vector<Projectile> projectiles;
    ResetRound(p1, p2, projectiles, p1Start, p2Start);

    float roundResetTimer = -1.0f;

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();

        p1.facingRight = (p1.position.x < p2.position.x);
        p2.facingRight = (p2.position.x < p1.position.x);

        if (roundResetTimer >= 0.0f) {
            roundResetTimer -= deltaTime;
            if (roundResetTimer <= 0.0f) {
                ResetRound(p1, p2, projectiles, p1Start, p2Start);
                roundResetTimer = -1.0f;
            }
        } else {
            for (auto* fighter : { &p1, &p2 }) {
                fighter->energy = std::min(fighter->maxEnergy, fighter->energy + 1.0f * deltaTime);

                if (fighter->isAwakened) {
                    fighter->awakenTimer -= deltaTime;
                    if (fighter->awakenTimer <= 0.0f) {
                        fighter->isAwakened = false;
                    }
                }

                if (fighter->awakenCooldown > 0.0f) {
                    fighter->awakenCooldown -= deltaTime;
                }
            }

            // --- JOUEUR 1 (Mappé pour clavier AZERTY physique) ---
            p1.isCrouched = IsKeyDown(KEY_S);
            p1.isBlocking = IsKeyDown(KEY_A); // Physique A (gravé 'Q' sur ton clavier)
            p1.isMeditating = IsKeyDown(KEY_R) && p1.isGrounded;

            if (p1.isMeditating) {
                p1.energy = std::min(p1.maxEnergy, p1.energy + 12.5f * deltaTime);
            } else {
                if (IsKeyDown(KEY_Q)) p1.position.x -= 250.0f * deltaTime; // Physique Q (gravé 'A' sur ton clavier)
                if (IsKeyDown(KEY_D)) p1.position.x += 250.0f * deltaTime; // Physique D

                if (IsKeyPressed(KEY_W)) { // Physique W (gravé 'Z' sur ton clavier pour Sauter)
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

                if (IsKeyPressed(KEY_T) && p1.energy >= 1.0f) {
                    p1.energy -= 1.0f;
                    p1.attackTimer = 0.15f;
                    SpawnProjectile(projectiles, p1, 1, false);
                }

                if (IsKeyPressed(KEY_H) && p1.energy >= 2.0f) {
                    p1.energy -= 2.0f;
                    float direction = (p2.position.x > p1.position.x) ? 1.0f : -1.0f;
                    p1.position.x += direction * 120.0f;
                    TryMeleeHit(p1, p2, 2.0f, 65.0f, 48.0f, 22.0f);
                }

                if (IsKeyPressed(KEY_Y) && (p1.hp / p1.maxHp <= 0.25f) && p1.awakenCooldown <= 0.0f) {
                    p1.isAwakened = true;
                    p1.awakenTimer = 30.0f;
                    p1.awakenCooldown = 90.0f;
                }
            }

            // --- JOUEUR 2 ---
            p2.isCrouched = IsKeyDown(KEY_DOWN);
            p2.isBlocking = IsKeyDown(KEY_M);
            p2.isMeditating = IsKeyDown(KEY_I) && p2.isGrounded;

            if (p2.isMeditating) {
                p2.energy = std::min(p2.maxEnergy, p2.energy + 12.5f * deltaTime);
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

                if (IsKeyPressed(KEY_O) && p2.energy >= 1.0f) {
                    p2.energy -= 1.0f;
                    p2.attackTimer = 0.15f;
                    SpawnProjectile(projectiles, p2, 2, false);
                }

                if (IsKeyPressed(KEY_L) && p2.energy >= 2.0f) {
                    p2.energy -= 2.0f;
                    float direction = (p1.position.x > p2.position.x) ? 1.0f : -1.0f;
                    p2.position.x += direction * 120.0f;
                    TryMeleeHit(p2, p1, 2.0f, 65.0f, 48.0f, 22.0f);
                }

                if (IsKeyPressed(KEY_P) && (p2.hp / p2.maxHp <= 0.25f) && p2.awakenCooldown <= 0.0f) {
                    p2.isAwakened = true;
                    p2.awakenTimer = 30.0f;
                    p2.awakenCooldown = 90.0f;
                }
            }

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

                if (fighter->attackTimer > 0.0f) {
                    fighter->attackTimer -= deltaTime;
                }
            }

            UpdateProjectiles(projectiles, p1, p2, deltaTime, arenaLeft, arenaRight);

            p1.facingRight = (p1.position.x < p2.position.x);
            p2.facingRight = (p2.position.x < p1.position.x);

            if (p1.hp <= 0.0f || p2.hp <= 0.0f) {
                roundResetTimer = 2.0f;
            }
        }

        BeginDrawing();
        ClearBackground((Color){ 18, 18, 28, 255 });

        DrawRectangle(0, (int)groundY + 50, 1000, 100, (Color){ 45, 45, 52, 255 });
        DrawLine(0, (int)groundY + 50, 1000, (int)groundY + 50, (Color){ 90, 90, 100, 255 });

        for (const auto& projectile : projectiles) {
            DrawCircleV(projectile.position, projectile.radius, projectile.color);
        }

        auto drawFighter = [](const Fighter& fighter) {
            Rectangle hitbox = GetFighterHitbox(fighter);
            Color bodyColor = fighter.isAwakened ? GOLD : fighter.color;
            DrawRectangleRec(hitbox, bodyColor);
            if (fighter.isBlocking) {
                DrawRectangleLines((int)hitbox.x - 4, (int)hitbox.y - 4, (int)hitbox.width + 8, (int)hitbox.height + 8, SKYBLUE);
            }
            if (fighter.attackTimer > 0.0f) {
                int fx = fighter.facingRight ? (int)(hitbox.x + hitbox.width) : (int)(hitbox.x - 12);
                DrawRectangle(fx, (int)hitbox.y + 18, 12, 18, WHITE);
            }
        };

        drawFighter(p1);
        drawFighter(p2);

        DrawRectangle(30, 30, 350, 20, RED);
        DrawRectangle(30, 30, (int)(350 * (p1.hp / p1.maxHp)), 20, GREEN);
        DrawRectangleLines(30, 30, 350, 20, WHITE);
        DrawRectangle(30, 55, 250, 10, DARKBLUE);
        DrawRectangle(30, 55, (int)(250 * (p1.energy / p1.maxEnergy)), 10, SKYBLUE);
        DrawText("P1", 30, 10, 18, RAYWHITE);
        if (p1.isAwakened) DrawText("EVEIL", 30, 70, 16, GOLD);

        DrawRectangle(620, 30, 350, 20, RED);
        DrawRectangle(620 + (350 - (int)(350 * (p2.hp / p2.maxHp))), 30, (int)(350 * (p2.hp / p2.maxHp)), 20, GREEN);
        DrawRectangleLines(620, 30, 350, 20, WHITE);
        DrawRectangle(720, 55, 250, 10, DARKBLUE);
        DrawRectangle(720 + (250 - (int)(250 * (p2.energy / p2.maxEnergy))), 55, (int)(250 * (p2.energy / p2.maxEnergy)), 10, SKYBLUE);
        DrawText("P2", 940, 10, 18, RAYWHITE);
        if (p2.isAwakened) DrawText("EVEIL", 905, 70, 16, GOLD);

        if (roundResetTimer >= 0.0f) {
            DrawText("SHEEEEEEEEEEEEEEEEEEE", 100, 220, 40, GOLD);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}