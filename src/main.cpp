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

// ====================== GLOBAL SETTINGS ======================
bool g_noclip = false;
bool g_noOrbDeath = false;
bool g_cheatIndicator = true;
bool g_showFPS = true;
bool g_showCPS = true;
bool g_showAttempts = true;
bool g_showNoclipDeaths = true;

int g_noclipDeaths = 0;

// ====================== MOD MENU ======================
class VantaMenu : public CCLayer {
protected:
    CCNode* m_panel = nullptr;
    bool m_dragging = false;
    CCPoint m_dragOffset;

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
        this->setTouchPriority(-999); // Make sure it receives touches

        auto winSize = CCDirector::get()->getWinSize();

        // Panel
        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({340, 300});
        bg->setID("panel-bg");
        m_panel->addChild(bg);

        // Title
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.5f);
        title->setPosition({0, 125});
        m_panel->addChild(title);

        // Close button
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        closeBtn->setPosition({145, 130});

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({0, 0});
        closeMenu->addChild(closeBtn);
        m_panel->addChild(closeMenu);

        // ===== TOGGLES =====
        float startY = 85.f;
        float leftX = -130.f;
        float rightX = 20.f;

        createToggle("NoClip", &g_noclip, {leftX, startY});
        createToggle("No Orb Death", &g_noOrbDeath, {leftX, startY - 28});
        createToggle("Cheat Indicator", &g_cheatIndicator, {leftX, startY - 56});

        createToggle("Show FPS", &g_showFPS, {rightX, startY});
        createToggle("Show CPS", &g_showCPS, {rightX, startY - 28});
        createToggle("Show Attempts", &g_showAttempts, {rightX, startY - 56});
        createToggle("NoClip Deaths", &g_showNoclipDeaths, {rightX, startY - 84});

        // Drag hint
        auto hint = CCLabelBMFont::create("Drag the menu to move it", "chatFont.fnt");
        hint->setScale(0.5f);
        hint->setOpacity(150);
        hint->setPosition({0, -120});
        m_panel->addChild(hint);

        return true;
    }

    void createToggle(const char* name, bool* value, CCPoint pos) {
        auto label = CCLabelBMFont::create(name, "bigFont.fnt");
        label->setScale(0.28f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition(pos);
        m_panel->addChild(label);

        auto off = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto on  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto toggler = CCMenuItemToggler::create(off, on, this, menu_selector(VantaMenu::onToggle));
        toggler->setScale(0.55f);
        toggler->setPosition({pos.x + 140, pos.y});
        toggler->toggle(*value);
        toggler->setUserData(value); // store pointer to the bool

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        menu->addChild(toggler);
        m_panel->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool* ptr = static_cast<bool*>(toggler->getUserData());
        if (ptr) {
            *ptr = !(*ptr); // flip the real value
        }
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->removeFromParentAndCleanup(true);
    }

    // ========== DRAGGING ==========
    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto touchPos = this->convertTouchToNodeSpace(touch);
        auto panelPos = m_panel->getPosition();
        CCSize size = {340, 300};

        // Check if touch is inside the panel
        if (touchPos.x >= panelPos.x - size.width/2 &&
            touchPos.x <= panelPos.x + size.width/2 &&
            touchPos.y >= panelPos.y - size.height/2 &&
            touchPos.y <= panelPos.y + size.height/2)
        {
            m_dragging = true;
            m_dragOffset = touchPos - panelPos;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_dragging) return;

        auto touchPos = this->convertTouchToNodeSpace(touch);
        m_panel->setPosition(touchPos - m_dragOffset);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_dragging = false;
    }
};

// ====================== OPEN BUTTON ======================
void openVantaMenu() {
    if (auto menu = VantaMenu::create()) {
        CCDirector::get()->getRunningScene()->addChild(menu, 9999);
    }
}

// ====================== MAIN MENU BUTTON ======================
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
            this->addChild(menu, 100);
        }
        return true;
    }

    void onOpenMenu(CCObject*) {
        openVantaMenu();
    }
};

// ====================== PAUSE MENU BUTTON ======================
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
            this->addChild(menu, 100);
        }
    }

    void onOpenMenu(CCObject*) {
        openVantaMenu();
    }
};

// ====================== ACTUAL NOCLIP ======================
class $modify(PlayerObject) {
    void playerDestroyed(bool p0) {
        if (g_noclip) return; // ignore death
        PlayerObject::playerDestroyed(p0);
    }
};

class $modify(PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (g_noclip) {
            g_noclipDeaths++;
            return; // prevent death
        }

        // Simple No Orb Death
        if (g_noOrbDeath && object) {
            int id = object->m_objectID;
            if (id >= 36 && id <= 39) return; // orbs
        }

        PlayLayer::destroyPlayer(player, object);
    }

    void resetLevel() {
        g_noclipDeaths = 0;
        PlayLayer::resetLevel();
    }
};
