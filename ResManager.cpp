#include "ResManager.h"
#include "GlobalConst.h"
#include "ResourceManifest.h"
#include <iostream>
#pragma comment(lib, "Msimg32.lib")
using namespace std;

namespace {
std::wstring utf8ToWide(const std::string& src) {
    if (src.empty()) {
        return L"";
    }
    int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, nullptr, 0);
    if (sizeNeeded <= 0) {
        return std::wstring(src.begin(), src.end());
    }
    std::wstring out(sizeNeeded - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, src.c_str(), -1, &out[0], sizeNeeded);
    return out;
}
}

// 单例构造
ResManager::ResManager() : isLoaded(false) {}

ResManager& ResManager::getInstance() {
    static ResManager instance;
    return instance;
}

// ==============================================
// 【核心】生成透明掩码图，完美处理黑边
// ==============================================
void ResManager::generateMask(ResID id) {
    IMAGE* pImg = &resMap[id];
    // 老版EasyX标准用法：先切换工作区，再获取宽高
    SetWorkingImage(pImg);
    int imgWidth = getwidth();
    int imgHeight = getheight();
    SetWorkingImage(NULL);

    // 创建和原图等大的掩码图
    IMAGE mask(imgWidth, imgHeight);
    SetWorkingImage(&mask);
    setbkcolor(WHITE); // 透明区域掩码为白色
    cleardevice();
    SetWorkingImage(NULL);

    // 逐像素生成掩码：非透明区域掩码为黑色
    SetWorkingImage(pImg);
    for (int y = 0; y < imgHeight; y++) {
        for (int x = 0; x < imgWidth; x++) {
            COLORREF pixelColor = getpixel(x, y);
            // 【优化】接近黑色的区域都算透明，彻底消除边缘黑边
            BYTE r = GetRValue(pixelColor);
            BYTE g = GetGValue(pixelColor);
            BYTE b = GetBValue(pixelColor);

            // 非黑色区域，掩码设为黑色
            if (r > 10 || g > 10 || b > 10) {
                SetWorkingImage(&mask);
                putpixel(x, y, BLACK);
                SetWorkingImage(pImg);
            }
        }
    }
    SetWorkingImage(NULL);

    // 保存生成好的掩码图
    maskMap[id] = mask;
}

