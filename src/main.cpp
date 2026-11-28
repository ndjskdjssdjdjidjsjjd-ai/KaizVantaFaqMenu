#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        // Simple test so you know the mod is loaded
        auto label = CCLabelBMFont::create("VantaMenu Loaded", "bigFont.fnt");
        label->setScale(0.4f);
        label->setPosition({100, 30});
        label->setOpacity(180);
        this->addChild(label);

        return true;
    }
};
