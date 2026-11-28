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
bool g_cheatIndicator = true;
bool g_showFPS = false;
bool g_showCPS = false;
bool g_showAttempts = false;
bool g_showNoclipDeaths = false;
bool g_unlockIcons = false;

int g_noclipDeaths = 0;
float g_speed = 1.0f;

// ====================== MENU ======================
class VantaMenu : public CCLayer {
public:
    CCNode* m_panel = nullptr;
    bool m_dragging = false;
    CCPoint m_lastPos;

    // Toggles
    CCMenuItemToggler* t_noclip = nullptr;
    CCMenuItemToggler* t_orb = nullptr;
    CCMenuItemToggler* t_indicator = nullptr;
    CCMenuItemToggler* t_fps = nullptr;
    CCMenuItemToggler* t_cps = nullptr;
    CCMenuItemToggler* t_attempts = nullptr;
    CCMenuItemToggler* t_deaths = nullptr;
    CCMenuItemToggler* t_unlock = nullptr;

    static VantaMenu* create() {
        auto ret = new VantaMenu();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;

        this->setTouchEnabled(true);
        this->setKeypadEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-1000);

        auto winSize = CCDirector::get()->getWinSize();

        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        // Background
        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({360, 310});
        m_panel->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.5f);
        title->setPosition({0, 130});
        m_panel->addChild(title);

        // Close
        auto close = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        close->setPosition({155, 135});
        auto closeMenu = CCMenu::create(close, nullptr);
        closeMenu->setPosition({0, 0});
        m_panel->addChild(closeMenu);

        // ===== LEFT SIDE =====
        float y = 90;
        t_noclip     = addToggle("NoClip",           g_noclip,         {-130, y}); y -= 28;
        t_orb        = addToggle("No Orb Death",     g_noOrbDeath,     {-130, y}); y -= 28;
        t_indicator  = addToggle("Cheat Indicator",  g_cheatIndicator, {-130, y}); y -= 28;
        t_unlock     = addToggle("Unlock Icons",     g_unlockIcons,    {-130, y});

        // ===== RIGHT SIDE =====
        y = 90;
        t_fps        = addToggle("Show FPS",         g_showFPS,        {20, y}); y -= 28;
        t_cps        = addToggle("Show CPS",         g_showCPS,        {20, y}); y -= 28;
        t_attempts   = addToggle("Show Attempts",    g_showAttempts,   {20, y}); y -= 28;
        t_deaths     = addToggle("NoClip Deaths",    g_showNoclipDeaths,{20, y});

        // Hint
        auto hint = CCLabelBMFont::create("Try dragging the menu", "chatFont.fnt");
        hint->setScale(0.4f);
        hint->setOpacity(140);
        hint->setPosition({0, -130});
        m_panel->addChild(hint);

        return true;
    }

    CCMenuItemToggler* addToggle(const char* name, bool state, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.28f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition(pos);
        m_panel->addChild(label);

        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto toggler = CCMenuItemToggler::create(off, on, this, menu_selector(VantaMenu::onToggle));
        toggler->setScale(0.5f);
        toggler->setPosition({pos.x + 145, pos.y});
        toggler->toggle(state);

        auto menu = CCMenu::create(toggler, nullptr);
        menu->setPosition({0, 0});
        m_panel->addChild(menu);

        return toggler;
    }

    void onToggle(CCObject*) {
        if (t_noclip)    g_noclip = t_noclip->isToggled();
        if (t_orb)       g_noOrbDeath = t_orb->isToggled();
        if (t_indicator) g_cheatIndicator = t_indicator->isToggled();
        if (t_fps)       g_showFPS = t_fps->isToggled();
        if (t_cps)       g_showCPS = t_cps->isToggled();
        if (t_attempts)  g_showAttempts = t_attempts->isToggled();
        if (t_deaths)    g_showNoclipDeaths = t_deaths->isToggled();
        if (t_unlock)    g_unlockIcons = t_unlock->isToggled();
    }

    void onClose(CCObject*) {
        onToggle(nullptr);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        onClose(nullptr);
    }

    // Simple dragging attempt
    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto pos = this->convertTouchToNodeSpace(touch);
        auto p = m_panel->getPosition();
        CCSize size = {360, 310};

        if (pos.x > p.x - size.width/2 && pos.x < p.x + size.width/2 &&
            pos.y > p.y - size.height/2 && pos.y < p.y + size.height/2)
        {
            m_dragging = true;
            m_lastPos = pos;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragging) return;
        auto pos = this->convertTouchToNodeSpace(touch);
        auto delta = pos - m_lastPos;
        m_panel->setPosition(m_panel->getPosition() + delta);
        m_lastPos = pos;
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_dragging = false;
    }
};

// ====================== OPEN ======================
void openVantaMenu() {
    if (auto menu = VantaMenu::create()) {
        CCDirector::get()->getRunningScene()->addChild(menu, 9999);
    }
}

// ====================== BUTTONS ======================
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!Mod::get()->getSettingValue<bool>("hide-menu-button")) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
                this, menu_selector(MyMenuLayer::onOpen)
            );
            btn->setScale(0.75f);
            auto menu = CCMenu::create(btn, nullptr);
            menu->setPosition({40, 40});
            this->addChild(menu, 100);
        }
        return true;
    }
    void onOpen(CCObject*) { openVantaMenu(); }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (!Mod::get()->getSettingValue<bool>("hide-menu-button")) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png"),
                this, menu_selector(MyPauseLayer::onOpen)
            );
            btn->setScale(0.7f);
            auto menu = CCMenu::create(btn, nullptr);
            menu->setPosition({40, 40});
            this->addChild(menu, 100);
        }
    }
    void onOpen(CCObject*) { openVantaMenu(); }
};

// ====================== FEATURES ======================
class $modify(PlayerObject) {
    void playerDestroyed(bool p0) {
        if (g_noclip) return;
        PlayerObject::playerDestroyed(p0);
    }
};

class $modify(PlayLayer) {
    struct Fields {
        CCSprite* indicator = nullptr;
    };

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip) {
            g_noclipDeaths++;
            return;
        }
        if (g_noOrbDeath && object) {
            int id = object->m_objectID;
            if (id >= 36 && id <= 39) return;
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        g_noclipDeaths = 0;
        PlayLayer::resetLevel();
    }

    void update(float dt) {
        PlayLayer::update(dt);

        bool cheating = g_noclip || g_noOrbDeath;

        if (g_cheatIndicator && cheating) {
            if (!m_fields->indicator) {
                m_fields->indicator = CCSprite::createWithSpriteFrameName("player_ball_01_001.png");
                m_fields->indicator->setColor({255, 40, 40});
                m_fields->indicator->setScale(0.45f);
                m_fields->indicator->setPosition({25, CCDirector::get()->getWinSize().height - 25});
                this->addChild(m_fields->indicator, 999);
            }
            m_fields->indicator->setVisible(true);
        } else if (m_fields->indicator) {
            m_fields->indicator->setVisible(false);
        }
    }
};
