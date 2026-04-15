#include "Plant.h"
#include "Bullet.h"
#include "Game.h"
#include "Sun.h"
#include "Zombie.h"
#include "AudioManager.h"
#include "GlobalConst.h"
#include "ResManager.h"
#include <graphics.h>
#include <iostream>
#include <cmath>
#include <memory>
using namespace std;

namespace {
float randomRange(float minV, float maxV) {
    float t = (float)rand() / (float)RAND_MAX;
    return minV + (maxV - minV) * t;
}
}
// --- Plant 基类实现 ---
Plant::Plant(int row, int col, int initHp, int initCost, float initCD)
    : GameObject(
        (float)PLANT_LAWN_LEFT + (col + 0.5f) * ((float)(PLANT_LAWN_RIGHT - PLANT_LAWN_LEFT) / (float)PLANT_GRID_COL_COUNT),
        (float)PLANT_LAWN_TOP + (row + 0.5f) * ((float)(PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP) / (float)GRID_ROW_COUNT),
        initHp
    ), gridRow(row), gridCol(col), cost(initCost), shootCD(initCD), shootTimer(0.0f),
    hurtFlashTimer(0.0f), hurtShakeTimer(0.0f), hurtShakePhase(0.0f) {
}

void Plant::update(float deltaTime) {
    shootTimer += deltaTime;
    if (hurtFlashTimer > 0.0f) {
        hurtFlashTimer -= deltaTime;
        if (hurtFlashTimer < 0.0f) {
            hurtFlashTimer = 0.0f;
        }
    }
    if (hurtShakeTimer > 0.0f) {
        hurtShakeTimer -= deltaTime;
        hurtShakePhase += deltaTime * PLANT_HURT_SHAKE_FREQ;
        if (hurtShakeTimer < 0.0f) {
            hurtShakeTimer = 0.0f;
        }
    }
}

void Plant::draw() {}

int Plant::getGridRow() const { return gridRow; }
int Plant::getGridCol() const { return gridCol; }

float Plant::getRenderOffsetX() const {
    if (hurtShakeTimer <= 0.0f) {
        return 0.0f;
    }
    return sinf(hurtShakePhase) * PLANT_HURT_SHAKE_AMPLITUDE;
}

void Plant::triggerHurtFeedback() {
    hurtFlashTimer = PLANT_HURT_FLASH_DURATION;
    hurtShakeTimer = PLANT_HURT_SHAKE_DURATION;
    hurtShakePhase = 0.0f;
}

// --- Peashooter 豌豆射手实现 ---
Peashooter::Peashooter(int row, int col)
    : Plant(row, col, 100, PEA_SHOOTER_COST, PEA_SHOOTER_CD),
    animation({ RES_PEASHOOTER, RES_PEASHOOTER_STATIC }, ANIM_PLANT_IDLE_INTERVAL, true),
    attackAnimTimer(0.0f),
    attackClipActive(false) {
}

void Peashooter::update(float deltaTime) {
    Plant::update(deltaTime);

    if (attackClipActive) {
        attackAnimTimer -= deltaTime;
        if (attackAnimTimer <= 0.0f) {
            attackClipActive = false;
            animation.setClip({ RES_PEASHOOTER, RES_PEASHOOTER_STATIC }, ANIM_PLANT_IDLE_INTERVAL, true, true);
        }
    }

    animation.update(deltaTime);
    if (shootTimer >= shootCD) {
        shootTimer = 0.0f;
        attackClipActive = true;
        attackAnimTimer = ANIM_PLANT_ATTACK_CLIP_DURATION;
        animation.setClip({ RES_PEASHOOTER_STATIC, RES_PEASHOOTER }, ANIM_PLANT_ATTACK_INTERVAL, false, true);
        // 发射子弹
        Game::getInstance().addBullet(std::make_unique<Bullet>(x + 20, y));
    }
}

void Peashooter::draw() {
    float drawX = x + getRenderOffsetX();
    ResID frameId = animation.currentFrame();
    IMAGE* img = ResManager::getInstance().getImage(frameId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        if (isInHurtFlash()) {
            setlinecolor(WHITE);
            rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
        }
    }
    else {
        // 图片加载失败，用原来的简单绘制作为后备方案
        setfillcolor(GREEN);
        solidcircle((int)drawX, (int)y, 30);
        setfillcolor(BLUE);
        solidcircle((int)drawX + 20, (int)y, 10);
    }
}

