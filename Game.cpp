#include "Game.h"
#include "Plant.h"
#include "Zombie.h"
#include "Bullet.h"
#include "Sun.h"
#include "PlantFactory.h"
#include "AudioManager.h"
#include "GlobalConst.h"
#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <memory>

// 【新增】定义RGBA宏，解决标识符找不到的错误
#define RGBA(r,g,b,a) ((COLORREF)(((BYTE)(r)|((WORD)((BYTE)(g))<<8))|(((DWORD)(BYTE)(b))<<16)|(((DWORD)(BYTE)(a))<<24)))

// 兜底定义：避免IDE缓存/索引异常导致常量未识别
#ifndef ROW_CELL_HEIGHT
#define ROW_CELL_HEIGHT CELL_SIZE
#endif
#ifndef PLANTABLE_COL_START
#define PLANTABLE_COL_START 1
#endif
#ifndef PLANTABLE_COL_END
#define PLANTABLE_COL_END (GRID_COL_COUNT - 2)
#endif

// 屏蔽警告
#pragma warning(disable:28159)

using namespace std;

static ResID getPlantCardIconResID(PlantType type) {
    switch (type) {
    case PLANT_PEASHOOTER: return RES_CARD_ICON_PEASHOOTER;
    case PLANT_SUNFLOWER: return RES_CARD_ICON_SUNFLOWER;
    case PLANT_WALLNUT: return RES_CARD_ICON_WALLNUT;
    case PLANT_SNOWPEA: return RES_CARD_ICON_SNOWPEA;
    case PLANT_CHERRYBOMB: return RES_CARD_ICON_CHERRYBOMB;
    case PLANT_POTATOMINE: return RES_CARD_ICON_POTATOMINE;
    default: return RES_CARD_ICON_PEASHOOTER;
    }
}

static ResID getPlantGhostPreviewResID(PlantType type) {
    switch (type) {
    case PLANT_PEASHOOTER: return RES_PEASHOOTER_STATIC;
    case PLANT_SUNFLOWER: return RES_SUNFLOWER_STATIC;
    case PLANT_WALLNUT: return RES_WALLNUT;
    case PLANT_SNOWPEA: return RES_SNOWPEA_STATIC;
    case PLANT_CHERRYBOMB: return RES_CHERRYBOMB;
    case PLANT_POTATOMINE: return RES_POTATOMINE;
    default: return RES_PEASHOOTER_STATIC;
    }
}

// --- Game 构造与单例 ---
Game::Game() : window(nullptr), gameState(GAME_PLAYING), deltaTime(0.0f), selectedPlant(PLANT_NONE),
isShovelMode(false), ghostMouseX(0), ghostMouseY(0), isShowingGhost(false), skySunSpawnTimer(0.0f) {
    // 【必须加这一行】游戏启动时，先加载所有资源
    ResManager::getInstance().loadAllResources();
    initgraph(WINDOW_WIDTH, WINDOW_HEIGHT);
    BeginBatchDraw();
    window = GetHWnd();
    lastFrameTime = GetTickCount();
    srand((unsigned int)GetTickCount());
    resetSkySunSpawnTimer();
    initPlantCards();
    AudioManager::getInstance().initialize();
    AudioManager::getInstance().playBgm(BgmID::MAIN_BATTLE, true);
}

Game& Game::getInstance() {
    static Game instance;
    return instance;
}

Game::~Game() {
    AudioManager::getInstance().stopBgm();
    plants.clear();
    zombies.clear();
    EndBatchDraw();
    closegraph();
}

// --- Game 实体添加 ---
void Game::addBullet(std::unique_ptr<Bullet> bullet) { bullets.push_back(std::move(bullet)); }
void Game::addPlant(std::unique_ptr<Plant> plant) { plants.push_back(std::move(plant)); }
void Game::addZombie(std::unique_ptr<Zombie> zombie) { zombies.push_back(std::move(zombie)); }
void Game::addSun(std::unique_ptr<Sun> sun) { suns.push_back(std::move(sun)); }

SunManager& Game::getSunManager() { return sunManager; }
WaveManager& Game::getWaveManager() { return waveManager; }

const vector<unique_ptr<Plant>>& Game::getPlants() const { return plants; }
const vector<unique_ptr<Zombie>>& Game::getZombies() const { return zombies; }
const vector<unique_ptr<Bullet>>& Game::getBullets() const { return bullets; }

