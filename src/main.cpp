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

// ====================== SETTINGS ======================
bool g_noclip = false;
bool g_noOrbDeath = false;
bool g_cheatIndicator = true;
bool g_showFPS = false;
bool g_showCPS = false;
bool g_showAttempts = false;
bool g_showNoclipDeaths = false;

int g_noclipDeaths = 0;
std::string g_currentBG = "Default";

// ====================== MOD MENU ======================
class VantaMenu : public CCLayer {
protected:
    CCNode* m_panel = nullptr;
    bool m_isDragging = false;
    CCPoint m_touchOffset;

public:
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

        auto winSize = CCDirector::get()->getWinSize();

        // === PANEL ===
        m_panel = CCNode::create();
        m_panel->setPosition(winSize / 2);
        this->addChild(m_panel);

        auto bg = CCScale9Sprite::create("GJ_square02.png");
        bg->setContentSize({380, 340});
        m_panel->addChild(bg);

        // Title (this area is used for dragging)
        auto title = CCLabelBMFont::create("Vanta Menu", "bigFont.fnt");
        title->setScale(0.55f);
        title->setPosition({0, 145});
        title->setID("drag-area");
        m_panel->addChild(title);

        // Close button
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this, menu_selector(VantaMenu::onClose)
        );
        closeBtn->setPosition({165, 150});

        auto topMenu = CCMenu::create(closeBtn, nullptr);
        topMenu->setPosition({0, 0});
        m_panel->addChild(topMenu);

        // ========== LEFT TOGGLES ==========
        createToggle("NoClip", &g_noclip, {-145, 100});
        createToggle("No Orb Death", &g_noOrbDeath, {-145, 70});
        createToggle("Cheat Indicator", &g_cheatIndicator, {-145, 40});

        // ========== RIGHT TOGGLES ==========
        createToggle("Show FPS", &g_showFPS, {20, 100});
        createToggle("Show CPS", &g_showCPS, {20, 70});
        createToggle("Show Attempts", &g_showAttempts, {20, 40});
        createToggle("NoClip Deaths", &g_showNoclipDeaths, {20, 10});

        // ========== BACKGROUND SECTION ==========
        auto bgLabel = CCLabelBMFont::create("Background", "bigFont.fnt");
        bgLabel->setScale(0.35f);
        bgLabel->setPosition({0, -40});
        m_panel->addChild(bgLabel);

        createBGButton("Default", {-140, -80});
        createBGButton("Summer", {-70, -80});
        createBGButton("Winter", {0, -80});
        createBGButton("Fire", {70, -80});
        createBGButton("Spring", {140, -80});
        createBGButton("Galaxy", {-70, -115});
        createBGButton("Custom", {0, -115});

        // Hint
        auto hint = CCLabelBMFont::create("Hold title to drag", "chatFont.fnt");
        hint->setScale(0.45f);
        hint->setOpacity(140);
        hint->setPosition({0, -150});
        m_panel->addChild(hint);

        return true;
    }

    void createToggle(const char* text, bool* value, CCPoint pos) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(0.28f);
        label->setAnchorPoint({0, 0.5f});
        label->setPosition(pos);
        m_panel->addChild(label);

        auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
        auto onSpr  = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

        auto toggler = CCMenuItemToggler::create(offSpr, onSpr, this, menu_selector(VantaMenu::onToggle));
        toggler->setScale(0.55f);
        toggler->setPosition({pos.x + 155, pos.y});
        toggler->toggle(*value);
        toggler->setUserData(value);

        auto menu = CCMenu::create(toggler, nullptr);
        menu->setPosition({0, 0});
        m_panel->addChild(menu);
    }

    void createBGButton(const char* name, CCPoint pos) {
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create(name, "bigFont.fnt", "GJ_button_04.png", 0.35f),
            this, menu_selector(VantaMenu::onSelectBG)
        );
        btn->setPosition(pos);
        btn->setUserObject(CCString::create(name));

        auto menu = CCMenu::create(btn, nullptr);
        menu->setPosition({0, 0});
        m_panel->addChild(menu);
    }

    void onToggle(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool* ptr = reinterpret_cast<bool*>(toggler->getUserData());
        if (ptr) {
            *ptr = !(*ptr);
        }
    }

    void onSelectBG(CCObject* sender) {
        auto btn = static_cast<CCMenuItemSpriteExtra*>(sender);
        auto name = static_cast<CCString*>(btn->getUserObject())->getCString();
        g_currentBG = name;

        Notification::create(fmt::format("Background set to: {}", name), NotificationIcon::Success)->show();
    }

    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }

    void keyBackClicked() override {
        this->removeFromParentAndCleanup(true);
    }

    // ========== DRAGGING (only from title area) ==========
    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        auto pos = this->convertTouchToNodeSpace(touch);
        auto panelPos = m_panel->getPosition();

        // Only start dragging if touching near the title
        if (pos.y > panelPos.y + 110 && pos.y < panelPos.y + 165 &&
            pos.x > panelPos.x - 160 && pos.x < panelPos.x + 160)
        {
            m_isDragging = true;
            m_touchOffset = pos - panelPos;
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_isDragging) return;
        auto pos = this->convertTouchToNodeSpace(touch);
        m_panel->setPosition(pos - m_touchOffset);
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        m_isDragging = false;
    }
};

// ====================== HELPER ======================
void openVantaMenu() {
    if (auto scene = CCDirector::get()->getRunningScene()) {
        if (auto menu = VantaMenu::create()) {
            scene->addChild(menu, 9999);
        }
    }
}

// ====================== MAIN MENU ======================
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

    void onOpen(CCObject*) {
        openVantaMenu();
    }
};

// ====================== PAUSE MENU ======================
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

    void onOpen(CCObject*) {
        openVantaMenu();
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
