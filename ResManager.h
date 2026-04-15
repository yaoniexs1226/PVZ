#pragma once
#include <graphics.h>
#include <map>
#include <tchar.h>

// 资源ID枚举（和你现有的完全匹配）
enum ResID {
    RES_PEASHOOTER,
    RES_PEASHOOTER_STATIC,
    RES_SUNFLOWER,
    RES_SUNFLOWER_STATIC,
    RES_WALLNUT,
    RES_WALLNUT_DMG1,
    RES_WALLNUT_DMG2,
    RES_SNOWPEA,
    RES_SNOWPEA_STATIC,
    RES_CHERRYBOMB,
    RES_BOOM,
    RES_POTATOMINE,
    RES_POTATOMINE_ARMED,
    RES_POTATOMINE_BOMB,
    RES_ZOMBIE_NORMAL,
    RES_ZOMBIE_NORMAL_WALK2,
    RES_ZOMBIE_NORMAL_ATTACK,
    RES_ZOMBIE_CONE,
    RES_ZOMBIE_CONE_ATTACK,
    RES_ZOMBIE_BUCKET,
    RES_ZOMBIE_BUCKET_ATTACK,
    RES_PEA,
    RES_PEA_ICE,
    RES_SUN,
    RES_BACKGROUND,
    RES_SHOVEL,
    RES_CARD_BG,
    RES_CARD_ICON_PEASHOOTER,
    RES_CARD_ICON_SUNFLOWER,
    RES_CARD_ICON_WALLNUT,
    RES_CARD_ICON_SNOWPEA,
    RES_CARD_ICON_CHERRYBOMB,
    RES_CARD_ICON_POTATOMINE,
    RES_COUNT
};

class ResManager {
private:
    ResManager();
    std::map<ResID, IMAGE> resMap;
    std::map<ResID, IMAGE> maskMap; // 【核心新增】每个图片对应的透明掩码图
    bool isLoaded;

    // 生成透明掩码图（老版EasyX透明绘制的核心）
    void generateMask(ResID id);

public:
    // 单例模式
    static ResManager& getInstance();

    // 禁止拷贝
    ResManager(const ResManager&) = delete;
    ResManager& operator=(const ResManager&) = delete;

    // 加载所有资源
    void loadAllResources();
    // 获取原图/掩码图
    IMAGE* getImage(ResID id);
    IMAGE* getMask(ResID id);
    bool isAllLoaded() const { return isLoaded; }

    // 【核心绘制函数】零花屏、完美去黑框，一行代码搞定
    static void drawTransparentImage(int x, int y, ResID id);
    static void drawTransparentImageAlpha(int x, int y, ResID id, unsigned char alpha);
};