// --- Game 主循环 ---
void Game::run() {
    while (IsWindow(window)) {
        DWORD currentTime = GetTickCount();
        deltaTime = (currentTime - lastFrameTime) / 1000.0f;
        lastFrameTime = currentTime;

        processInput();
        updateLogic();
        renderFrame();

        Sleep(1);
    }
}

// --- Game 输入处理 ---
void Game::processInput() {
    ExMessage msg;
    while (peekmessage(&msg, EM_MOUSE | EM_KEY)) {
        if (msg.message == WM_CLOSE) {
            DestroyWindow(window);
            return;
        }

        if (msg.message == WM_KEYDOWN) {
            handleGlobalKeyEvent(msg);
        }

        if (msg.message == WM_MOUSEMOVE) {
            ghostMouseX = msg.x;
            ghostMouseY = msg.y;
            isShowingGhost = (selectedPlant != PLANT_NONE && !isShovelMode);
        }

        if (gameState != GAME_PLAYING) {
            continue;
        }

        if (msg.message == WM_LBUTTONDOWN) {
            handleGameplayLeftClick(msg.x, msg.y);
        }
    }
}

void Game::handleGlobalKeyEvent(const ExMessage& msg) {
    if (msg.vkcode == 'P') {
        if (gameState == GAME_PLAYING) {
            gameState = GAME_PAUSE;
            AudioManager::getInstance().pauseBgm();
            cout << "游戏暂停" << endl;
        }
        else if (gameState == GAME_PAUSE) {
            gameState = GAME_PLAYING;
            AudioManager::getInstance().resumeBgm();
            cout << "游戏继续" << endl;
        }
    }

    if (msg.vkcode == 'R') {
        resetGame();
        cout << "游戏重新开始" << endl;
    }

    if (msg.vkcode == 'M') {
        AudioManager::getInstance().toggleMuted();
        cout << (AudioManager::getInstance().isMuted() ? "音频静音" : "音频恢复") << endl;
    }

    if (msg.vkcode == VK_OEM_4) { // [
        float current = AudioManager::getInstance().getMasterVolume();
        AudioManager::getInstance().setMasterVolume(current - 0.05f);
        cout << "主音量: " << (int)(AudioManager::getInstance().getMasterVolume() * 100.0f) << "%" << endl;
    }

    if (msg.vkcode == VK_OEM_6) { // ]
        float current = AudioManager::getInstance().getMasterVolume();
        AudioManager::getInstance().setMasterVolume(current + 0.05f);
        cout << "主音量: " << (int)(AudioManager::getInstance().getMasterVolume() * 100.0f) << "%" << endl;
    }

    // BGM 独立音量：- / =
    if (msg.vkcode == VK_OEM_MINUS) {
        float current = AudioManager::getInstance().getBgmVolume();
        AudioManager::getInstance().setBgmVolume(current - 0.05f);
        cout << "BGM音量: " << (int)(AudioManager::getInstance().getBgmVolume() * 100.0f) << "%" << endl;
    }
    if (msg.vkcode == VK_OEM_PLUS) {
        float current = AudioManager::getInstance().getBgmVolume();
        AudioManager::getInstance().setBgmVolume(current + 0.05f);
        cout << "BGM音量: " << (int)(AudioManager::getInstance().getBgmVolume() * 100.0f) << "%" << endl;
    }

    // SFX 独立音量：, / .
    if (msg.vkcode == VK_OEM_COMMA) {
        float current = AudioManager::getInstance().getSfxVolume();
        AudioManager::getInstance().setSfxVolume(current - 0.05f);
        cout << "SFX音量: " << (int)(AudioManager::getInstance().getSfxVolume() * 100.0f) << "%" << endl;
    }
    if (msg.vkcode == VK_OEM_PERIOD) {
        float current = AudioManager::getInstance().getSfxVolume();
        AudioManager::getInstance().setSfxVolume(current + 0.05f);
        cout << "SFX音量: " << (int)(AudioManager::getInstance().getSfxVolume() * 100.0f) << "%" << endl;
    }
}

void Game::handleGameplayLeftClick(int mouseX, int mouseY) {
    if (checkShovelClick(mouseX, mouseY)) return;

    if (isShovelMode) {
        tryShovelPlant(mouseX, mouseY);
        return;
    }

    for (auto& sun : suns) {
        if (!sun->isAlive()) continue;
        if (sun->isClickOnSun(mouseX, mouseY)) {
            POINT target = getSunUiCollectTarget();
            sun->startCollecting((float)target.x, (float)target.y);
            return;
        }
    }

    if (checkCardClick(mouseX, mouseY)) return;
    if (selectedPlant == PLANT_NONE) return;

    int row = -1;
    int col = -1;
    if (!mouseToPlantGrid(mouseX, mouseY, row, col)) return;

    if (isGridHasPlant(row, col)) {
        _tprintf(_T("该格子已经有植物了！\n"));
        return;
    }

    tryPlaceSelectedPlant(row, col);
}

