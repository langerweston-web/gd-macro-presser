#include "playback/PlaybackController.hpp"
#include "ui/MacroPanel.hpp"

#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemSpriteExtra.hpp>
#include <Geode/loader/Mod.hpp>

using namespace geode::prelude;
using namespace peko;

namespace {
uint64_t readAttemptFrame(GJBaseGameLayer* self) {
    return static_cast<uint64_t>(self->m_gameState.m_currentProgress);
}

class OpticalFlashLayer : public CCLayerColor {
public:
    static OpticalFlashLayer* create() {
        auto ret = new OpticalFlashLayer();
        if (ret->initWithColor(ccc4(255, 255, 255, 255), 28.f, 28.f)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void updateFlash(float) {
        this->setVisible(PlaybackController::get().opticalFlashActive());
    }
};

void levelIdentity(GJGameLevel* level, int& idOut, std::string& nameOut) {
    idOut = 0;
    nameOut = "level";
    if (!level) return;
    idOut = static_cast<int>(level->m_levelID);
    nameOut = std::string(level->m_levelName);
}
} // namespace

class $modify(PekoPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto btnSpr = CCSprite::createWithSpriteFrameName("GJ_playBtn2_001.png");
        if (!btnSpr) {
            btnSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        }
        if (btnSpr) btnSpr->setScale(0.55f);
        auto btn = CCMenuItemSpriteExtra::create(
            btnSpr, this, menu_selector(PekoPauseLayer::onPekoActuator)
        );
        btn->setID("peko-actuator-btn"_spr);

        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else if (auto menu = this->getChildByID("left-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        else {
            auto menu = CCMenu::create();
            menu->setPosition({30.f, CCDirector::sharedDirector()->getWinSize().height - 40.f});
            menu->addChild(btn);
            menu->setID("peko-actuator-menu"_spr);
            this->addChild(menu);
        }
    }

    void onPekoActuator(CCObject*) {
        if (auto panel = MacroPanel::create()) panel->show();
    }
};

class $modify(PekoPlayLayer, PlayLayer) {
    struct Fields {
        OpticalFlashLayer* flash = nullptr;
        bool entered = false;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        if (Mod::get()->getSettingValue<bool>("optical-sync")) {
            auto flash = OpticalFlashLayer::create();
            if (flash) {
                flash->setID("peko-optical-flash"_spr);
                flash->setAnchorPoint({0.f, 1.f});
                auto win = CCDirector::sharedDirector()->getWinSize();
                flash->setPosition({4.f, win.height - 4.f});
                flash->setVisible(false);
                flash->schedule(schedule_selector(OpticalFlashLayer::updateFlash), 0.016f);
                this->addChild(flash, 999);
                m_fields->flash = flash;
            }
        }

        int id = 0;
        std::string name;
        levelIdentity(level, id, name);
        PlaybackController::get().onLevelEnter(id, name);
        m_fields->entered = true;
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        PlaybackController::get().onLevelReset();
    }

    void loadFromCheckpoint(CheckpointObject* checkpoint) {
        PlayLayer::loadFromCheckpoint(checkpoint);
        PlaybackController::get().onCheckpointLoad(readAttemptFrame(this));
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        PlaybackController::get().onPlayerDeath();
    }

    void onQuit() {
        PlaybackController::get().onLevelExit();
        PlayLayer::onQuit();
    }
};

class $modify(PekoGJBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);
        if (typeinfo_cast<PlayLayer*>(this)) {
            PlaybackController::get().onFrame(readAttemptFrame(this));
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (button == 1) {
            PlaybackController::get().onPlayerJump(!isPlayer1, down);
        }
    }
};

$on_mod(Loaded) {
    auto dir = PlaybackController::get().macrosDir();
    log::info("Peko Actuator loaded. Macros folder: {}", dir);
}
