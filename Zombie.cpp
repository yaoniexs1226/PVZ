#include "Zombie.h"
#include "GlobalConst.h"
#include "ResManager.h"
#include <graphics.h>
#include <iostream>
#include <cmath>
using namespace std;

#ifndef RGBA
#define RGBA(r,g,b,a) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)|(((DWORD)(BYTE)(a))<<24)))
#endif

// ==============================================
// Zombie 基类完整实现
// ==============================================
Zombie::Zombie(int row, float initX, int initHp, float initSpeed, int initDamage, float initAttackCD)
    : GameObject(
        initX,
        (float)PLANT_LAWN_TOP + (row + 0.5f) * ((float)(PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP) / (float)GRID_ROW_COUNT),
        initHp
    ),
    gridRow(row),
    walkSpeed(initSpeed),
    normalSpeed(initSpeed),
    attackDamage(initDamage),
    attackCD(initAttackCD),
    attackTimer(0.0f),
    isEating(false),
    slowTimer(0.0f),
    isSlowed(false),
    hurtFlashTimer(0.0f),
    hurtFlashIsIce(false),
    hurtLightIntensity(0.0f),
    eatingReleaseBufferTimer(0.0f),
    hurtKnockbackOffsetX(0.0f),
    hurtKnockbackVelocityX(0.0f)
{
}

void Zombie::update(float deltaTime) {
    if (hurtFlashTimer > 0.0f) {
        hurtFlashTimer -= deltaTime;
        if (hurtFlashTimer < 0.0f) {
            hurtFlashTimer = 0.0f;
        }
    }
    if (hurtLightIntensity > 0.0f) {
        hurtLightIntensity -= deltaTime * 4.5f;
        if (hurtLightIntensity < 0.0f) {
            hurtLightIntensity = 0.0f;
        }
    }

    if (eatingReleaseBufferTimer > 0.0f) {
        eatingReleaseBufferTimer -= deltaTime;
        if (eatingReleaseBufferTimer < 0.0f) {
            eatingReleaseBufferTimer = 0.0f;
        }
    }

    if (fabsf(hurtKnockbackOffsetX) > 0.001f || fabsf(hurtKnockbackVelocityX) > 0.001f) {
        hurtKnockbackOffsetX += hurtKnockbackVelocityX * deltaTime;
        hurtKnockbackVelocityX -= hurtKnockbackVelocityX * ZOMBIE_HURT_KNOCKBACK_DAMPING * deltaTime;

        if (hurtKnockbackOffsetX > ZOMBIE_HURT_MAX_OFFSET) {
            hurtKnockbackOffsetX = ZOMBIE_HURT_MAX_OFFSET;
            hurtKnockbackVelocityX = 0.0f;
        }
        if (hurtKnockbackOffsetX < -ZOMBIE_HURT_MAX_OFFSET) {
            hurtKnockbackOffsetX = -ZOMBIE_HURT_MAX_OFFSET;
            hurtKnockbackVelocityX = 0.0f;
        }

        if (fabsf(hurtKnockbackVelocityX) < 0.05f && fabsf(hurtKnockbackOffsetX) < 0.2f) {
            hurtKnockbackVelocityX = 0.0f;
            hurtKnockbackOffsetX = 0.0f;
        }
    }

    // 减速状态更新
    if (isSlowed) {
        slowTimer -= deltaTime;
        if (slowTimer <= 0) {
            isSlowed = false;
            walkSpeed = normalSpeed;
        }
    }
}

void Zombie::draw() {}

RECT Zombie::getCollisionRect() const {
    RECT rect;
    rect.left = (long)(x - ZOMBIE_COLLISION_WIDTH / 2);
    rect.right = (long)(x + ZOMBIE_COLLISION_WIDTH / 2);
    rect.top = (long)(y - ZOMBIE_COLLISION_HEIGHT / 2);
    rect.bottom = (long)(y + ZOMBIE_COLLISION_HEIGHT / 2);
    return rect;
}

int Zombie::getGridRow() const { return gridRow; }

void Zombie::setEating(bool eating) {
    if (eating) {
        isEating = true;
        eatingReleaseBufferTimer = ZOMBIE_EATING_RELEASE_BUFFER;
        return;
    }

    if (eatingReleaseBufferTimer > 0.0f) {
        return;
    }
    isEating = false;
}

void Zombie::applySlow(float duration, float factor) {
    isSlowed = true;
    slowTimer = duration;
    walkSpeed = normalSpeed * factor;
}

void Zombie::triggerHurtFlash(bool isIceHit) {
    hurtFlashTimer = ZOMBIE_HURT_FLASH_DURATION;
    hurtFlashIsIce = isIceHit;
    hurtLightIntensity = isIceHit ? 0.45f : 0.35f;
}