void Game::tryPlaceSelectedPlant(int row, int col) {
    if (selectedPlant == PLANT_NONE) {
        return;
    }

    PlantType typeToPlace = selectedPlant;
    int cost = getPlantCost(typeToPlace);
    unique_ptr<Plant> newPlant = PlantFactory::createPlant(typeToPlace, row, col);
    if (cost < 0 || newPlant == nullptr) {
        return;
    }

    if (!sunManager.spendSun(cost)) {
        _tprintf(_T("阳光不足！需要%d，当前%d\n"), cost, sunManager.getCurrentSun());
        return;
    }

    applyPlantCardCooldown(typeToPlace);
    AudioManager::getInstance().playSfx(SfxID::PLACE_PLANT);
    _tprintf(_T("种下%s：行%d，列%d，剩余阳光：%d\n"), getPlantName(typeToPlace), row, col, sunManager.getCurrentSun());
    addPlant(std::move(newPlant));
    selectedPlant = PLANT_NONE;
    isShowingGhost = false;
}

int Game::getPlantCost(PlantType type) const {
    const PlantCard* card = findPlantCard(type);
    return card ? card->cost : -1;
}

const TCHAR* Game::getPlantName(PlantType type) const {
    const PlantCard* card = findPlantCard(type);
    return card ? card->name : _T("未知植物");
}

void Game::applyPlantCardCooldown(PlantType type) {
    PlantCard* card = findPlantCard(type);
    if (card) {
        card->currentCD = card->coolDown;
    }
}

PlantCard* Game::findPlantCard(PlantType type) {
    for (auto& card : plantCards) {
        if (card.type == type) {
            return &card;
        }
    }
    return nullptr;
}

const PlantCard* Game::findPlantCard(PlantType type) const {
    for (const auto& card : plantCards) {
        if (card.type == type) {
            return &card;
        }
    }
    return nullptr;
}

// --- Game 逻辑更新 (核心战斗在这里) ---
void Game::updateLogic() {
    if (gameState != GAME_PLAYING) return;

    waveManager.update(deltaTime);
    // 【新增】更新植物卡片冷却
    updatePlantCards();

    for (auto& plant : plants) plant->update(deltaTime);
    for (auto& zombie : zombies) zombie->update(deltaTime);
    for (auto& bullet : bullets) bullet->update(deltaTime);
    for (auto& sun : suns) sun->update(deltaTime);

    skySunSpawnTimer -= deltaTime;
    if (skySunSpawnTimer <= 0.0f) {
        spawnSkySun();
        resetSkySunSpawnTimer();
    }
    for (auto& sun : suns) {
        if (!sun->isAlive()) continue;
        if (sun->consumeCollectReward()) {
            sunManager.addSun(sun->getSunValue());
            AudioManager::getInstance().playSfx(SfxID::COLLECT_SUN);
            _tprintf(_T("收集阳光！当前阳光：%d\n"), sunManager.getCurrentSun());
        }
    }

    // 【新增】核心：处理所有碰撞
    CollisionManager::processAllCollisions(bullets, zombies, plants, deltaTime);

    // 游戏失败判定：有僵尸走到屏幕最左侧
    for (const auto& zombie : zombies) {
        if (zombie->getX() < 0) {
            gameState = GAME_LOSE;
            AudioManager::getInstance().playBgm(BgmID::LOSE, false);
            MessageBox(window, _T("僵尸进家了！游戏失败！"), _T("游戏结束"), MB_OK);
            DestroyWindow(window); // 关闭游戏
            return;
        }
    }

    // 【新增】5. 游戏胜利判定
    if (waveManager.isAllWavesComplete()) {
        // 检查场上是否还有活着的僵尸
        bool hasAliveZombie = false;
        for (const auto& zombie : zombies) {
            if (zombie->isAlive()) {
                hasAliveZombie = true;
                break;
            }
        }
        if (!hasAliveZombie) {
            gameState = GAME_WIN;
            AudioManager::getInstance().playBgm(BgmID::WIN, false);
            MessageBox(window, _T("恭喜你！成功抵御了所有僵尸！游戏胜利！"), _T("游戏结束"), MB_OK);
            DestroyWindow(window);
            return;
        }
    }

    clearDeadObjects();
}

