#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <set>
#include <utility>
#include <algorithm>
#include <string>

using namespace geode::prelude;

struct DecoTheme {
    std::string name;
    int bgR, bgG, bgB;
    int mainR, mainG, mainB;
    int glowR, glowG, glowB;
    int topDetailID;
    bool floatingAccents;
    bool hangingChains;
};

class UniversalAIBuilderPopup : public geode::Popup {
protected:
    geode::TextInput* m_chatInput = nullptr;
    CCLabelBMFont* m_chatReplyLabel = nullptr;

    bool init() {
        if (!Popup::init(395.f, 200.f)) return false;

        this->setTitle("Universal AI Level Builder");
        auto winSize = m_mainLayer->getContentSize();

        m_chatReplyLabel = CCLabelBMFont::create(
            "Ask for ANY layout or deco! Ex: 'fast lunar wave & ship' or 'demon ball timings'",
            "chatFont.fnt"
        );
        m_chatReplyLabel->setScale(0.65f);
        m_chatReplyLabel->setPosition({winSize.width / 2, winSize.height / 2 + 12.f});
        m_mainLayer->addChild(m_chatReplyLabel);

        m_chatInput = geode::TextInput::create(280.f, "Describe any layout & style...", "chatFont.fnt");
        m_chatInput->setPosition({winSize.width / 2 - 35.f, 45.f});
        m_mainLayer->addChild(m_chatInput);

        auto sendSpr = ButtonSprite::create("Build", "goldFont.fnt", "GJ_button_01.png", 0.7f);
        auto sendBtn = CCMenuItemSpriteExtra::create(
            sendSpr, this, menu_selector(UniversalAIBuilderPopup::onSendMessage)
        );
        sendBtn->setPosition({winSize.width - 45.f, 45.f});
        m_buttonMenu->addChild(sendBtn);

        return true;
    }

    int getCameraStartX(LevelEditorLayer* editor) {
        float camX = -editor->m_objectLayer->getPositionX() + 150.f;
        return std::max(300, ((int)camX / 30) * 30);
    }

    void appendSpeedPortal(std::string& out, int x, int y, const std::string& msg) {
        if (msg.find("4x") != std::string::npos || msg.find("insane") != std::string::npos)
            out += fmt::format("1,1334,2,{},3,{};", x, y);
        else if (msg.find("3x") != std::string::npos || msg.find("fast") != std::string::npos)
            out += fmt::format("1,203,2,{},3,{};", x, y);
        else if (msg.find("2x") != std::string::npos)
            out += fmt::format("1,202,2,{},3,{};", x, y);
        else if (msg.find("slow") != std::string::npos)
            out += fmt::format("1,200,2,{},3,{};", x, y);
    }

    void addCubeOrRobotChunk(std::string& out, int& x, int& y, bool hard, bool isRobot) {
        out += fmt::format("1,{},2,{},3,{};", isRobot ? 745 : 12, x, y + 30);
        x += 60;

        for (int i = 0; i < 3; i++) out += fmt::format("1,1,2,{},3,{};", x + i * 30, y);
        out += fmt::format("1,35,2,{},3,{};", x + 60, y + 30);
        x += 150;
        y += 90;
        out += fmt::format("1,36,2,{},3,{};", x, y);

        x += 120;
        for (int i = 0; i < 4; i++) {
            out += fmt::format("1,1,2,{},3,{};1,1,2,{},3,{};", x + i * 30, y, x + i * 30, y - 30);
        }
        if (hard) out += fmt::format("1,39,2,{},3,{};", x + 60, y + 30);

        x += 180;
        out += fmt::format("1,84,2,{},3,{};", x, y);
        y = 105;
        x += 90;
        for (int i = 0; i < 3; i++) out += fmt::format("1,1,2,{},3,{};", x + i * 30, y);
        x += 120;
    }

    void addShipOrUfoChunk(std::string& out, int& x, int& y, bool hard, bool isUfo) {
        y = 165;
        out += fmt::format("1,{},2,{},3,{};", isUfo ? 111 : 13, x, y);
        x += 60;
        int gap = hard ? 120 : 150;

        for (int step = 0; step < 10; step++) {
            int waveOffset = (step < 5) ? (step * 15) : ((10 - step) * 15);
            int floorY = 75 + waveOffset;
            int ceilY = floorY + gap;

            out += fmt::format("1,1,2,{},3,{};", x, floorY);
            out += fmt::format("1,1,2,{},3,{};", x, ceilY);

            if (step == 3 || step == 7) {
                out += fmt::format("1,8,2,{},3,{};", x, floorY + 30);
                if (hard) out += fmt::format("1,8,2,{},3,{},4,0,5,1;", x, ceilY - 30);
            }
            x += 30;
        }
        y = 105;
        x += 60;
    }

    void addWaveChunk(std::string& out, int& x, int& y, bool hard) {
        y = 165;
        out += fmt::format("1,660,2,{},3,{};", x, y);
        x += 60;
        int curY = 135;
        int gap = hard ? 90 : 120;

        for (int i = 0; i < 5; i++) {
            out += fmt::format("1,321,2,{},3,{},4,0,5,0;1,321,2,{},3,{},4,1,5,1;", x, curY, x, curY + gap);
            x += 30; curY += 30;
        }
        for (int i = 0; i < 5; i++) {
            out += fmt::format("1,321,2,{},3,{},4,1,5,0;1,321,2,{},3,{},4,0,5,1;", x, curY, x, curY + gap);
            x += 30; curY -= 30;
        }
        y = 105;
        x += 60;
    }

