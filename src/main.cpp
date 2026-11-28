#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/PauseLayer.hpp>

using namespace geode::prelude;

// ====================== GLOBALS ======================
bool g_noclip = false;
bool g_noOrbDeath = false;
bool g_unlockIcons = false;
bool g_cheatIndicator = true;
bool g_autoSongDownload = false;
bool g_copyLevel = false;

bool g_showNoclipAccuracy = true;
bool g_showNoclipDeaths = true;
bool g_showCPS = true;
bool g_showFPS = true;
bool g_showAttempts = true;

int g_noclipDeaths = 0;
std::string g_background = "Default";

// ====================== MOD MENU ======================
class VantaMenu : public CCLayer {
protected:
    CCNode* m_panel = nullptr;
    bool m_dragging = false;
    CCPoint m_lastTouch;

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
        this->setTouchMode(kCCTouchesOneByOne);

        auto winSize = CCDirector::get()->getWinSize();

        // Main panel
        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({360, 340});
        m_panel->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.5f);
        title->setPosition({0, 145});
        m_panel->addChild(title);

        // Close button
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        closeBtn->setPosition({155, 150});

        auto topMenu = CCMenu::create();
        topMenu->setPosition({0, 0});
        topMenu->addChild(closeBtn);
        m_panel->addChild(topMenu);

        // ===== LEFT COLUMN =====
        float y = 100;
        float x = -140;

        createToggle("NoClip", &g_noclip, {x, y}); y -= 24;
        createToggle("No Orb Death", &g_noOrbDeath, {x, y}); y -= 24;
        createToggle("Unlock Icons", &g_unlockIcons, {x, y}); y -= 24;
        createToggle("Cheat Indicator", &g_cheatIndicator, {x, y}); y -= 24;
        createToggle("Auto Song Download", &g_autoSongDownload, {x, y}); y -= 24;
        createToggle("Copy Level", &g_copyLevel, {x, y});

        // ===== RIGHT COLUMN =====
        y = 100;
        x = 20;

        createToggle("Show FPS", &g_showFPS, {x, y}); y -= 24;
        createToggle("Show CPS", &g_showCPS, {x, y}); y -= 24;
        createToggle("Show Attempts", &g_showAttempts, {x, y}); y -= 24;
        createToggle("NoClip Deaths", &g_showNoclipDeaths, {x, y}); y -= 24;
        createToggle("NoClip Accuracy", &g_showNoclipAccuracy, {x, y});

        // ===== BACKGROUND SECTION =====
        auto bgTitle = CCLabelBMFont::create("Background", "bigFont.fnt");
        bgTitle->setScale(0.35f);
        bgTitle->setPosition({0, -40});
        m_panel->addChild(bgTitle);

        createBackgroundButton("Default", {-130, -75});
        createBackgroundButton("Summer", {-65, -75});
        createBackgroundButton("Winter", {0, -75});
        createBackgroundButton("Fire", {65, -75});
        createBackgroundButton("Spring", {130, -75});

        createBackgroundButton("Galaxy", {-65, -110});
        createBackgroundButton("Custom", {0, -110});

        return true;
    }

    void createToggle(const char* name, bool* value, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.28f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition(pos);
        m_panel->addChild(label);

        auto btn = CCMenuItemToggler::create(
            CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png"),
            CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png"),
            this, menu_selector(VantaMenu::onToggle)
        );
        btn->setScale(0.5f);
        btn->setPosition({pos.x + 145, pos.y});
        btn->toggle(*value);
        btn->setUserData(value);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(btn);
        m_panel->addChild(menu);
    }

    void createBackgroundButton(const char* name, CCPoint pos) {
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(name, "bigFont.fnt", "GJ_button_05.png", 0.35f),
            this, menu_selector(VantaMenu::onBackground)
        );
        btn->setPosition(pos);
        btn->setUserObject(CCString::create(name));

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(btn);
        m_panel->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto btn = static_cast<CCMenuItemToggler*>(sender);
        bool* value = static_cast<bool*>(btn->getUserData());
        *value = !*value;
    }

    void onBackground(CCObject* sender) {
        auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
        auto str = static_cast<CCString*>(btn->getUserObject());
        g_background = str->getCString();
        Notification::create(fmt::format("Background: {}", g_background), NotificationIcon::Success)->show();
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        onClose(nullptr);
    }

    // ===== DRAGGING =====
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        auto pos = this->convertTouchToNodeSpace(touch);
        auto panelPos = m_panel->getPosition();
        auto size = CCSize{360, 340};

        if (pos.x > panelPos.x - size.width/2 && pos.x < panelPos.x + size.width/2 &&
            pos.y > panelPos.y - size.height/2 && pos.y < panelPos.y + size.height/2) {
            m_dragging = true;
            m_lastTouch = pos;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_dragging) return;
        auto pos = this->convertTouchToNodeSpace(touch);
        auto delta = pos - m_lastTouch;
        m_panel->setPosition(m_panel->getPosition() + delta);
        m_lastTouch = pos;
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        m_dragging = false;
    }
};

// ====================== OPEN MENU BUTTON ======================
void addMenuButton(CCNode* parent) {
    if (Mod::get()->getSettingValue<bool>("hide-menu-button")) return;

    auto btn = CCMenuItemSpriteExtra::create(
        CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
        parent, menu_selector(VantaMenu::onClose) // temporary, will fix below
    );
    // We will use a better way
}

// ====================== MENU LAYER ======================
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!Mod::get()->getSettingValue<bool>("hide-menu-button")) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
                this, menu_selector(MyMenuLayer::onOpenMenu)
            );
            btn->setScale(0.75f);

            auto menu = CCMenu::create();
            menu->addChild(btn);
            menu->setPosition({40, 40});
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

// ====================== PAUSE LAYER (in-game) ======================
class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        if (!Mod::get()->getSettingValue<bool>("hide-menu-button")) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
                this, menu_selector(MyPauseLayer::onOpenMenu)
            );
            btn->setScale(0.7f);

            auto menu = CCMenu::create();
            menu->addChild(btn);
            menu->setPosition({40, 40});
            this->addChild(menu, 999);
        }
    }

    void onOpenMenu(CCObject*) {
        if (auto menu = VantaMenu::create()) {
            CCDirector::get()->getRunningScene()->addChild(menu, 9999);
        }
    }
};

// ====================== NOCLIP ======================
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
        if (g_noOrbDeath && object && object->m_objectID >= 36 && object->m_objectID <= 39) {
            return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        g_noclipDeaths = 0;
        PlayLayer::resetLevel();
    }
};