void Zombie::triggerHitImpact(float impulseScale) {
    float clampedScale = impulseScale;
    if (clampedScale < 0.2f) clampedScale = 0.2f;
    if (clampedScale > 2.0f) clampedScale = 2.0f;
    hurtKnockbackVelocityX = ZOMBIE_HURT_KNOCKBACK_IMPULSE * clampedScale;
}

// ==============================================
// NormalZombie 普通僵尸完整实现（无任何重复）
// ==============================================
NormalZombie::NormalZombie(int row)
    : Zombie(row, (float)WINDOW_WIDTH + 120.0f, NORMAL_ZOMBIE_HP, ZOMBIE_WALK_SPEED, 10, 1.0f),
    walkAnimation({ RES_ZOMBIE_NORMAL, RES_ZOMBIE_NORMAL_WALK2 }, ANIM_ZOMBIE_WALK_INTERVAL, true),
    wasEatingLastFrame(false) {
}

void NormalZombie::update(float deltaTime) {
    Zombie::update(deltaTime);

    if (isEating != wasEatingLastFrame) {
        if (isEating) {
            walkAnimation.setClip({ RES_ZOMBIE_NORMAL_ATTACK }, ANIM_ZOMBIE_ATTACK_INTERVAL, false, true);
        }
        else {
            walkAnimation.setClip({ RES_ZOMBIE_NORMAL, RES_ZOMBIE_NORMAL_WALK2 }, ANIM_ZOMBIE_WALK_INTERVAL, true, true);
        }
        wasEatingLastFrame = isEating;
    }

    if (!isEating || !walkAnimation.isFinished()) {
        walkAnimation.update(deltaTime);
    }
    if (isEating) return;
    x -= walkSpeed * deltaTime;
    if (x < 0) alive = false;
}

void NormalZombie::draw() {
    float drawX = x + hurtKnockbackOffsetX;
    float drawY = y;
    ResID renderId = walkAnimation.currentFrame();
    const int halfW = ZOMBIE_RENDER_WIDTH / 2;
    const int halfH = ZOMBIE_RENDER_HEIGHT / 2;

    IMAGE* img = ResManager::getInstance().getImage(renderId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - halfW, (int)drawY - halfH, renderId);
        if (hurtLightIntensity > 0.0f) {
            if (hurtFlashIsIce) setlinecolor(RGB(170, 220, 255));
            else setlinecolor(WHITE);
            rectangle((int)drawX - halfW + 6, (int)drawY - halfH + 8, (int)drawX + halfW - 6, (int)drawY + halfH - 4);
        }
        return;
    }

    if (isSlowed) {
        setfillcolor(RGB(100, 149, 237));
    }
    else {
        setfillcolor(RGB(100, 100, 100));
    }
    solidrectangle((int)drawX - 20, (int)y - 30, (int)drawX + 20, (int)y + 30);

    setfillcolor(RGB(150, 150, 150));
    solidcircle((int)drawX, (int)y - 40, 20);
    setfillcolor(RED);
    solidcircle((int)drawX - 8, (int)y - 40, 4);
    solidcircle((int)drawX + 8, (int)y - 40, 4);

    if (isEating) {
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        outtextxy((int)drawX - 15, (int)y + 40, _T("啃食中"));
    }
}

// ==============================================
// ConeZombie 路障僵尸完整实现
// ==============================================
ConeZombie::ConeZombie(int row)
    : Zombie(row, (float)WINDOW_WIDTH + 120.0f, CONE_ZOMBIE_HP, CONE_ZOMBIE_SPEED, CONE_ZOMBIE_DAMAGE, 1.0f),
    walkAnimation({ RES_ZOMBIE_CONE }, ANIM_ZOMBIE_WALK_INTERVAL, true),
    wasEatingLastFrame(false) {
}

void ConeZombie::update(float deltaTime) {
    Zombie::update(deltaTime);

    if (isEating != wasEatingLastFrame) {
        if (isEating) {
            walkAnimation.setClip({ RES_ZOMBIE_CONE_ATTACK }, ANIM_ZOMBIE_ATTACK_INTERVAL, false, true);
        }
        else {
            walkAnimation.setClip({ RES_ZOMBIE_CONE }, ANIM_ZOMBIE_WALK_INTERVAL, true, true);
        }
        wasEatingLastFrame = isEating;
    }

    if (!isEating || !walkAnimation.isFinished()) {
        walkAnimation.update(deltaTime);
    }
    if (isEating) return;
    x -= walkSpeed * deltaTime;
    if (x < 0) alive = false;
}