// 【新增】绘制阳光UI（最顶层，先画背景，再画UI）
void Game::drawSunUI() {
    const int currentSun = sunManager.getCurrentSun();
    const int boxLeft = 8;
    const int boxTop = 8;
    const int boxRight = 130;
    const int boxBottom = 50;

    setfillcolor(RGB(240, 206, 108));
    solidrectangle(boxLeft, boxTop, boxRight, boxBottom);
    setlinecolor(RGB(130, 84, 22));
    rectangle(boxLeft, boxTop, boxRight, boxBottom);

    IMAGE* sunImg = ResManager::getInstance().getImage(RES_SUN);
    if (sunImg) {
        ResManager::drawTransparentImage(12, 10, RES_SUN);
    }
    else {
        setfillcolor(YELLOW);
        solidcircle(28, 29, 14);
    }

    TCHAR sunText[32];
    _stprintf_s(sunText, _T("%d"), currentSun);
    settextcolor(RGB(80, 45, 10));
    setbkmode(TRANSPARENT);
    settextstyle(28, 0, _T("Arial"));
    outtextxy(54, 12, sunText);
}

void Game::drawAudioUI() {
    const int boxLeft = WINDOW_WIDTH - 255;
    const int boxTop = 42;
    const int boxRight = WINDOW_WIDTH - 10;
    const int boxBottom = 128;

    setfillcolor(RGB(36, 36, 36));
    solidrectangle(boxLeft, boxTop, boxRight, boxBottom);
    setlinecolor(RGB(170, 170, 170));
    rectangle(boxLeft, boxTop, boxRight, boxBottom);

    TCHAR line1[64];
    TCHAR line2[96];
    TCHAR line3[96];
    TCHAR line4[96];
    TCHAR line5[64];
    int masterPercent = (int)(AudioManager::getInstance().getMasterVolume() * 100.0f);
    int bgmPercent = (int)(AudioManager::getInstance().getBgmVolume() * 100.0f);
    int sfxPercent = (int)(AudioManager::getInstance().getSfxVolume() * 100.0f);
    _stprintf_s(line1, _T("Audio: %s"), AudioManager::getInstance().isMuted() ? _T("MUTED") : _T("ON"));
    _stprintf_s(line2, _T("Master: %d%%  [ / ]"), masterPercent);
    _stprintf_s(line3, _T("BGM:    %d%%  - / ="), bgmPercent);
    _stprintf_s(line4, _T("SFX:    %d%%  , / .   M"), sfxPercent);
    _stprintf_s(line5, _T("CFG: %s"), AudioManager::getInstance().isLoadedFromConfig() ? _T("OK") : _T("NEW"));

    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
    settextstyle(15, 0, _T("Consolas"));
    outtextxy(boxLeft + 10, boxTop + 6, line1);
    outtextxy(boxLeft + 10, boxTop + 27, line2);
    outtextxy(boxLeft + 10, boxTop + 48, line3);
    outtextxy(boxLeft + 10, boxTop + 69, line4);
    outtextxy(boxLeft + 10, boxTop + 90, line5);
}

