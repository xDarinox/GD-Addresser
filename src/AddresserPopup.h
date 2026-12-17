#pragma once

#include "sources.h"
#include "bindings.hpp"
#include <Geode/ui/TextInput.hpp>
#include <algorithm>
#include <cctype>

class AddresserPopup : public geode::Popup {
protected:
    CCLabelBMFont* m_nothingLabel = nullptr;
    CCLabelBMFont* m_matchesLabel = nullptr;
    ScrollLayer* m_listScroll = nullptr;
    ScrollLayer* m_classScroll = nullptr;
    
    TextInput* m_classSearchInput = nullptr;
    TextInput* m_entrySearchInput = nullptr;

    std::string m_selectedClass = "";
    static inline std::string m_latestClass = "";
    std::string m_classFilter = "";
    std::string m_entryFilter = "";
    EntryType m_selectedType = EntryType::Members;

    struct ClassRowUI {
        CCLayerColor* bg = nullptr;
        CCMenuItemSpriteExtra* viewBtn = nullptr;
        CCLabelBMFont* countLabel = nullptr;
        size_t index = 0;
    };
    std::map<std::string, ClassRowUI> m_classRows;
    CCMenuItemSpriteExtra* m_membersTabBtn = nullptr;
    CCMenuItemSpriteExtra* m_functionsTabBtn = nullptr;

    std::map<std::string, ClassData> m_database;

