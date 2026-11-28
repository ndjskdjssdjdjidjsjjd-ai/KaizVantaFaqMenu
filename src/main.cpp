#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>
#include <Geode/binding/GJGameLevel.hpp>

using namespace geode::prelude;

// ====================== GLOBAL TOGGLES ======================
bool g_noclip = false;
bool g_noOrbDeath = false;
bool g_unlockIcons = false;
bool g_cheatIndicator = true;
bool g_autoSongDownload = false;
bool g_copyLevel = false;

float g_speed = 1.0f;
int g_fps = 60;

bool g_showNoclipAccuracy = true;
bool g_showNoclipDeaths = true;
bool g_showCPS = true;
bool g_showFPS = true;
bool g_showAttempts = true;

int g_noclipDeaths = 0;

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
        bg->setContentSize({340, 320});
        bg->setPosition(winSize / 2);
        this->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.55f);
        title->setPosition({winSize.width/2, winSize.height/2 + 135});
        this->addChild(title);

        // Close button
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        closeBtn->setPosition({winSize.width/2 + 150, winSize.height/2 + 140});

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(closeBtn);
        this->addChild(menu);

        // ===== TOGGLES =====
        float y = winSize.height/2 + 90;
        float x = winSize.width/2 - 100;

        createToggle("NoClip", &g_noclip, {x, y}); y -= 26;
        createToggle("No Orb Death", &g_noOrbDeath, {x, y}); y -= 26;
        createToggle("Unlock Icons", &g_unlockIcons, {x, y}); y -= 26;
        createToggle("Cheat Indicator", &g_cheatIndicator, {x, y}); y -= 26;
        createToggle("Auto Song Download", &g_autoSongDownload, {x, y}); y -= 26;
        createToggle("Copy Level", &g_copyLevel, {x, y});

        y = winSize.height/2 + 90;
        x = winSize.width/2 + 40;

        createToggle("Show FPS", &g_showFPS, {x, y}); y -= 26;
        createToggle("Show CPS", &g_showCPS, {x, y}); y -= 26;
        createToggle("Show Attempts", &g_showAttempts, {x, y}); y -= 26;
        createToggle("NoClip Deaths", &g_showNoclipDeaths, {x, y}); y -= 26;
        createToggle("NoClip Accuracy", &g_showNoclipAccuracy, {x, y});

        return true;
    }

    void createToggle(const char* name, bool* value, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.30f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition(pos);
        this->addChild(label);

        auto btn = CCMenuItemToggler::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
            this, menu_selector(VantaMenu::onToggle)
        );
        btn->setScale(0.55f);
        btn->setPosition({pos.x + 150, pos.y});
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

// ====================== MENU LAYER ======================
class $modify(MyMenuLayer, MenuLayer) {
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
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip) {
            g_noclipDeaths++;
            return;
        }
        // Simple orb check (object IDs for orbs are around 36-39)
        if (g_noOrbDeath && object && object->m_objectID >= 36 && object->m_objectID <= 39) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        g_noclipDeaths = 0;
        PlayLayer::resetLevel();
    }

    // Cheat Indicator (red circle when cheats are on)
    void update(float dt) {
        PlayLayer::update(dt);

        static CCSprite* indicator = nullptr;
        if (g_cheatIndicator && (g_noclip || g_noOrbDeath)) {
            if (!indicator) {
                indicator = CCSprite::createWithSpriteFrameName("player_ball_01_001.png");
                indicator->setColor({255, 0, 0});
                indicator->setScale(0.4f);
                indicator->setPosition({30, CCDirector::get()->getWinSize().height - 30});
                this->addChild(indicator, 999);
            }
            indicator->setVisible(true);
        } else if (indicator) {
            indicator->setVisible(false);
        }
    }
};

// ====================== AUTO SONG DOWNLOAD + COPY LEVEL ======================
class $modify(LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;

        if (g_autoSongDownload && level) {
            // This is a simple attempt - real auto download needs more work
            // GameManager::get()->downloadSong(...) etc.
        }

        if (g_copyLevel) {
            // Placeholder - real copy level needs more code
        }

        return true;
    }
};