    void addBallOrSpiderChunk(std::string& out, int& x, int& y, bool hard, bool isSpider) {
        y = 105;
        out += fmt::format("1,{},2,{},3,{};", isSpider ? 1331 : 47, x, y + 30);
        x += 60;

        for (int rep = 0; rep < 3; rep++) {
            for (int i = 0; i < 4; i++) out += fmt::format("1,1,2,{},3,105;", x + i * 30);
            out += fmt::format("1,8,2,{},3,135;", x + 90);
            if (hard) out += fmt::format("1,36,2,{},3,165;", x + 60);

            x += 90;
            for (int i = 0; i < 4; i++) out += fmt::format("1,1,2,{},3,255;", x + i * 30);
            out += fmt::format("1,8,2,{},3,225,4,0,5,1;", x + 90);
            x += 120;
        }
        y = 105;
    }

    std::string buildAnyLayout(int startX, const std::string& msg) {
        std::string out = "";
        int x = startX;
        int y = 105;
        bool hard = (msg.find("hard") != std::string::npos || msg.find("demon") != std::string::npos || msg.find("top 1") != std::string::npos);
        bool isLong = (msg.find("long") != std::string::npos || msg.find("full") != std::string::npos);

        appendSpeedPortal(out, x, y + 30, msg);
        x += 30;

        bool builtSpecific = false;
        if (msg.find("cube") != std::string::npos)   { addCubeOrRobotChunk(out, x, y, hard, false); builtSpecific = true; }
        if (msg.find("robot") != std::string::npos)  { addCubeOrRobotChunk(out, x, y, hard, true);  builtSpecific = true; }
        if (msg.find("ship") != std::string::npos)   { addShipOrUfoChunk(out, x, y, hard, false);   builtSpecific = true; }
        if (msg.find("ufo") != std::string::npos)    { addShipOrUfoChunk(out, x, y, hard, true);    builtSpecific = true; }
        if (msg.find("wave") != std::string::npos)   { addWaveChunk(out, x, y, hard);               builtSpecific = true; }
        if (msg.find("ball") != std::string::npos)   { addBallOrSpiderChunk(out, x, y, hard, false);builtSpecific = true; }
        if (msg.find("spider") != std::string::npos) { addBallOrSpiderChunk(out, x, y, hard, true); builtSpecific = true; }

        if (!builtSpecific) {
            addCubeOrRobotChunk(out, x, y, hard, false);
            addWaveChunk(out, x, y, hard);
            addShipOrUfoChunk(out, x, y, hard, false);
            if (isLong) addBallOrSpiderChunk(out, x, y, hard, true);
        } else if (isLong) {
            addWaveChunk(out, x, y, hard);
            addCubeOrRobotChunk(out, x, y, hard, false);
        }

        return out;
    }

    DecoTheme parseTheme(const std::string& msg) {
        DecoTheme t = {"Atmospheric Glow", 12, 18, 40, 25, 38, 80, 90, 175, 255, 18, true, false};

        if (msg.find("lunar") != std::string::npos || msg.find("abyss") != std::string::npos || msg.find("space") != std::string::npos)
            t = {"Lunar Abyss", 6, 10, 28, 16, 26, 65, 85, 175, 255, 18, true, false};
        else if (msg.find("blood") != std::string::npos || msg.find("hell") != std::string::npos || msg.find("crimson") != std::string::npos || msg.find("red") != std::string::npos)
            t = {"Crimson Hell", 35, 4, 8, 70, 10, 15, 255, 40, 55, 18, false, true};
        else if (msg.find("crystal") != std::string::npos || msg.find("ice") != std::string::npos || msg.find("cyan") != std::string::npos)
            t = {"Crystal Sapphire", 8, 32, 60, 20, 85, 150, 110, 235, 255, 15, true, false};
        else if (msg.find("neon") != std::string::npos || msg.find("cyber") != std::string::npos || msg.find("tech") != std::string::npos)
            t = {"Cyber Neon", 5, 5, 12, 14, 14, 22, 0, 255, 195, 18, false, false};
        else if (msg.find("heaven") != std::string::npos || msg.find("angel") != std::string::npos || msg.find("gold") != std::string::npos)
            t = {"Celestial Heaven", 235, 240, 255, 255, 245, 210, 255, 210, 80, 18, true, false};
        else if (msg.find("forest") != std::string::npos || msg.find("nature") != std::string::npos || msg.find("green") != std::string::npos)
            t = {"Emerald Forest", 10, 28, 16, 22, 60, 35, 80, 235, 120, 45, true, true};

        if (msg.find("purple") != std::string::npos) { t.glowR = 185; t.glowG = 65; t.glowB = 255; }
        if (msg.find("pink") != std::string::npos)   { t.glowR = 255; t.glowG = 85; t.glowB = 180; }
        return t;
    }

    std::string decorateLevelCleanly(LevelEditorLayer* editor, const DecoTheme& t) {
        if (!editor->m_objects) return "";

        std::set<std::pair<int, int>> grid;
        int minX = 999999, maxX = 0;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (obj->m_objectID == 1) {
                int gx = ((int)std::round(obj->getPositionX()) / 30) * 30;
                int gy = ((int)std::round(obj->getPositionY()) / 30) * 30;
                grid.insert({gx, gy});
                minX = std::min(minX, gx);
                maxX = std::max(maxX, gx);
            }
        }
        if (grid.empty()) return "";

        std::string out = "";
        int trigX = std::max(0, minX - 60);