    static std::string toLower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    }

    void initDatabase() {
        m_selectedClass = m_latestClass.empty() ? "PlayLayer" : m_latestClass;
        m_database = getGeneratedDatabase();
        if (!m_database.empty() && m_database.find(m_selectedClass) == m_database.end()) {
            m_selectedClass = m_database.begin()->first;
        }
        m_latestClass = m_selectedClass;
    }

    bool init() override {
        if (!Popup::init(440.f, 285.f)) return false;
        this->setTitle("GD Addresser");
        this->initDatabase();

        auto winSize = m_mainLayer->getContentSize();
        uintptr_t baseAddr = geode::base::get();
        
        auto leftBg = CCScale9Sprite::create("square02b_001.png");
        leftBg->setColor({50, 50, 50});
        leftBg->setContentSize({125.f, 198.f});
        leftBg->setPosition({82.f, 145.f});
        m_mainLayer->addChild(leftBg, 4);

        auto outline = CCScale9Sprite::create("square02b_002.png");
        outline->setColor({130, 64, 32});
        outline->setContentSize(leftBg->getContentSize()+ CCSize{1.f, 1.f});
        outline->setPosition(leftBg->getPosition());
        m_mainLayer->addChild(outline, 15);

        auto outline2 = CCScale9Sprite::create("square02b_002.png");
        outline2->setColor({ 153, 85, 51 });
        outline2->setContentSize(outline->getContentSize() + CCSize{3.f, 2.5f});
        outline2->setPosition(outline->getPosition());
        m_mainLayer->addChild(outline2, 15);

        auto gdBaseStr = fmt::format("GD Base: 0x{:X}", baseAddr);
        auto gdBaseLabel = CCLabelBMFont::create(gdBaseStr.c_str(), "goldFont.fnt");
        gdBaseLabel->setPositionX(outline2->getPositionX());
        gdBaseLabel->setPositionY(256.5f);
        gdBaseLabel->setAnchorPoint({ 0.f, .5f });

        auto gdBaseLabelBtn = CCMenuItemExt::createSpriteExtra(gdBaseLabel, [baseAddr](CCMenuItemSpriteExtra*) {
            clipboard::write(fmt::format("0x{:X}", baseAddr));
            Notification::create(
                fmt::format("GD base address (0x{:X}) copied", baseAddr),
                NotificationIcon::Success
            )->show();
        });
        gdBaseLabelBtn->setPosition({outline2->getPositionX(), 256.5f});
        gdBaseLabelBtn->setScale(.375f);
        gdBaseLabelBtn->m_baseScale = .375f;
        m_buttonMenu->addChild(gdBaseLabelBtn);

        CCSize leftScrollSize = {122.f, 195.f};
        m_classScroll = ScrollLayer::create(leftScrollSize);
        m_classScroll->ignoreAnchorPointForPosition(false);
        m_classScroll->setAnchorPoint({0.5f, 0.5f});
        m_classScroll->setPosition(leftBg->getPosition());
        m_mainLayer->addChild(m_classScroll, 10);

        m_classSearchInput = TextInput::create(157.f, "Search class", "bigFont.fnt");
        m_classSearchInput->setScale(0.8f);
        m_classSearchInput->setPosition({82.f, 27.f});
        m_classSearchInput->setCallback([this](std::string const& str) {
            if (str.length() > 25) {
                std::string trimmed = str.substr(0, 25);
                m_classSearchInput->setString(trimmed);
                m_classFilter = trimmed;
            }
            else m_classFilter = str;
            this->populateClasses();
        });
        m_mainLayer->addChild(m_classSearchInput, 10);

        auto tabsMenu = CCMenu::create();
        tabsMenu->setPosition({290.f, winSize.height - 44.f});
        m_mainLayer->addChild(tabsMenu, 10);

        auto memSpr = ButtonSprite::create("Members", 110, true, "bigFont.fnt", "GJ_button_01.png", 22.f, 0.45f);
        m_membersTabBtn = CCMenuItemExt::createSpriteExtra(memSpr, [this](CCMenuItemSpriteExtra*) {
            m_selectedType = EntryType::Members;
            this->updateButtonsVisuals();
            this->populateAddresses();
        });
        m_membersTabBtn->setPosition({-65.f, 0.f});
        tabsMenu->addChild(m_membersTabBtn);

        auto funcSpr = ButtonSprite::create("Functions", 110, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.45f);
        m_functionsTabBtn = CCMenuItemExt::createSpriteExtra(funcSpr, [this](CCMenuItemSpriteExtra*) {
            m_selectedType = EntryType::Functions;
            this->updateButtonsVisuals();
            this->populateAddresses();
        });
        m_functionsTabBtn->setPosition({65.f, 0.f});
        tabsMenu->addChild(m_functionsTabBtn);

        m_entrySearchInput = TextInput::create(360.f, "Search member or function", "bigFont.fnt");
        m_entrySearchInput->setScale(0.75f);
        m_entrySearchInput->setPosition({290.f, winSize.height - 71.f});
        m_entrySearchInput->setCallback([this](std::string const& str) {
            if (str.length() > 100) {
                std::string trimmed = str.substr(0, 100);
                m_entrySearchInput->setString(trimmed);
                m_entryFilter = trimmed;
            } else m_entryFilter = str;
            this->populateAddresses();
        });
        m_mainLayer->addChild(m_entrySearchInput, 10);

        float posRightX = 290.f;
        float posRightY = 107.f;
        CCSize scrollSize = {268.f, 180.f};

        m_listScroll = ScrollLayer::create(scrollSize);
        m_listScroll->ignoreAnchorPointForPosition(false);
        m_listScroll->setAnchorPoint({0.5f, 0.5f});
        m_listScroll->setPosition({posRightX, posRightY});
        m_listScroll->m_contentLayer->setLayout(
            ColumnLayout::create()
                ->setGap(0.f)
                ->setAxisReverse(true)
                ->setAxisAlignment(AxisAlignment::End)
                ->setAutoGrowAxis(scrollSize.height)
        );
        m_mainLayer->addChild(m_listScroll, 2);

        auto listBg = CCLayerColor::create({194, 114, 62, 255}, m_listScroll->m_contentLayer->getContentWidth() + 1.f, m_listScroll->m_contentLayer->getContentHeight() + 1.f);
        listBg->setPositionX(155.f);
        listBg->setPositionY(17.5f);
        m_mainLayer->addChild(listBg);

        auto leftBorder = CCSprite::createWithSpriteFrameName("GJ_commentSide_001.png");
        leftBorder->setPosition({154.f, posRightY});
        leftBorder->setScaleX(.75f);
        leftBorder->setScaleY(5.5f);
        m_mainLayer->addChild(leftBorder, 2);

        auto rightBorder = CCSprite::createWithSpriteFrameName("GJ_commentSide_001.png");
        rightBorder->setPosition({426.f, posRightY});
        rightBorder->setScaleX(leftBorder->getScaleX());
        rightBorder->setScaleY(leftBorder->getScaleY());
        rightBorder->setFlipX(true);
        m_mainLayer->addChild(rightBorder, 2);

        auto topBorder = CCSprite::createWithSpriteFrameName("GJ_commentTop_001.png");
        topBorder->setPositionX(posRightX);
        topBorder->setPositionY(posRightY + (scrollSize.height / 2.f) - 3.f);
        topBorder->setScale(.785f);
        m_mainLayer->addChild(topBorder, 3);

        auto bottomBorder = CCSprite::createWithSpriteFrameName("GJ_commentTop_001.png");
        bottomBorder->setPositionX(posRightX);
        bottomBorder->setPositionY(20.f);
        bottomBorder->setScale(topBorder->getScale());
        bottomBorder->setFlipY(true);
        m_mainLayer->addChild(bottomBorder, 3);

        m_nothingLabel = CCLabelBMFont::create("Nothing found", "bigFont.fnt");
        m_nothingLabel->setScale(0.35f);
        m_nothingLabel->setAnchorPoint({0.5f, 0.5f});
        m_nothingLabel->setPositionX(m_listScroll->getPositionX());
        m_nothingLabel->setPositionY(m_listScroll->getPositionY());
        m_nothingLabel->setVisible(false);
        m_mainLayer->addChild(m_nothingLabel, 1);

        m_matchesLabel = CCLabelBMFont::create("No matches", "goldFont.fnt");
        m_matchesLabel->setPositionX(m_mainLayer->getContentWidth() - 10.f);
        m_matchesLabel->setPositionY(m_mainLayer->getContentHeight() - 23.5f);
        m_matchesLabel->setAnchorPoint({ 1.f, .5f });
        m_matchesLabel->setScale(.45f);
        m_mainLayer->addChild(m_matchesLabel);

        this->populateClasses();
        this->populateAddresses();
        return true;
    }

    void updateButtonsVisuals() {
        for (auto& [name, rowUI] : m_classRows) {
            bool isSelected = (name == m_selectedClass);
            if (rowUI.bg) {
                ccColor4B color = isSelected ? ccColor4B{82, 71, 120, 255} : ((rowUI.index % 2 == 0) ? ccColor4B{50, 50, 50, 255} : ccColor4B{75, 75, 75, 255});
                rowUI.bg->setColor({color.r, color.g, color.b});
            }

            if (rowUI.countLabel && m_database.find(name) != m_database.end()) {
                auto const& classData = m_database[name];
                size_t countSize = (m_selectedType == EntryType::Members)
                    ? classData.members.size()
                    : classData.functions.size();

                std::string countsStr = fmt::format(
                    "{} {}{}",
                    countSize,
                    m_selectedType == EntryType::Members ? "member" : "function",
                    countSize != 1 ? "s" : ""
                );
                rowUI.countLabel->setString(countsStr.c_str());
            }
        }

        if (m_membersTabBtn && m_functionsTabBtn) {
            const char* memTex = (m_selectedType == EntryType::Members) ? "GJ_button_01.png" : "GJ_button_05.png";
            const char* funcTex = (m_selectedType == EntryType::Functions) ? "GJ_button_01.png" : "GJ_button_05.png";

            m_membersTabBtn->setNormalImage(ButtonSprite::create("Members", 110, true, "bigFont.fnt", memTex, 22.f, 0.45f));
            m_functionsTabBtn->setNormalImage(ButtonSprite::create("Functions", 110, true, "bigFont.fnt", funcTex, 22.f, 0.45f));
        }
    }

    void populateClasses() {
        if (!m_classScroll) return;
        m_classScroll->m_contentLayer->removeAllChildrenWithCleanup(true);
        m_classRows.clear();

        std::string lowerFilter = toLower(m_classFilter);
        std::vector<std::string> filteredClasses;

        for (auto const& [className, data] : m_database) {
            if (lowerFilter.empty() || toLower(className).find(lowerFilter) != std::string::npos) {
                filteredClasses.push_back(className);
            }
        }

        CCSize leftScrollSize = m_classScroll->getContentSize();
        float itemHeight = 28.f;
        float totalHeight = std::max(leftScrollSize.height, filteredClasses.size() * itemHeight);
        m_classScroll->m_contentLayer->setContentSize({leftScrollSize.width, totalHeight});

        float currentY = totalHeight - itemHeight;
        for (size_t i = 0; i < filteredClasses.size(); ++i) {
            auto const& className = filteredClasses[i];
            auto const& classData = m_database[className];
            bool isSelected = (className == m_selectedClass);

            auto row = CCNode::create();
            row->setContentSize({leftScrollSize.width, itemHeight});
            row->setPosition({0.f, currentY});

            ccColor4B bgColor = isSelected ? ccColor4B{82, 71, 120, 255} : ((i % 2 == 0) ? ccColor4B{50, 50, 50, 255} : ccColor4B{75, 75, 75, 255});
            auto rowBg = CCLayerColor::create(bgColor, leftScrollSize.width, itemHeight);
            row->addChild(rowBg);

            auto separator = CCLayerColor::create({0, 0, 0, 80}, leftScrollSize.width, 0.5f);
            row->addChild(separator, 1);

            auto nameLabel = CCLabelBMFont::create(className.c_str(), "goldFont.fnt");
            nameLabel->limitLabelWidth(111.5f, 0.42f, 0.16f);
            nameLabel->setAnchorPoint({0.f, 0.5f});
            nameLabel->setPosition({5.f, 19.5f});
            row->addChild(nameLabel, 1);

            int countSize = 0;
            if (m_selectedType == EntryType::Members) countSize = classData.members.size();
            else countSize = classData.functions.size();

            std::string countsStr = fmt::format(
                "{} {}{}",
                countSize,
                m_selectedType == EntryType::Members ? "member" : "function",
                countSize != 1 ? "s" : ""
            );
            
            auto countLabel = CCLabelBMFont::create(countsStr.c_str(), "chatFont.fnt");
            countLabel->limitLabelWidth(76.f, 0.45f, 0.2f);
            countLabel->setColor({255, 255, 255});
            countLabel->setOpacity(185);
            countLabel->setAnchorPoint({0.f, 0.5f});
            countLabel->setPosition({5.f, 8.5f});
            row->addChild(countLabel, 1);

            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, 0.f});
            row->addChild(rowMenu, 2);

            const char* btnTex = isSelected ? "GJ_button_01.png" : "GJ_button_05.png";
            auto viewSpr = ButtonSprite::create("View", 36, true, "bigFont.fnt", btnTex, 20.f, 0.4f);
            viewSpr->setCascadeOpacityEnabled(true);
            viewSpr->setOpacity(0);

            auto viewBtn = CCMenuItemExt::createSpriteExtra(viewSpr, [this, className](CCMenuItemSpriteExtra*) {
                m_selectedClass = className;
                m_latestClass = className;
                this->updateButtonsVisuals();
                this->populateAddresses();
            });
            viewBtn->setScale(0.72f);
            viewBtn->m_baseScale = 0.72f;
            viewBtn->setPosition({0.f, 0.f});
            viewBtn->ignoreAnchorPointForPosition(true);
            viewBtn->setContentSize({leftScrollSize.width + 47.f, itemHeight + 10.f});
            rowMenu->addChild(viewBtn);

            m_classRows[className] = ClassRowUI{rowBg, viewBtn, countLabel, i};
            m_classScroll->m_contentLayer->addChild(row);
            currentY -= itemHeight;
        }

        m_classScroll->moveToTop();
    }

    void populateAddresses() {
        m_listScroll->m_contentLayer->removeAllChildrenWithCleanup(true);

        if (m_database.find(m_selectedClass) == m_database.end()) return;

        uintptr_t baseAddr = geode::base::get();
        auto const& classData = m_database[m_selectedClass];
        auto const& entries = (m_selectedType == EntryType::Members) ? classData.members : classData.functions;
        std::string lowerFilter = toLower(m_entryFilter);
        size_t visibleIndex = 0;
        auto count = entries.size();

        for (size_t i = 0; i < count; ++i) {
            auto const& item = entries[i];

            if (count == 0) m_nothingLabel->setVisible(true);
            else m_nothingLabel->setVisible(false);

            if (!lowerFilter.empty() && toLower(item.name).find(lowerFilter) == std::string::npos) continue;
    
            uintptr_t realAddr = baseAddr + item.offset;

            auto row = CCNode::create();
            row->setContentSize({268.f, 30.f});

            ccColor4B bgColor = (visibleIndex % 2 == 0) ? ccColor4B{161, 88, 44, 255} : ccColor4B{194, 114, 62, 255};
            visibleIndex++;

            auto rowBg = CCLayerColor::create(bgColor, 268.f, 30.f);
            row->addChild(rowBg);

            auto separator = CCLayerColor::create({0, 0, 0, 80}, 268.f, .5f);
            row->addChild(separator, 1);

            auto nameLabel = CCLabelBMFont::create(item.name.c_str(), "bigFont.fnt");
            nameLabel->limitLabelWidth(165.f, 0.35f, 0.15f);
            nameLabel->setAnchorPoint({0.f, 0.5f});
            nameLabel->setPosition({10.f, 21.5f});
            row->addChild(nameLabel, 1);

            auto offsetLabel = CCLabelBMFont::create(fmt::format("Offset: 0x{:X}", item.offset).c_str(), "goldFont.fnt");
            offsetLabel->setScale(0.4f);
            offsetLabel->setAnchorPoint({0.f, 0.5f});
            offsetLabel->setPosition({10.f, 10.f});
            row->addChild(offsetLabel, 1);

            float offsetRightX = offsetLabel->getPositionX() + offsetLabel->getScaledContentSize().width + 4.f;
            auto realLabel = CCLabelBMFont::create(fmt::format("0x{:X}", realAddr).c_str(), "chatFont.fnt");
            realLabel->setScale(0.475f);
            realLabel->setColor({0, 0, 0});
            realLabel->setOpacity(150);
            realLabel->setAnchorPoint({0.f, 0.5f});
            realLabel->setPosition({offsetRightX, 9.f});
            row->addChild(realLabel, 1);

            /* === row cell button === */
            auto rowMenu = CCMenu::create();
            rowMenu->setPosition({0.f, 0.f});
            row->addChild(rowMenu, 2);

            std::string copyText = fmt::format("0x{:X}", item.offset);

            /* === info button === */
            auto infoSprite = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
            auto infoBtn = CCMenuItemExt::createSpriteExtra(infoSprite, [this, item](CCMenuItemSpriteExtra*) {
                std::string titleText = fmt::format("{} Info", m_selectedType == EntryType::Members ? "Member" : "Function");
                std::string bodyText = fmt::format(
                    "<cy>Class:</c> {}\n<cc>{}:</c> {}\n<cg>Offset:</c> 0x{:X}\n<cl>Address:</c> 0x{:X}",
                    m_selectedClass,
                    m_selectedType == EntryType::Members ? "Member" : "Function",
                    item.name,
                    item.offset,
                    geode::base::get() + item.offset
                );

                std::string bodyTextClean;
                bool inTag = false;
                for (char c : bodyText) {
                    if (c == '<') { inTag = true; continue; }
                    if (c == '>') { inTag = false; continue; }
                    if (!inTag) bodyTextClean += c;
                }

                createQuickPopup(
                    titleText.c_str(),
                    bodyText,
                    "Back", "Copy",
                    [bodyTextClean, item](auto, bool btn2) {
                        if (btn2) {
                            clipboard::write(bodyTextClean);
                            Notification::create(
                                fmt::format("{} info copied", item.name),
                                NotificationIcon::Success
                            )->show();
                        }
                    }
                );
            });

            float offsetNameX = nameLabel->getPositionX() + nameLabel->getScaledContentSize().width + 8.f;
            infoBtn->setScale(.45f);
            infoBtn->m_baseScale = .45f;
            infoBtn->setPositionX(offsetNameX);
            infoBtn->setPositionY(nameLabel->getPositionY());
            rowMenu->addChild(infoBtn);

            /* === copy button === */
            auto displayName = item.isFunction ? (item.name + "()") : item.name;
            auto copySpr = ButtonSprite::create("Copy", 42, true, "bigFont.fnt", "GJ_button_01.png", 24.f, 0.45f);
            auto copyBtn = CCMenuItemExt::createSpriteExtra(copySpr, [copyText, displayName](CCMenuItemSpriteExtra*) {
                clipboard::write(copyText);
                Notification::create(
                    fmt::format("{} ({}) copied", displayName, copyText),
                    NotificationIcon::Success
                )->show();
            });
            copyBtn->setScale(.85f);
            copyBtn->m_baseScale = .85f;
            copyBtn->setPosition({236.f, 15.f});
            rowMenu->addChild(copyBtn);

            m_listScroll->m_contentLayer->addChild(row);
        }

        if (visibleIndex == 0) {
            m_nothingLabel->setString(entries.empty() ? "Nothing here" : "No matches");
            m_nothingLabel->setVisible(true);
            m_matchesLabel->setVisible(false);
        } else {
            m_nothingLabel->setVisible(false);
            m_matchesLabel->setVisible(true);
            m_matchesLabel->setString(fmt::format("{} matches", visibleIndex).c_str());
        }

        m_listScroll->m_contentLayer->updateLayout();
        m_listScroll->moveToTop();
    }

public:
    static AddresserPopup* create() {
        auto ret = new AddresserPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};