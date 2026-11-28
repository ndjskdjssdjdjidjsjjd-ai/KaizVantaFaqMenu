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

int g_noclipDeaths = 0;

// ====================== SIMPLE WORKING MENU ======================
class VantaMenu : public CCLayer {
public:
    CCNode* m_panel = nullptr;
    bool m_dragging = false;
    CCPoint m_offset;

    CCMenuItemToggler* m_noclipToggle = nullptr;
    CCMenuItemToggler* m_orbToggle = nullptr;
    CCMenuItemToggler* m_indicatorToggle = nullptr;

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

        // Panel
        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({300, 220});
        m_panel->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.5f);
        title->setPosition({0, 85});
        m_panel->addChild(title);

        // Close
        auto close = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        close->setPosition({125, 90});
        auto closeMenu = CCMenu::create(close, nullptr);
        closeMenu->setPosition({0, 0});
        m_panel->addChild(closeMenu);

        // ===== TOGGLES =====
        m_noclipToggle = createToggle("NoClip", g_noclip, {0, 35});
        m_orbToggle = createToggle("No Orb Death", g_noOrbDeath, {0, 0});
        m_indicatorToggle = createToggle("Cheat Indicator", g_cheatIndicator, {0, -35});

        // Hint
        auto hint = CCLabelBMFont::create("Drag anywhere on the menu", "chatFont.fnt");
        hint->setScale(0.4f);
        hint->setOpacity(160);
        hint->setPosition({0, -85});
        m_panel->addChild(hint);

        return true;
    }

    CCMenuItemToggler* createToggle(const char* name, bool current, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.35f);
        label->setPosition({pos.x - 60, pos.y});
        m_panel->addChild(label);

        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto toggler = CCMenuItemToggler::create(off, on, this, menu_selector(VantaMenu::onToggle));
        toggler->setScale(0.6f);
        toggler->setPosition({pos.x + 80, pos.y});
        toggler->toggle(current);

        auto menu = CCMenu::create(toggler, nullptr);
        menu->setPosition({0, 0});
        m_panel->addChild(menu);

        return toggler;
    }

    void onToggle(CCObject* sender) {
        // Update the real values from the toggles
        if (m_noclipToggle) g_noclip = m_noclipToggle->isToggled();
        if (m_orbToggle) g_noOrbDeath = m_orbToggle->isToggled();
        if (m_indicatorToggle) g_cheatIndicator = m_indicatorToggle->isToggled();
    }

    void onClose(CCObject*) {
        // Force update values one last time
        onToggle(nullptr);
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        onClose(nullptr);
    }

    // ========== DRAGGING ==========
    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto pos = this->convertTouchToNodeSpace(touch);
        auto p = m_panel->getPosition();
        CCSize size = {300, 220};

        if (pos.x > p.x - size.width/2 && pos.x < p.x + size.width/2 &&
            pos.y > p.y - size.height/2 && pos.y < p.y + size.height/2)
        {
            m_dragging = true;
            m_offset = pos - p;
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

// ====================== OPEN MENU ======================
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
};