void ConeZombie::draw() {
    float drawX = x + hurtKnockbackOffsetX;
    float walkOffsetY = isEating ? 0.0f : sinf(x * 0.18f) * 2.0f;
    float drawY = y + walkOffsetY;
    ResID renderId = walkAnimation.currentFrame();
    const int halfW = ZOMBIE_RENDER_WIDTH / 2;
    const int halfH = ZOMBIE_RENDER_HEIGHT / 2;
    IMAGE* img = ResManager::getInstance().getImage(renderId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - halfW, (int)drawY - halfH, renderId);
        if (hurtLightIntensity > 0.0f) {
            if (hurtFlashIsIce) setlinecolor(RGB(170, 220, 255));
            else setlinecolor(WHITE);
            rectangle((int)drawX - halfW + 6, (int)drawY - halfH + 8, (int)drawX + halfW - 6, (int)drawY + halfH - 4);
        }
        return;
    }
    // 后备绘制
    if (isSlowed) {
        setfillcolor(RGB(100, 149, 237));
    }
    else {
        setfillcolor(RGB(100, 100, 100));
    }
    solidrectangle((int)drawX - 20, (int)y - 30, (int)drawX + 20, (int)y + 30);

    setfillcolor(RGB(150, 150, 150));
    solidcircle((int)drawX, (int)y - 40, 20);
    setfillcolor(RED);
    solidcircle((int)drawX - 8, (int)y - 40, 4);
    solidcircle((int)drawX + 8, (int)y - 40, 4);

    // 路障
    setfillcolor(RGB(255, 140, 0));
    solidrectangle((int)drawX - 15, (int)y - 65, (int)drawX + 15, (int)y - 40);
    solidrectangle((int)drawX - 10, (int)y - 75, (int)drawX + 10, (int)y - 65);

    if (isEating) {
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        outtextxy((int)drawX - 15, (int)y + 40, _T("啃食中"));
    }
}

// ==============================================
// BucketZombie 铁桶僵尸完整实现
// ==============================================
BucketZombie::BucketZombie(int row)
    : Zombie(row, (float)WINDOW_WIDTH + 120.0f, BUCKET_ZOMBIE_HP, BUCKET_ZOMBIE_SPEED, BUCKET_ZOMBIE_DAMAGE, 1.0f),
    walkAnimation({ RES_ZOMBIE_BUCKET }, ANIM_ZOMBIE_WALK_INTERVAL, true),
    wasEatingLastFrame(false) {
}

void BucketZombie::update(float deltaTime) {
    Zombie::update(deltaTime);

    if (isEating != wasEatingLastFrame) {
        if (isEating) {
            walkAnimation.setClip({ RES_ZOMBIE_BUCKET_ATTACK }, ANIM_ZOMBIE_ATTACK_INTERVAL, false, true);
        }
        else {
            walkAnimation.setClip({ RES_ZOMBIE_BUCKET }, ANIM_ZOMBIE_WALK_INTERVAL, true, true);
        }
        wasEatingLastFrame = isEating;
    }

    if (!isEating || !walkAnimation.isFinished()) {
        walkAnimation.update(deltaTime);
    }
    if (isEating) return;
    x -= walkSpeed * deltaTime;
    if (x < 0) alive = false;
}

void BucketZombie::draw() {
    float drawX = x + hurtKnockbackOffsetX;
    float walkOffsetY = isEating ? 0.0f : sinf(x * 0.16f) * 2.0f;
    float drawY = y + walkOffsetY;
    ResID renderId = walkAnimation.currentFrame();
    const int halfW = ZOMBIE_RENDER_WIDTH / 2;
    const int halfH = ZOMBIE_RENDER_HEIGHT / 2;
    IMAGE* img = ResManager::getInstance().getImage(renderId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - halfW, (int)drawY - halfH, renderId);
        if (hurtLightIntensity > 0.0f) {
            if (hurtFlashIsIce) setlinecolor(RGB(170, 220, 255));
            else setlinecolor(WHITE);
            rectangle((int)drawX - halfW + 6, (int)drawY - halfH + 8, (int)drawX + halfW - 6, (int)drawY + halfH - 4);
        }
        return;
    }
    // 后备绘制
    if (isSlowed) {
        setfillcolor(RGB(100, 149, 237));
    }
    else {
        setfillcolor(RGB(100, 100, 100));
    }
    solidrectangle((int)drawX - 20, (int)y - 30, (int)drawX + 20, (int)y + 30);

    setfillcolor(RGB(150, 150, 150));
    solidcircle((int)drawX, (int)y - 40, 20);
    setfillcolor(RED);
    solidcircle((int)drawX - 8, (int)y - 40, 4);
    solidcircle((int)drawX + 8, (int)y - 40, 4);

    // 铁桶
    setfillcolor(RGB(105, 105, 105));
    solidcircle((int)drawX, (int)y - 55, 18);
    solidrectangle((int)drawX - 18, (int)y - 40, (int)drawX + 18, (int)y - 55);

    if (isEating) {
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        outtextxy((int)drawX - 15, (int)y + 40, _T("啃食中"));
    }
}