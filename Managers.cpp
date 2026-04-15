#include "Managers.h"
#include "Bullet.h"
#include "AudioManager.h"
#include "Game.h"
#include "GlobalConst.h"
#include "Plant.h"
#include "Zombie.h"
#include <iostream>

using namespace std;

bool CollisionManager::checkCollision(const RECT& r1, const RECT& r2) {
    return !(r1.right < r2.left || r1.left > r2.right || r1.bottom < r2.top || r1.top > r2.bottom);
}

void CollisionManager::processAllCollisions(
    const vector<unique_ptr<Bullet>>& bullets,
    vector<unique_ptr<Zombie>>& zombies,
    vector<unique_ptr<Plant>>& plants,
    float deltaTime
) {
    // 1. 子弹打僵尸
    for (const auto& bullet : bullets) {
        if (!bullet->isAlive()) continue;
        for (const auto& zombie : zombies) {
            if (!zombie->isAlive()) continue;

            if (checkCollision(bullet->getCollisionRect(), zombie->getCollisionRect())) {
                bullet->takeDamage(1);
                zombie->takeDamage(bullet->getDamage());
                zombie->triggerHurtFlash(bullet->isIce());
                zombie->triggerHitImpact(bullet->isIce() ? 1.2f : 1.0f);

                if (bullet->isIce()) {
                    zombie->applySlow(ZOMBIE_SLOW_DURATION, ZOMBIE_SLOW_FACTOR);
                    AudioManager::getInstance().playSfx(SfxID::BULLET_ICE_HIT);
                    cout << "寒冰子弹击中！僵尸减速" << endl;
                }
                else {
                    AudioManager::getInstance().playSfx(SfxID::BULLET_HIT);
                }
                cout << "击中僵尸！剩余血量: " << zombie->getHp() << endl;
                break;
            }
        }
    }

    // 2. 僵尸碰植物 + 啃食逻辑
    for (const auto& zombie : zombies) {
        if (!zombie->isAlive()) continue;
        bool hasPlantInFront = false;

        for (const auto& plant : plants) {
            if (!plant->isAlive()) continue;
            if (plant->getGridRow() != zombie->getGridRow()) continue;

            if (checkCollision(zombie->getCollisionRect(), plant->getCollisionRect())) {
                hasPlantInFront = true;
                zombie->setEating(true);

                zombie->getAttackTimer() += deltaTime;
                if (zombie->getAttackTimer() >= zombie->getAttackCD()) {
                    zombie->getAttackTimer() = 0.0f;
                    plant->takeDamage(zombie->getAttackDamage());
                    plant->triggerHurtFeedback();
                    AudioManager::getInstance().playSfx(SfxID::ZOMBIE_BITE);
                    cout << "僵尸啃食植物！植物剩余血量: " << plant->getHp() << endl;
                }
                break;
            }
        }

        if (!hasPlantInFront) {
            zombie->setEating(false);
        }
    }
}

SunManager::SunManager() : currentSun(50) {}

void SunManager::addSun(int value) { currentSun += value; }

bool SunManager::spendSun(int cost) {
    if (currentSun >= cost) {
        currentSun -= cost;
        return true;
    }
    return false;
}

int SunManager::getCurrentSun() const { return currentSun; }

WaveManager::WaveManager()
    : currentWave(1),
    zombiesToSpawnThisWave(ZOMBIES_PER_WAVE_BASE),
    zombiesSpawnedThisWave(0),
    spawnTimer(0.0f),
    waveIntervalTimer(0.0f),
    isWaitingForNextWave(false),
    gameStartTimer(GAME_START_DELAY),
    isGameStarted(false) {}

void WaveManager::update(float deltaTime) {
    if (!isGameStarted) {
        gameStartTimer -= deltaTime;
        if (gameStartTimer <= 0) {
            isGameStarted = true;
            cout << "开局等待结束，游戏正式开始！" << endl;
        }
        return;
    }

    if (isWaitingForNextWave) {
        waveIntervalTimer -= deltaTime;
        if (waveIntervalTimer <= 0) {
            isWaitingForNextWave = false;
            currentWave++;
            zombiesToSpawnThisWave = ZOMBIES_PER_WAVE_BASE + (currentWave - 1) * ZOMBIES_PER_WAVE_INCREMENT;
            zombiesSpawnedThisWave = 0;
            _tprintf(_T("第 %d 波开始！\n"), currentWave);
        }
        return;
    }

    if (zombiesSpawnedThisWave < zombiesToSpawnThisWave) {
        spawnTimer -= deltaTime;
        if (spawnTimer <= 0) {
            spawnTimer = ZOMBIE_SPAWN_CD;
            int randomRow = rand() % GRID_ROW_COUNT;
            int randomType = rand() % 3;

            if (randomType == 0) {
                Game::getInstance().addZombie(make_unique<NormalZombie>(randomRow));
            }
            else if (randomType == 1) {
                Game::getInstance().addZombie(make_unique<ConeZombie>(randomRow));
            }
            else {
                Game::getInstance().addZombie(make_unique<BucketZombie>(randomRow));
            }

            zombiesSpawnedThisWave++;
            cout << "生成了第 " << zombiesSpawnedThisWave << " 只僵尸" << endl;
        }
    }

    if (zombiesSpawnedThisWave >= zombiesToSpawnThisWave && currentWave < TOTAL_WAVES) {
        if (!isWaitingForNextWave) {
            isWaitingForNextWave = true;
            waveIntervalTimer = WAVE_INTERVAL;
            _tprintf(_T("第 %d 波结束！准备下一波...\n"), currentWave);
        }
    }
}

int WaveManager::getCurrentWave() const { return currentWave; }

bool WaveManager::isAllWavesComplete() const {
    return currentWave >= TOTAL_WAVES && zombiesSpawnedThisWave >= zombiesToSpawnThisWave;
}

void WaveManager::reset() {
    currentWave = 1;
    zombiesToSpawnThisWave = ZOMBIES_PER_WAVE_BASE;
    zombiesSpawnedThisWave = 0;
    spawnTimer = 0.0f;
    waveIntervalTimer = 0.0f;
    isWaitingForNextWave = false;
    gameStartTimer = GAME_START_DELAY;
    isGameStarted = false;
}
