#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <queue>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

struct Click {
    int button;
    bool pressed;
    bool player2;
};

static std::vector<Click> clicks;
static std::queue<Click> q;
static std::vector<Click> held;
static double start = 0;
static double lastCos = 0;
static bool firing = false;

static double now() {
    auto t = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(t.time_since_epoch()).count();
}

static std::string mode() {
    return Mod::get()->getSettingValue<std::string>("input-mode");
}

static bool air(GJBaseGameLayer* self, bool p2) {
    PlayerObject* p = p2 ? self->m_player2 : self->m_player1;
    if (!p) return false;
    if (p->m_isShip) return false;
    if (p->m_isDart) return false;
    if (p->m_isBird) return false;
    if (p->m_isBall) return false;
    if (p->m_isSpider) return false;
    if (p->m_isSwing) return false;
    return !p->m_isOnGround;
}

static void clear(GJBaseGameLayer* self) {
    clicks.clear();
    while (!q.empty()) q.pop();
    if (self) {
        firing = true;
        for (auto& h : held) {
            self->handleButton(false, h.button, !h.player2);
        }
        firing = false;
    }
    held.clear();
    start = now();
    lastCos = 0;
}

class $modify(GJBaseGameLayer) {
    void handleButton(bool down, int button, bool player1) {
        if (firing || mode() == "off") {
            GJBaseGameLayer::handleButton(down, button, player1);
            return;
        }

        bool p2 = !player1;

        if (down && air(this, p2)) return;

        if (down) {
            for (auto& h : held) {
                if (h.button == button && h.player2 == p2) return;
            }
        }

        Click c;
        c.button = button;
        c.pressed = down;
        c.player2 = p2;
        clicks.push_back(c);
        q.push(c);
    }
};

class $modify(PlayLayer) {
    void update(float dt) {
        PlayLayer::update(dt);
        if (q.empty()) return;
        if (mode() == "off") {
            clear(this);
            return;
        }

        auto fire = [&](Click c) {
            firing = true;
            if (c.pressed) {
                this->handleButton(true, c.button, !c.player2);
                held.push_back(c);
            } else {
                this->handleButton(false, c.button, !c.player2);
                held.erase(
                    std::remove_if(held.begin(), held.end(),
                        [&](Click& h) { return h.button == c.button && h.player2 == c.player2; }),
                    held.end()
                );
            }
            firing = false;
        };

        if (mode() == "cos") {
            if (now() - lastCos >= (1.0 / 240.0)) {
                auto c = q.front();
                q.pop();
                lastCos = now();
                fire(c);
            }
        } else {
            auto c = q.front();
            q.pop();
            fire(c);
        }
    }

    void togglePracticeMode(bool p0) {
        PlayLayer::togglePracticeMode(p0);
        clear(this);
    }
    void resetLevel() {
        PlayLayer::resetLevel();
        clear(this);
    }
    void onQuit() {
        PlayLayer::onQuit();
        clear(this);
    }
    void pauseGame(bool p0) {
        PlayLayer::pauseGame(p0);
        clear(this);
    }
    void loadLastCheckpoint() {
        PlayLayer::loadLastCheckpoint();
        clear(this);
    }
};