// --- Game 渲染 ---
void Game::renderFrame() {
    cleardevice();

    // 【新增】先画背景图，替换原来的纯色背景
    IMAGE* bgImg = ResManager::getInstance().getImage(RES_BACKGROUND);
    if (bgImg) {
        static float introPanTimer = 0.0f;
        introPanTimer += deltaTime;
        float panT = introPanTimer / 2.2f;
        if (panT > 1.0f) panT = 1.0f;
        int bgOffsetX = (int)((1.0f - panT) * -120.0f);
        putimage(bgOffsetX, 0, bgImg);
        putimage(bgOffsetX + WINDOW_WIDTH, 0, bgImg);
    }
    else {
        // 背景加载失败，用原来的绿色纯色后备
        setbkcolor(RGB(34, 139, 34));
        cleardevice();
    }
    drawPlantCards(); // 【新增】绘制植物卡片栏
    drawShovelButton(); // 【新增】绘制铲子按钮
    drawSunUI(); // 恢复左上角阳光数量显示
    drawAudioUI(); // 音频状态UI
    drawWaveUI(); // 【新增】绘制波数UI

    for (auto& plant : plants) plant->draw();
    for (auto& zombie : zombies) zombie->draw();
    for (auto& bullet : bullets) bullet->draw();
    for (auto& sun : suns) sun->draw();

    // 【新增】绘制植物虚影
    if (isShowingGhost) {
        int row = -1;
        int col = -1;
        if (mouseToPlantGrid(ghostMouseX, ghostMouseY, row, col)) {
            float ghostX = 0.0f;
            float ghostY = 0.0f;
            getGridCenter(row, col, ghostX, ghostY);
            ResID ghostId = getPlantGhostPreviewResID(selectedPlant);
            IMAGE* ghostImg = ResManager::getInstance().getImage(ghostId);
            if (ghostImg) {
                const int imgW = ghostImg->getwidth();
                const int imgH = ghostImg->getheight();
                ResManager::drawTransparentImageAlpha((int)ghostX - imgW / 2, (int)ghostY - imgH / 2, ghostId, 135);
                setlinecolor(RGB(170, 255, 170));
                int halfCellW = (int)(((float)(PLANT_LAWN_RIGHT - PLANT_LAWN_LEFT) / (float)PLANT_GRID_COL_COUNT) * 0.5f);
                int halfCellH = (int)(((float)(PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP) / (float)GRID_ROW_COUNT) * 0.5f);
                rectangle((int)ghostX - halfCellW + 2, (int)ghostY - halfCellH + 2,
                    (int)ghostX + halfCellW - 2, (int)ghostY + halfCellH - 2);
            }
        }
    }

    // 【新增】4. 绘制暂停界面（在最顶层）
    if (gameState == GAME_PAUSE) {
        drawPauseUI();
    }

    FlushBatchDraw();
}

// --- Game 清理死亡对象 ---
void Game::clearDeadObjects() {
    bullets.erase(remove_if(bullets.begin(), bullets.end(), [](const unique_ptr<Bullet>& b) {
        return !b->isAlive();
        }), bullets.end());

    plants.erase(remove_if(plants.begin(), plants.end(), [](const unique_ptr<Plant>& p) {
        return !p->isAlive();
        }), plants.end());

    zombies.erase(remove_if(zombies.begin(), zombies.end(), [](const unique_ptr<Zombie>& z) {
        return !z->isAlive();
        }), zombies.end());

    suns.erase(remove_if(suns.begin(), suns.end(), [](const unique_ptr<Sun>& s) {
        return !s->isAlive();
        }), suns.end());
}

// 【新增】检测格子是否有植物
bool Game::isGridHasPlant(int row, int col) const {
    for (auto& plant : plants) {
        if (!plant->isAlive()) continue;
        if (plant->getGridRow() == row && plant->getGridCol() == col) {
            return true;
        }
    }
    return false;
}

bool Game::mouseToPlantGrid(int mouseX, int mouseY, int& outRow, int& outCol) const {
    const int lawnW = PLANT_LAWN_RIGHT - PLANT_LAWN_LEFT;
    const int lawnH = PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP;
    if (mouseX < PLANT_LAWN_LEFT || mouseX >= PLANT_LAWN_RIGHT ||
        mouseY < PLANT_LAWN_TOP || mouseY >= PLANT_LAWN_BOTTOM) {
        return false;
    }

    outCol = (mouseX - PLANT_LAWN_LEFT) * PLANT_GRID_COL_COUNT / lawnW;
    outRow = (mouseY - PLANT_LAWN_TOP) * GRID_ROW_COUNT / lawnH;
    return outCol >= 0 && outCol < PLANT_GRID_COL_COUNT && outRow >= 0 && outRow < GRID_ROW_COUNT;
}

void Game::getGridCenter(int row, int col, float& outX, float& outY) const {
    const float cellW = (float)(PLANT_LAWN_RIGHT - PLANT_LAWN_LEFT) / (float)PLANT_GRID_COL_COUNT;
    const float cellH = (float)(PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP) / (float)GRID_ROW_COUNT;
    outX = (float)PLANT_LAWN_LEFT + (col + 0.5f) * cellW;
    outY = (float)PLANT_LAWN_TOP + (row + 0.5f) * cellH;
}

POINT Game::getSunUiCollectTarget() const {
    POINT pt;
    pt.x = 28;
    pt.y = 29;
    return pt;
}

void Game::resetSkySunSpawnTimer() {
    skySunSpawnTimer = 20.0f + ((float)rand() / (float)RAND_MAX) * 5.0f;
}

