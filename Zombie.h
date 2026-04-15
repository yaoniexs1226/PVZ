#pragma once
#include "GameObject.h"
#include "GlobalConst.h"
#include "AnimationPlayer.h"

class Zombie : public GameObject {
protected:
    float walkSpeed;
    float normalSpeed;    // 保存正常速度，减速结束后恢复
    int attackDamage;
    float attackCD;
    float attackTimer;
    bool isEating;
    int gridRow;
    float slowTimer;      // 减速剩余时间
    bool isSlowed;        // 是否处于减速状态
    float hurtFlashTimer; // 受击闪白剩余时间
    bool hurtFlashIsIce; // 受击闪光类型：普通/冰冻
    float hurtLightIntensity; // 命中提亮强度
    float eatingReleaseBufferTimer; // 啃食状态释放缓冲计时
    float hurtKnockbackOffsetX; // 受击视觉击退位移
    float hurtKnockbackVelocityX; // 受击视觉击退速度
public:
    Zombie(int row, float initX, int initHp, float initSpeed, int initDamage, float initAttackCD);
    virtual ~Zombie() = default;

    void update(float deltaTime) override;
    void draw() override;
    RECT getCollisionRect() const override;

    int getGridRow() const;
    void setEating(bool eating); // 只留声明，实现写在cpp里，避免重复定义
    bool getIsEating() const { return isEating; }
    int getAttackDamage() const { return attackDamage; }
    float getAttackCD() const { return attackCD; }
    float& getAttackTimer() { return attackTimer; }

    // 减速相关接口
    void applySlow(float duration, float factor);
    bool getIsSlowed() const { return isSlowed; }
    void triggerHurtFlash(bool isIceHit = false);
    void triggerHitImpact(float impulseScale = 1.0f);
    bool isInHurtFlash() const { return hurtFlashTimer > 0.0f; }
};

// 普通僵尸
class NormalZombie : public Zombie {
private:
    AnimationPlayer walkAnimation;
    bool wasEatingLastFrame;
public:
    NormalZombie(int row);
    void update(float deltaTime) override;
    void draw() override;
};

// 【新增】路障僵尸
class ConeZombie : public Zombie {
private:
    AnimationPlayer walkAnimation;
    bool wasEatingLastFrame;
public:
    ConeZombie(int row);
    void update(float deltaTime) override;
    void draw() override;
};

// 【新增】铁桶僵尸
class BucketZombie : public Zombie {
private:
    AnimationPlayer walkAnimation;
    bool wasEatingLastFrame;
public:
    BucketZombie(int row);
    void update(float deltaTime) override;
    void draw() override;
};