// ==============================================
// 【新增】Sunflower 向日葵实现
// ==============================================
Sunflower::Sunflower(int row, int col)
    : Plant(row, col, 80, 50, randomRange(10.0f, 12.0f)),
    animation({ RES_SUNFLOWER, RES_SUNFLOWER_STATIC }, ANIM_PLANT_IDLE_INTERVAL) {
    // 向日葵：每 10~12 秒产一个阳光
}

void Sunflower::update(float deltaTime) {
    Plant::update(deltaTime);
    animation.update(deltaTime);
    // 冷却到了，生产阳光
    if (shootTimer >= shootCD) {
        shootTimer = 0.0f;
        shootCD = randomRange(10.0f, 12.0f);
        // 阳光的初始位置：向日葵中心，下落目标位置是向日葵下方一点
        float sunX = x;
        float sunInitY = y - 20;
        float sunTargetY = y + 10;
        // 往游戏里添加阳光
        Game::getInstance().addSun(std::make_unique<Sun>(sunX, sunInitY, sunTargetY));
        cout << "向日葵生产了阳光！" << endl;
    }
}

void Sunflower::draw() {
    float drawX = x + getRenderOffsetX();
    ResID frameId = animation.currentFrame();
    IMAGE* img = ResManager::getInstance().getImage(frameId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        if (isInHurtFlash()) {
            setlinecolor(WHITE);
            rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
        }
    }
    else {
        // 后备绘制代码（原来的圆形绘制）
        setfillcolor(YELLOW);
        solidcircle((int)drawX, (int)y, 30);
        setfillcolor(BROWN);
        solidcircle((int)drawX, (int)y, 10);
    }
}

// ==============================================
// Wallnut 坚果墙实现
// ==============================================
Wallnut::Wallnut(int row, int col)
    : Plant(row, col, WALLNUT_HP, WALLNUT_COST, WALLNUT_CD),
    animation({ RES_WALLNUT, RES_WALLNUT_DMG1 }, ANIM_PLANT_IDLE_INTERVAL * 1.8f),
    damageVisualStage(0) {
    // 坚果墙：高血量，不攻击，纯防御
}

void Wallnut::update(float deltaTime) {
    Plant::update(deltaTime);
    animation.update(deltaTime);

    int currentStage = 0;
    if (hp <= WALLNUT_HP / 3) currentStage = 2;
    else if (hp <= (WALLNUT_HP * 2) / 3) currentStage = 1;

    if (currentStage > damageVisualStage) {
        triggerHurtFeedback(); // 跨阈值时再强化一次反馈，突出破损阶段变化
        damageVisualStage = currentStage;
    }
}

void Wallnut::draw() {
    float drawX = x + getRenderOffsetX();
    ResID frameId = animation.currentFrame();
    if (hp < WALLNUT_HP / 3) {
        frameId = RES_WALLNUT_DMG2;
    }
    IMAGE* img = ResManager::getInstance().getImage(frameId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        if (isInHurtFlash()) {
            setlinecolor(WHITE);
            rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
        }
    }
    else {
        // 后备绘制代码
        setfillcolor(RGB(139, 69, 19));
        solidrectangle((int)drawX - 30, (int)y - 30, (int)drawX + 30, (int)y + 30);
    }
}

// ==============================================
// SnowPea 寒冰射手实现
// ==============================================
SnowPea::SnowPea(int row, int col)
    : Plant(row, col, 100, SNOWPEA_COST, SNOWPEA_CD),
    animation({ RES_SNOWPEA, RES_SNOWPEA_STATIC }, ANIM_PLANT_IDLE_INTERVAL, true),
    attackAnimTimer(0.0f),
    attackClipActive(false) {
    // 寒冰射手：血量100，价格175阳光，发射间隔和豌豆射手一致
}

void SnowPea::update(float deltaTime) {
    Plant::update(deltaTime);

    if (attackClipActive) {
        attackAnimTimer -= deltaTime;
        if (attackAnimTimer <= 0.0f) {
            attackClipActive = false;
            animation.setClip({ RES_SNOWPEA, RES_SNOWPEA_STATIC }, ANIM_PLANT_IDLE_INTERVAL, true, true);
        }
    }

    animation.update(deltaTime);
    if (shootTimer >= shootCD) {
        shootTimer = 0.0f;
        attackClipActive = true;
        attackAnimTimer = ANIM_PLANT_ATTACK_CLIP_DURATION;
        animation.setClip({ RES_SNOWPEA_STATIC, RES_SNOWPEA }, ANIM_PLANT_ATTACK_INTERVAL, false, true);
        // 【核心】发射寒冰子弹，最后一个参数传true
        Game::getInstance().addBullet(std::make_unique<Bullet>(x + 20, y, 20, true));
    }
}