// ==============================================
// 加载所有资源，自动生成掩码
// ==============================================
void ResManager::loadAllResources() {
    if (isLoaded) return;
    cout << "正在加载游戏资源..." << endl;
    const ResourceManifest& manifest = ResourceManifest::getInstance();

    auto loadMappedImage = [&](ResID id, const char* key, const char* defaultPath, int w, int h) {
        std::string resolvedPath = manifest.getOrDefault(key, defaultPath);
        std::wstring widePath = utf8ToWide(resolvedPath);
        loadimage(&resMap[id], widePath.c_str(), w, h);
    };

    // 加载植物GIF资源（优先使用res中的动态素材）
    loadMappedImage(RES_PEASHOOTER, "image.RES_PEASHOOTER", "res/Peashooter.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_PEASHOOTER_STATIC, "image.RES_PEASHOOTER_STATIC", "res/Peashooter.png", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_SUNFLOWER, "image.RES_SUNFLOWER", "res/SunFlower.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_SUNFLOWER_STATIC, "image.RES_SUNFLOWER_STATIC", "res/SunFlower.png", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_WALLNUT, "image.RES_WALLNUT", "res/WallNut.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_WALLNUT_DMG1, "image.RES_WALLNUT_DMG1", "res/WallNut1.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_WALLNUT_DMG2, "image.RES_WALLNUT_DMG2", "res/WallNut2.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_SNOWPEA, "image.RES_SNOWPEA", "res/SnowPea.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_SNOWPEA_STATIC, "image.RES_SNOWPEA_STATIC", "res/SnowPea.png", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_CHERRYBOMB, "image.RES_CHERRYBOMB", "res/CherryBomb.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_BOOM, "image.RES_BOOM", "res/Boom.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_POTATOMINE, "image.RES_POTATOMINE", "res/PotatoMine.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_POTATOMINE_ARMED, "image.RES_POTATOMINE_ARMED", "res/PotatoMine1.gif", CELL_SIZE, CELL_SIZE);
    loadMappedImage(RES_POTATOMINE_BOMB, "image.RES_POTATOMINE_BOMB", "res/PotatoMineBomb.gif", CELL_SIZE, CELL_SIZE);

    // 加载僵尸GIF（行走/攻击分离）
    loadMappedImage(RES_ZOMBIE_NORMAL, "image.RES_ZOMBIE_NORMAL", "res/ZombieWalk1.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_NORMAL_WALK2, "image.RES_ZOMBIE_NORMAL_WALK2", "res/ZombieWalk2.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_NORMAL_ATTACK, "image.RES_ZOMBIE_NORMAL_ATTACK", "res/ZombieAttack.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_CONE, "image.RES_ZOMBIE_CONE", "res/ConeZombieWalk.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_CONE_ATTACK, "image.RES_ZOMBIE_CONE_ATTACK", "res/ConeZombieAttack.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_BUCKET, "image.RES_ZOMBIE_BUCKET", "res/BucketZombieWalk.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);
    loadMappedImage(RES_ZOMBIE_BUCKET_ATTACK, "image.RES_ZOMBIE_BUCKET_ATTACK", "res/BucketZombieAttack.gif", ZOMBIE_RENDER_WIDTH, ZOMBIE_RENDER_HEIGHT);

    // 加载子弹、阳光、背景、铲子、卡牌背景
    loadMappedImage(RES_PEA, "image.RES_PEA", "res/Pea.png", 20, 20);
    loadMappedImage(RES_PEA_ICE, "image.RES_PEA_ICE", "res/PeaSnow.png", 20, 20);
    loadMappedImage(RES_SUN, "image.RES_SUN", "res/Sun.gif", 40, 40);
    loadMappedImage(RES_BACKGROUND, "image.RES_BACKGROUND", "res/Background.jpg", WINDOW_WIDTH, WINDOW_HEIGHT);
    loadMappedImage(RES_SHOVEL, "image.RES_SHOVEL", "res/Shovel.png", CARD_WIDTH - 10, CARD_HEIGHT - 10);
    loadMappedImage(RES_CARD_BG, "image.RES_CARD_BG", "res/Card.png", CARD_WIDTH, CARD_HEIGHT);
    loadMappedImage(RES_CARD_ICON_PEASHOOTER, "image.RES_CARD_ICON_PEASHOOTER", "res/Peashooter.png", CARD_WIDTH - 16, CARD_WIDTH - 16);
    loadMappedImage(RES_CARD_ICON_SUNFLOWER, "image.RES_CARD_ICON_SUNFLOWER", "res/SunFlower.png", CARD_WIDTH - 16, CARD_WIDTH - 16);
    loadMappedImage(RES_CARD_ICON_WALLNUT, "image.RES_CARD_ICON_WALLNUT", "res/WallNut.png", CARD_WIDTH - 16, CARD_WIDTH - 16);
    loadMappedImage(RES_CARD_ICON_SNOWPEA, "image.RES_CARD_ICON_SNOWPEA", "res/SnowPea.png", CARD_WIDTH - 16, CARD_WIDTH - 16);
    loadMappedImage(RES_CARD_ICON_CHERRYBOMB, "image.RES_CARD_ICON_CHERRYBOMB", "res/CherryBomb.png", CARD_WIDTH - 16, CARD_WIDTH - 16);
    loadMappedImage(RES_CARD_ICON_POTATOMINE, "image.RES_CARD_ICON_POTATOMINE", "res/PotatoMine.png", CARD_WIDTH - 16, CARD_WIDTH - 16);

    // 【关键】给所有图片自动生成透明掩码
    for (int i = 0; i < RES_COUNT; i++) {
        generateMask((ResID)i);
    }

    isLoaded = true;
    cout << "游戏资源加载完成！" << endl;
}

// 获取原图
IMAGE* ResManager::getImage(ResID id) {
    if (resMap.find(id) != resMap.end()) {
        return &resMap[id];
    }
    return nullptr;
}

// 获取掩码图
IMAGE* ResManager::getMask(ResID id) {
    if (maskMap.find(id) != maskMap.end()) {
        return &maskMap[id];
    }
    return nullptr;
}

// ==============================================
// 【核心绘制函数】零花屏、完美去黑框
// ==============================================
void ResManager::drawTransparentImage(int x, int y, ResID id) {
    IMAGE* pImg = getInstance().getImage(id);
    IMAGE* pMask = getInstance().getMask(id);
    if (!pImg || !pMask) return;

    // 老版EasyX标准透明绘制：先画掩码，再画原图
    putimage(x, y, pMask, SRCAND);  // 掩码抠出透明区域
    putimage(x, y, pImg, SRCPAINT); // 绘制原图内容
}

void ResManager::drawTransparentImageAlpha(int x, int y, ResID id, unsigned char alpha) {
    IMAGE* pImg = getInstance().getImage(id);
    if (!pImg) return;

    int w = pImg->getwidth();
    int h = pImg->getheight();
    HDC dstDC = GetImageHDC(NULL);
    HDC srcDC = GetImageHDC(pImg);
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, alpha, 0 };
    AlphaBlend(dstDC, x, y, w, h, srcDC, 0, 0, w, h, blend);
}