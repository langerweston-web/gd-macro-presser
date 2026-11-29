#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>

class MacroPanel : public geode::Popup<> {
protected:
    cocos2d::CCLabelBMFont* m_detail = nullptr;
    geode::ScrollLayer* m_list = nullptr;

    bool setup() override;
    void refreshList();
    void refreshStatus();
    void onStatusTick(float dt);

    void onRefresh(cocos2d::CCObject*);
    void onTogglePlay(cocos2d::CCObject*);
    void onConnect(cocos2d::CCObject*);
    void onDiscover(cocos2d::CCObject*);
    void onTest(cocos2d::CCObject*);
    void onCalibrate(cocos2d::CCObject*);
    void onOpenFolder(cocos2d::CCObject*);
    void onPickMacro(cocos2d::CCObject*);
    void onExportPam(cocos2d::CCObject*);
    void onUploadPam(cocos2d::CCObject*);

public:
    static MacroPanel* create();
};