void Game::spawnSkySun() {
    const float spawnX = (float)PLANT_LAWN_LEFT + ((float)rand() / (float)RAND_MAX) * (float)(PLANT_LAWN_RIGHT - PLANT_LAWN_LEFT);
    const float spawnY = (float)PLANT_LAWN_TOP - 28.0f;
    const float targetY = (float)PLANT_LAWN_TOP + (float)(PLANT_LAWN_BOTTOM - PLANT_LAWN_TOP) * (0.25f + ((float)rand() / (float)RAND_MAX) * 0.45f);
    addSun(std::make_unique<Sun>(spawnX, spawnY, targetY));
}

void Game::drawWaveUI() {
    TCHAR waveText[64];

    // 【核心新增】如果还在开局等待，显示倒计时
    if (!waveManager.isGameFullyStarted()) {
        int remainingSeconds = (int)ceil(waveManager.getRemainingStartDelay());
        _stprintf_s(waveText, _T("游戏即将开始：%d 秒"), remainingSeconds);
        settextcolor(RED);
        setbkmode(TRANSPARENT);
        settextstyle(28, 0, _T("宋体"));
        // 居中显示倒计时
        int textWidth = textwidth(waveText);
        outtextxy((WINDOW_WIDTH - textWidth) / 2, WINDOW_HEIGHT / 2 - 50, waveText);

        // 显示提示文字
        _stprintf_s(waveText, _T("请先种植向日葵收集阳光！"));
        textWidth = textwidth(waveText);
        outtextxy((WINDOW_WIDTH - textWidth) / 2, WINDOW_HEIGHT / 2 + 20, waveText);
        return;
    }

    // 游戏正式开始后，显示正常的波次信息
    _stprintf_s(waveText, _T("第 %d / %d 波"), waveManager.getCurrentWave(), TOTAL_WAVES);
    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
    settextstyle(24, 0, _T("宋体"));
    outtextxy(WINDOW_WIDTH - 180, 10, waveText);
}

// ==============================================
// 植物卡片系统实现
// ==============================================
// 初始化植物卡片
void Game::initPlantCards() {
    static const PlantCard defaultCards[] = {
        { PLANT_PEASHOOTER, _T("豌豆射手"), PEA_SHOOTER_COST, PLANT_CD_PEASHOOTER, 0.0f, true },
        { PLANT_SUNFLOWER, _T("向日葵"), 50, PLANT_CD_SUNFLOWER, 0.0f, true },
        { PLANT_WALLNUT, _T("坚果墙"), WALLNUT_COST, WALLNUT_CD, 0.0f, true },
        { PLANT_SNOWPEA, _T("寒冰射手"), SNOWPEA_COST, SNOWPEA_CD, 0.0f, true },
        { PLANT_CHERRYBOMB, _T("樱桃炸弹"), CHERRYBOMB_COST, CHERRYBOMB_CD, 0.0f, true },
        { PLANT_POTATOMINE, _T("土豆地雷"), POTATOMINE_COST, POTATOMINE_CD, 0.0f, true }
    };

    plantCards = {
        defaultCards[0],
        defaultCards[1],
        defaultCards[2],
        defaultCards[3],
        defaultCards[4],
        defaultCards[5]
    };
}

// 更新卡片冷却
void Game::updatePlantCards() {
    for (auto& card : plantCards) {
        if (card.currentCD > 0) {
            card.currentCD -= deltaTime;
            if (card.currentCD < 0) card.currentCD = 0;
        }
    }
}

// 【修改】检测卡片点击，返回true表示点击了卡片
bool Game::checkCardClick(int mouseX, int mouseY) {
    for (int i = 0; i < plantCards.size(); i++) {
        int cardX = CARD_START_X + i * (CARD_WIDTH + CARD_MARGIN);
        int cardY = CARD_START_Y;

        if (mouseX >= cardX && mouseX <= cardX + CARD_WIDTH &&
            mouseY >= cardY && mouseY <= cardY + CARD_HEIGHT) {

            auto& card = plantCards[i];
            // 冷却中、阳光不足，不能选中
            if (card.currentCD > 0 || sunManager.getCurrentSun() < card.cost || !card.isUnlocked) {
                return true; // 虽然不能选，但确实点击了卡片，返回true
            }

            // 切换选中状态
            if (selectedPlant == card.type) {
                selectedPlant = PLANT_NONE;
                isShowingGhost = false;
                _tprintf(_T("取消选中植物\n"));
            }
            else {
                selectedPlant = card.type;
                isShowingGhost = true;
                _tprintf(_T("选中：%s（需要%d阳光）\n"), card.name, card.cost);
            }
            return true; // 点击了卡片，返回true
        }
    }
    return false; // 没有点击卡片，返回false
}