void SnowPea::draw() {
    float drawX = x + getRenderOffsetX();
    ResID frameId = animation.currentFrame();
    IMAGE* img = ResManager::getInstance().getImage(frameId);
    if (img) {
        ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        if (isInHurtFlash()) {
            setlinecolor(WHITE);
            rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
        }
    }
    else {
        // 后备绘制代码
        setfillcolor(RGB(135, 206, 250));
        solidcircle((int)drawX, (int)y, 30);
        setfillcolor(BLUE);
        solidcircle((int)drawX + 20, (int)y, 10);
    }
}

// ==============================================
// CherryBomb 樱桃炸弹完整实现
// ==============================================
CherryBomb::CherryBomb(int row, int col)
    : Plant(row, col, 1, CHERRYBOMB_COST, CHERRYBOMB_CD),
    idleAnimation({ RES_CHERRYBOMB, RES_CHERRYBOMB }, ANIM_PLANT_IDLE_INTERVAL, true),
    explosionAnimation({ RES_BOOM, RES_BOOM, RES_BOOM }, ANIM_EXPLOSION_INTERVAL, false),
    explosionTimer(CHERRYBOMB_EXPLOSION_DELAY),
    isExploding(false),
    explosionRadius(0.0f) {
}

void CherryBomb::update(float deltaTime) {
    Plant::update(deltaTime);
    if (!isExploding) {
        idleAnimation.update(deltaTime);
    }
    else {
        explosionAnimation.update(deltaTime);
    }

    // 第一阶段：倒计时，还没爆炸
    if (!isExploding) {
        explosionTimer -= deltaTime;
        // 倒计时结束，触发爆炸
        if (explosionTimer <= 0) {
            isExploding = true;
            explosionAnimation.reset();
            AudioManager::getInstance().playSfx(SfxID::CHERRY_EXPLODE);

            // ======================
            // 核心：范围爆炸伤害
            // ======================
            // 1. 获取全局游戏实例里的所有僵尸
            auto& allZombies = Game::getInstance().getZombies();

            // 2. 遍历所有僵尸，判断是否在爆炸范围内
            for (const auto& zombie : allZombies) {
                if (!zombie->isAlive()) continue; // 跳过已经死的僵尸

                // 计算僵尸到樱桃炸弹的距离
                float dx = zombie->getX() - x;
                float dy = zombie->getY() - y;
                float distance = sqrt(dx * dx + dy * dy);

                // 距离小于爆炸半径，就造成伤害
                if (distance <= CHERRYBOMB_EXPLOSION_RADIUS) {
                    zombie->takeDamage(CHERRYBOMB_DAMAGE);
                }
            }
        }
    }
    // 第二阶段：播放爆炸动画，动画结束后自己消失
    else {
        // 爆炸圆形扩散
        explosionRadius += 300.0f * deltaTime;
        // 爆炸动画结束后再清理，保证转场完整
        if (explosionAnimation.isFinished() || explosionRadius >= CHERRYBOMB_EXPLOSION_RADIUS) {
            takeDamage(1);
        }
    }
}

void CherryBomb::draw() {
    float drawX = x + getRenderOffsetX();
    if (!isExploding) {
        ResID frameId = idleAnimation.currentFrame();
        IMAGE* img = ResManager::getInstance().getImage(frameId);
        if (img) {
            ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
            if (isInHurtFlash()) {
                setlinecolor(WHITE);
                rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
            }
        }
    }
    else {
        ResID frameId = explosionAnimation.currentFrame();
        IMAGE* img = ResManager::getInstance().getImage(frameId);
        if (img) {
            ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        }
    }
}

