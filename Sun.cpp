#include "Sun.h"
#include "GlobalConst.h"
#include "ResManager.h"
#include <graphics.h>
#include <cmath>

Sun::Sun(float initX, float initY, float targetY, int value)
    : GameObject(initX, initY, 1), sunValue(value), lifeTimer(10.0f), fallSpeed(60.0f), targetY(targetY),
    state(SUN_FALLING), collectTargetX(0.0f), collectTargetY(0.0f), collectSpeed(640.0f), rewardReady(false) {
}

void Sun::update(float deltaTime) {
    if (state == SUN_COLLECTING) {
        float dx = collectTargetX - x;
        float dy = collectTargetY - y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist <= 8.0f) {
            x = collectTargetX;
            y = collectTargetY;
            state = SUN_COLLECTED;
            rewardReady = true;
        }
        else if (dist > 0.001f) {
            float step = collectSpeed * deltaTime;
            if (step > dist) step = dist;
            x += dx / dist * step;
            y += dy / dist * step;
        }
        return;
    }

    if (state == SUN_FALLING) {
        // 阳光下落逻辑：还没落到目标位置就继续下落
        if (y < targetY) {
            y += fallSpeed * deltaTime;
        }

        // 自动消失计时
        lifeTimer -= deltaTime;
        if (lifeTimer <= 0) {
            alive = false;
        }
    }
}

void Sun::draw() {
    IMAGE* img = ResManager::getInstance().getImage(RES_SUN);
    if (img) {
        ResManager::drawTransparentImage((int)x - 20, (int)y - 20, RES_SUN);
        return;
    }

    // 后备绘制
    setfillcolor(YELLOW);
    solidcircle((int)x, (int)y, 18);
    setfillcolor(WHITE);
    solidcircle((int)x - 6, (int)y - 6, 6);

    // 显示阳光数值
    settextcolor(BLACK);
    setbkmode(TRANSPARENT);
    settextstyle(14, 0, _T("宋体"));
    outtextxy((int)x - 10, (int)y - 7, _T("50"));
}

// 检测鼠标是否点击到阳光
bool Sun::isClickOnSun(int mouseX, int mouseY) const {
    if (state != SUN_FALLING) {
        return false;
    }
    // 计算鼠标到阳光中心的距离，小于半径就算点击到
    float dx = mouseX - x;
    float dy = mouseY - y;
    return dx * dx + dy * dy <= 18 * 18;
}

int Sun::getSunValue() const {
    return sunValue;
}

void Sun::startCollecting(float targetX, float targetYValue) {
    if (state != SUN_FALLING) {
        return;
    }
    state = SUN_COLLECTING;
    collectTargetX = targetX;
    collectTargetY = targetYValue;
}

bool Sun::isCollecting() const {
    return state == SUN_COLLECTING;
}

bool Sun::consumeCollectReward() {
    if (!rewardReady) {
        return false;
    }
    rewardReady = false;
    alive = false;
    return true;
}