// 绘制植物卡片栏
void Game::drawPlantCards() {
    int currentSun = sunManager.getCurrentSun();
    const int panelLeft = CARD_START_X - 8;
    const int panelTop = CARD_START_Y - 6;
    const int panelRight = SHOVEL_BUTTON_X + CARD_WIDTH + 8;
    const int panelBottom = CARD_START_Y + CARD_HEIGHT + 28;

    setfillcolor(RGB(181, 124, 63));
    solidrectangle(panelLeft, panelTop, panelRight, panelBottom);
    setlinecolor(RGB(102, 64, 28));
    rectangle(panelLeft, panelTop, panelRight, panelBottom);

    for (int i = 0; i < plantCards.size(); i++) {
        auto& card = plantCards[i];
        int cardX = CARD_START_X + i * (CARD_WIDTH + CARD_MARGIN);
        int cardY = CARD_START_Y;

        // 1. 绘制卡片背景（优先用资源图）
        IMAGE* cardBg = ResManager::getInstance().getImage(RES_CARD_BG);
        if (cardBg) {
            ResManager::drawTransparentImage(cardX, cardY, RES_CARD_BG);
        }

        // 2. 根据状态叠加底色
        bool isCooling = card.currentCD > 0;
        bool isSunLow = currentSun < card.cost;
        float cdPercent = 0.0f;
        if (isCooling && card.coolDown > 0.0f) {
            cdPercent = card.currentCD / card.coolDown;
            if (cdPercent < 0.0f) cdPercent = 0.0f;
            if (cdPercent > 1.0f) cdPercent = 1.0f;
        }

        if (!cardBg) {
            int lum = (int)(210 - cdPercent * 120.0f);
            if (isSunLow && !isCooling) lum = 150;
            setfillcolor(RGB(lum, lum, lum));
            solidrectangle(cardX, cardY, cardX + CARD_WIDTH, cardY + CARD_HEIGHT);
        }
        else if (isCooling || isSunLow) {
            int alpha = isCooling ? (int)(170.0f * cdPercent + 20.0f) : 90;
            setfillcolor(RGBA(0, 0, 0, alpha));
            solidrectangle(cardX, cardY, cardX + CARD_WIDTH, cardY + CARD_HEIGHT);
        }

        // 3. 选中的卡片，画高亮边框
        if (selectedPlant == card.type) {
            setlinecolor(GREEN);
            setlinestyle(PS_SOLID, 3);
            rectangle(cardX - 2, cardY - 2, cardX + CARD_WIDTH + 2, cardY + CARD_HEIGHT + 2);
            setlinestyle(PS_SOLID, 1); // 恢复默认线条样式
        }
        else {
            setlinecolor(RGB(225, 225, 225));
            rectangle(cardX, cardY, cardX + CARD_WIDTH, cardY + CARD_HEIGHT);
        }

        // 卡槽分界线（进一步强化边界感）
        if (i > 0) {
            int sepX = cardX - CARD_MARGIN / 2;
            setlinecolor(RGB(245, 245, 245));
            setlinestyle(PS_SOLID, 2);
            line(sepX, cardY + 2, sepX, cardY + CARD_HEIGHT - 2);
            setlinestyle(PS_SOLID, 1);
        }

        // 4. 绘制植物资源图标
        ResID iconId = getPlantCardIconResID(card.type);
        IMAGE* iconImg = ResManager::getInstance().getImage(iconId);
        if (iconImg) {
            ResManager::drawTransparentImage(cardX + 8, cardY + 8, iconId);
        }

        // 5. 绘制阳光价格
        settextcolor(BLACK);
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, _T("宋体"));
        TCHAR costText[10];
        _stprintf_s(costText, _T("%d"), card.cost);
        outtextxy(cardX + CARD_WIDTH / 2 - 8, cardY + CARD_HEIGHT - 20, costText);

        // 6. 绘制冷却遮罩
        if (isCooling) {
            int maskHeight = (int)(CARD_HEIGHT * cdPercent);
            setfillcolor(RGBA(0, 0, 0, 120));
            solidrectangle(cardX, cardY, cardX + CARD_WIDTH, cardY + maskHeight);
        }
    }

    // 卡槽标题，帮助识别上方栏位区域
    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
    settextstyle(14, 0, _T("宋体"));
    outtextxy(panelLeft + 6, panelTop + 2, _T("植物卡槽"));
}