// ==============================================
// PotatoMine 土豆地雷完整实现（修复版）
// ==============================================
PotatoMine::PotatoMine(int row, int col)
    : Plant(row, col, 1, POTATOMINE_COST, POTATOMINE_CD), // 血量直接设为1，爆炸后直接死亡
    idleAnimation({ RES_POTATOMINE, RES_POTATOMINE }, ANIM_PLANT_IDLE_INTERVAL, true),
    armedAnimation({ RES_POTATOMINE_ARMED, RES_POTATOMINE_ARMED }, ANIM_PLANT_IDLE_INTERVAL, true),
    explosionAnimation({ RES_POTATOMINE_BOMB, RES_POTATOMINE_BOMB, RES_POTATOMINE_BOMB }, ANIM_EXPLOSION_INTERVAL, false),
    activateTimer(POTATOMINE_ACTIVATE_DELAY),
    isActivated(false),
    isExploding(false),
    explosionRadius(0.0f) {
}

void PotatoMine::update(float deltaTime) {
    Plant::update(deltaTime);
    if (isExploding) {
        explosionAnimation.update(deltaTime);
    }
    else if (isActivated) {
        armedAnimation.update(deltaTime);
    }
    else {
        idleAnimation.update(deltaTime);
    }

    // 【第一优先级】如果正在爆炸，只处理动画，不处理其他逻辑
    if (isExploding) {
        // 动画增长：速度适中
        explosionRadius += 250.0f * deltaTime;

        // 动画结束后再清理，保持前摇-爆炸-结束完整流程
        if (explosionAnimation.isFinished() || explosionRadius >= POTATOMINE_ANIMATION_RADIUS) {
            alive = false; // 直接设置为死亡，确保一定会消失
        }
        return;
    }

    // 第二阶段：未激活，倒计时埋土
    if (!isActivated) {
        activateTimer -= deltaTime;
        if (activateTimer <= 0) {
            isActivated = true;
            armedAnimation.reset();
            cout << "土豆地雷激活完成！" << endl;
        }
        return;
    }

    // 第三阶段：已激活，检测是否有僵尸踩到
    auto& allZombies = Game::getInstance().getZombies();
    for (const auto& zombie : allZombies) {
        if (!zombie->isAlive()) continue;

        // 计算僵尸到土豆地雷的距离
        float dx = zombie->getX() - x;
        float dy = zombie->getY() - y;
        float distanceSq = dx * dx + dy * dy; // 用距离平方，避免开根号，效率更高

        // 僵尸进入爆炸范围
        if (distanceSq <= POTATOMINE_EXPLOSION_RADIUS * POTATOMINE_EXPLOSION_RADIUS) {
            isExploding = true;
            explosionRadius = 0.0f; // 确保动画从0开始
            explosionAnimation.reset();
            AudioManager::getInstance().playSfx(SfxID::POTATO_EXPLODE);
            cout << "土豆地雷爆炸！" << endl;

            // 对范围内所有僵尸造成秒杀伤害
            for (const auto& targetZombie : allZombies) {
                if (!targetZombie->isAlive()) continue;
                float targetDx = targetZombie->getX() - x;
                float targetDy = targetZombie->getY() - y;
                float targetDistanceSq = targetDx * targetDx + targetDy * targetDy;

                if (targetDistanceSq <= POTATOMINE_EXPLOSION_RADIUS * POTATOMINE_EXPLOSION_RADIUS) {
                    targetZombie->takeDamage(POTATOMINE_DAMAGE);
                }
            }
            break;
        }
    }
}

void PotatoMine::draw() {
    float drawX = x + getRenderOffsetX();
    if (isExploding) {
        ResID frameId = explosionAnimation.currentFrame();
        IMAGE* img = ResManager::getInstance().getImage(frameId);
        if (img) {
            ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
        }
        return;
    }

    if (!isActivated) {
        ResID frameId = idleAnimation.currentFrame();
        IMAGE* img = ResManager::getInstance().getImage(frameId);
        if (img) {
            ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
            if (isInHurtFlash()) {
                setlinecolor(WHITE);
                rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
            }
        }
    }
    else {
        ResID frameId = armedAnimation.currentFrame();
        IMAGE* img = ResManager::getInstance().getImage(frameId);
        if (img) {
            ResManager::drawTransparentImage((int)drawX - CELL_SIZE / 2, (int)y - CELL_SIZE / 2, frameId);
            if (isInHurtFlash()) {
                setlinecolor(WHITE);
                rectangle((int)drawX - 26, (int)y - 26, (int)drawX + 26, (int)y + 26);
            }
        }
    }
}