#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <queue>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

struct Click {
    int button;
    double time;
    bool pressed;
    bool player2;
};

static std::vector<Click> clicks;
static std::queue<Click> q;
static std::vector<Click> held;
static double start = 0;
static double lastCos = 0;

static double now() {
    auto t = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(t.time_since_epoch()).count();
}

static void clear(PlayLayer* self) {
    // primero se vacia la cola, si no el hook de release tira todo
    clicks.clear();
    while (!q.empty()) q.pop();
    if (self) {
        for (auto& h : held) {
            self->PlayLayer::releaseButton(h.button, h.player2);
        }
    }
    held.clear();
    start = now();
    lastCos = 0;
}

static std::string mode() {
    return Mod::get()->getSettingValue<std::string>("input-mode");
}

static bool air(PlayLayer* self, bool p2) {
    // aca era m_player, va m_player1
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

class $modify(PlayLayer) {
    void pushButton(int id, bool p2) {
        if (mode() == "off") {
            PlayLayer::pushButton(id, p2);
            return;
        }
        if (air(this, p2)) return;
        if (!q.empty()) return;

        Click c;
        c.button = id;
        c.time = now() - start;
        c.pressed = true;
        c.player2 = p2;
        clicks.push_back(c);
        q.push(c);
    }

    void releaseButton(int id, bool p2) {
        if (mode() == "off") {
            PlayLayer::releaseButton(id, p2);
            return;
        }
        if (!q.empty()) return;

        Click c;
        c.button = id;
        c.time = now() - start;
        c.pressed = false;
        c.player2 = p2;
        clicks.push_back(c);
        q.push(c);
    }

    void update(float dt) {
        PlayLayer::update(dt);
        if (q.empty()) return;
        if (mode() == "off") {
            clear(this);
            return;
        }

        // aca estaba la lambda rota, va asi
        auto fire = [&](Click c) {
            if (c.pressed) {
                PlayLayer::pushButton(c.button, c.player2);
                held.push_back(c);
            } else {
                PlayLayer::releaseButton(c.button, c.player2);
                held.erase(
                    std::remove_if(held.begin(), held.end(),
                        [&](Click& h) { return h.button == c.button && h.player2 == c.player2; }),
                    held.end()
                );
            }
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
    void removeLastCheckpoint() {
        PlayLayer::removeLastCheckpoint();
        clear(this);
    }
};