// ==============================================
// 游戏状态管理辅助函数
// ==============================================
void Game::resetGame() {
    // 1. 清理所有实体
    plants.clear();
    zombies.clear();
    bullets.clear();
    suns.clear();

    // 2. 重置管理器
    sunManager = SunManager();
    waveManager.reset();

    // 3. 重置游戏状态
    gameState = GAME_PLAYING;
    selectedPlant = PLANT_NONE;
    isShovelMode = false; // 【新增】重置铲子模式
    isShowingGhost = false;
    resetSkySunSpawnTimer();

    // 4. 重置卡片冷却
    for (auto& card : plantCards) {
        card.currentCD = 0.0f;
    }
    AudioManager::getInstance().playBgm(BgmID::MAIN_BATTLE, true);
}

void Game::drawPauseUI() {
    // 绘制暂停界面（半透明黑色遮罩）
    setfillcolor(RGBA(0, 0, 0, 150));
    solidrectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    // 绘制暂停文字
    settextcolor(WHITE);
    setbkmode(TRANSPARENT);
    settextstyle(40, 0, _T("宋体"));
    outtextxy(WINDOW_WIDTH / 2 - 60, WINDOW_HEIGHT / 2 - 20, _T("游戏暂停"));
    settextstyle(20, 0, _T("宋体"));
    outtextxy(WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 + 30, _T("按 P 键继续，按 R 键重开"));
}

void Game::drawEndUI() {
    // 结束界面（已经用MessageBox实现，这里可以留空）
}

// ==============================================
// 铲子功能辅助函数
// ==============================================
void Game::drawShovelButton() {
    // 绘制铲子按钮背景
    int buttonX = SHOVEL_BUTTON_X;
    int buttonY = SHOVEL_BUTTON_Y;

    // 铲子模式下，按钮背景变亮
    if (isShovelMode) setfillcolor(RGB(215, 180, 80));
    else setfillcolor(RGB(120, 120, 120));
    solidrectangle(buttonX, buttonY, buttonX + CARD_WIDTH, buttonY + CARD_HEIGHT);
    setlinecolor(isShovelMode ? RGB(255, 240, 120) : RGB(220, 220, 220));
    rectangle(buttonX, buttonY, buttonX + CARD_WIDTH, buttonY + CARD_HEIGHT);

    // 绘制铲子图片
    ResManager::drawTransparentImage(buttonX + 5, buttonY + 5, RES_SHOVEL);


    // 铲子模式下，显示提示文字
    if (isShovelMode) {
        settextcolor(RGB(255, 220, 100));
        setbkmode(TRANSPARENT);
        settextstyle(16, 0, _T("宋体"));
        outtextxy(buttonX - 20, buttonY + CARD_HEIGHT + 5, _T("点击植物铲掉"));
    }
}

bool Game::checkShovelClick(int mouseX, int mouseY) {
    int buttonX = SHOVEL_BUTTON_X;
    int buttonY = SHOVEL_BUTTON_Y;

    if (mouseX >= buttonX && mouseX <= buttonX + CARD_WIDTH &&
        mouseY >= buttonY && mouseY <= buttonY + CARD_HEIGHT) {
        // 点击了铲子按钮，切换模式
        isShovelMode = !isShovelMode;
        if (isShovelMode) {
            selectedPlant = PLANT_NONE; // 铲子模式下，取消植物选中
            isShowingGhost = false;
            cout << "进入铲植物模式" << endl;
        }
        else {
            isShowingGhost = (selectedPlant != PLANT_NONE);
            cout << "退出铲植物模式" << endl;
        }
        return true;
    }
    return false;
}

bool Game::tryShovelPlant(int mouseX, int mouseY) {
    int row = -1;
    int col = -1;
    if (!mouseToPlantGrid(mouseX, mouseY, row, col)) {
        return false;
    }

    // 查找该格子的植物
    for (auto it = plants.begin(); it != plants.end(); ++it) {
        Plant* plant = it->get();
        if (plant->getGridRow() == row && plant->getGridCol() == col) {
            // 找到了植物，铲掉它
            int refundSun = (int)(plant->getCost() * SHOVEL_SUN_REFUND_RATIO);
            sunManager.addSun(refundSun);
            _tprintf(_T("铲掉植物，回收%d阳光！当前阳光：%d\n"), refundSun, sunManager.getCurrentSun());
            AudioManager::getInstance().playSfx(SfxID::SHOVEL_PLANT);

            plants.erase(it);

            // 退出铲植物模式
            isShovelMode = false;
            return true;
        }
    }
    return false;
}