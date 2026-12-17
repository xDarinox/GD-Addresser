#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "AddresserPopup.h"

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto icon = CCSprite::create("finder.png"_spr);
            auto sprite = CircleButtonSprite::create(icon, CircleBaseColor::Green, CircleBaseSize::MediumAlt);
            auto button = CCMenuItemExt::createSpriteExtra(sprite, [](CCMenuItemSpriteExtra*) {
                AddresserPopup::create()->show();
            });
            menu->addChild(button);
            menu->updateLayout();
        }
        return true;
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        if (key == enumKeyCodes::KEY_F10) AddresserPopup::create()->show();
        MenuLayer::keyDown(key, timestamp);
    }
};