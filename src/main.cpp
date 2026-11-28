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

int g_noclipDeaths = 0;

// ====================== MENU ======================
class VantaMenu : public CCLayer {
public:
    CCNode* m_panel = nullptr;
    CCLayerColor* m_dragBar = nullptr;
    bool m_dragging = false;
    CCPoint m_offset;

    CCMenuItemToggler* t_noclip = nullptr;
    CCMenuItemToggler* t_orb = nullptr;
    CCMenuItemToggler* t_indicator = nullptr;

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
        this->setTouchPriority(-999);

        auto winSize = CCDirector::get()->getWinSize();

        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        // Background
        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({320, 260});
        m_panel->addChild(bg);

        // ===== DRAG BAR (this is the only place you can drag from) =====
        m_dragBar = CCLayerColor::create({40, 40, 80, 180}, 320, 40);
        m_dragBar->setPosition({-160, 90});
        m_panel->addChild(m_dragBar);

        auto title = CCLabelBMFont::create("Vanta Menu  (Drag here)", "bigFont.fnt");
        title->setScale(0.4f);
        title->setPosition({0, 110});
        m_panel->addChild(title);

        // Close button
        auto close = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        close->setPosition({140, 110});
        auto closeMenu = CCMenu::create(close, nullptr);
        closeMenu->setPosition({0, 0});
        m_panel->addChild(closeMenu);

        // Toggles
        t_noclip     = makeToggle("NoClip", g_noclip, {0, 50});
        t_orb        = makeToggle("No Orb Death", g_noOrbDeath, {0, 15});
        t_indicator  = makeToggle("Cheat Indicator", g_cheatIndicator, {0, -20});

        auto info = CCLabelBMFont::create("Drag the top blue bar to move", "chatFont.fnt");
        info->setScale(0.4f);
        info->setOpacity(150);
        info->setPosition({0, -100});
        m_panel->addChild(info);

        return true;
    }

    CCMenuItemToggler* makeToggle(const char* name, bool state, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.32f);
        label->setPosition({pos.x - 70, pos.y});
        m_panel->addChild(label);

        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto toggler = CCMenuItemToggler::create(off, on, this, menu_selector(VantaMenu::onToggle));
        toggler->setScale(0.55f);
        toggler->setPosition({pos.x + 90, pos.y});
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
    }

    void onClose(CCObject*) {
        onToggle(nullptr);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        onClose(nullptr);
    }

    // ========== DRAGGING FROM THE BLUE BAR ONLY ==========
    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto pos = this->convertTouchToNodeSpace(touch);
        auto panelPos = m_panel->getPosition();

        // Only the top bar
        if (pos.y > panelPos.y + 90 && pos.y < panelPos.y + 130 &&
            pos.x > panelPos.x - 160 && pos.x < panelPos.x + 160)
        {
            m_dragging = true;
            m_offset = pos - panelPos;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragging) return;
        auto pos = this->convertTouchToNodeSpace(touch);
        m_panel->setPosition(pos - m_offset);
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

// ====================== NOCLIP + CHEAT INDICATOR ======================
class $modify(PlayerObject) {
    void playerDestroyed(bool p0) {
        if (g_noclip) return;
        PlayerObject::playerDestroyed(p0);
    }
};

class $modify(PlayLayer) {
    CCSprite* m_indicator = nullptr;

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

        // Cheat Indicator (red circle)
        bool cheating = g_noclip || g_noOrbDeath;

        if (g_cheatIndicator && cheating) {
            if (!m_indicator) {
                m_indicator = CCSprite::createWithSpriteFrameName("player_ball_01_001.png");
                m_indicator->setColor({255, 30, 30});
                m_indicator->setScale(0.45f);
                m_indicator->setPosition({25, CCDirector::get()->getWinSize().height - 25});
                m_indicator->setOpacity(220);
                this->addChild(m_indicator, 999);
            }
            m_indicator->setVisible(true);
        } else if (m_indicator) {
            m_indicator->setVisible(false);
        }
    }
};
