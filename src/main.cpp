#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>

using namespace geode::prelude;

// ====================== GLOBAL TOGGLES ======================
bool g_noclip = false;
bool g_noOrbDeath = false;
bool g_unlockIcons = false;
float g_speed = 1.0f;
int g_fps = 60;

bool g_showNoclipAccuracy = true;
bool g_showNoclipDeaths = true;
bool g_showCPS = true;
bool g_showFPS = true;
bool g_showAttempts = true;

int g_noclipDeaths = 0;
int g_totalClicks = 0;
float g_cps = 0.f;

// ====================== SIMPLE MOD MENU ======================
class VantaMenu : public CCLayer {
public:
    static VantaMenu* create() {
        auto ret = new VantaMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);

        auto winSize = CCDirector::get()->getWinSize();

        // Background
        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({320, 280});
        bg->setPosition(winSize / 2);
        this->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.55f);
        title->setPosition({winSize.width/2, winSize.height/2 + 115});
        this->addChild(title);

        // Close button
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        closeBtn->setPosition({winSize.width/2 + 140, winSize.height/2 + 120});

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(closeBtn);
        this->addChild(menu);

        // ===== TOGGLES =====
        float y = winSize.height/2 + 70;
        float x = winSize.width/2 - 90;

        createToggle("NoClip", &g_noclip, {x, y}); y -= 28;
        createToggle("No Orb Death", &g_noOrbDeath, {x, y}); y -= 28;
        createToggle("Unlock Icons", &g_unlockIcons, {x, y}); y -= 28;

        y = winSize.height/2 + 70;
        x = winSize.width/2 + 30;

        createToggle("Show FPS", &g_showFPS, {x, y}); y -= 28;
        createToggle("Show CPS", &g_showCPS, {x, y}); y -= 28;
        createToggle("Show Attempts", &g_showAttempts, {x, y}); y -= 28;
        createToggle("NoClip Deaths", &g_showNoclipDeaths, {x, y}); y -= 28;
        createToggle("NoClip Accuracy", &g_showNoclipAccuracy, {x, y});

        // Speed text
        auto speedLabel = CCLabelBMFont::create(
            fmt::format("Speed: {:.1f}x", g_speed).c_str(), "bigFont.fnt"
        );
        speedLabel->setScale(0.35f);
        speedLabel->setPosition({winSize.width/2, winSize.height/2 - 90});
        speedLabel->setTag(100);
        this->addChild(speedLabel);

        return true;
    }

    void createToggle(const char* name, bool* value, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.32f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition(pos);
        this->addChild(label);

        auto btn = CCMenuItemToggler::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
            this, menu_selector(VantaMenu::onToggle)
        );
        btn->setScale(0.6f);
        btn->setPosition({pos.x + 140, pos.y});
        btn->toggle(*value);
        btn->setUserData(value);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(btn);
        this->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto btn = static_cast<CCMenuItemToggler*>(sender);
        bool* value = static_cast<bool*>(btn->getUserData());
        *value = !*value;
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        onClose(nullptr);
    }
};

// ====================== MENU LAYER (floating button) ======================
class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!Mod::get()->getSettingValue<bool>("hide-menu-button")) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
                this, menu_selector(MyMenuLayer::onOpenMenu)
            );
            btn->setScale(0.8f);

            auto menu = CCMenu::create();
            menu->addChild(btn);
            menu->setPosition({45, 45});
            this->addChild(menu, 999);
        }

        return true;
    }

    void onOpenMenu(CCObject*) {
        if (auto menu = VantaMenu::create()) {
            CCDirector::get()->getRunningScene()->addChild(menu, 9999);
        }
    }
};

// ====================== NOCLIP + NO ORB DEATH ======================
class $modify(PlayerObject) {
    void playerDestroyed(bool p0) {
        if (g_noclip) return;
        PlayerObject::playerDestroyed(p0);
    }
};

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GJGameObject* object) {
        if (g_noclip) {
            g_noclipDeaths++;
            return;
        }
        if (g_noOrbDeath && object && object->m_objectID >= 36 && object->m_objectID <= 39) {
            return; // orbs
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        g_noclipDeaths = 0;
        PlayLayer::resetLevel();
    }
};

// ====================== LABELS ======================
class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool p1, bool p2) {
        if (!PlayLayer::init(level, p1, p2)) return false;

        // You can add real labels here later
        return true;
    }
};
