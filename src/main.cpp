#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <queue>
#include <chrono>
#include <string>
#include <vector>

using namespace geode::prelude;

// click super frames
// idea simple: el juego corre a 60/120/240 fps pero tu mouse
// puede clickear entre frames, entonces esos clicks se pierden
// esto los guarda y los tira en el frame que toca

struct ClickGuardado {
    int boton;
    double tiempo;
    bool apretado;
};

static std::vector<ClickGuardado> clicks;
static std::queue<ClickGuardado> cola;
static double tiempoInicio = 0;
static bool cbfActivo = true;
static bool cosActivo = false;
static double ultimoClick = 0;

static double ahora() {
    auto t = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(t.time_since_epoch()).count();
}

static void limpiar() {
    clicks.clear();
    while (!cola.empty()) cola.pop();
    tiempoInicio = ahora();
    ultimoClick = 0;
}

class $modify(PlayLayer) {

    void pushButton(int id, bool player2) {
        // si es click fantasma (menos de 3ms del anterior) lo ignoramos
        double t = ahora();
        if (t - ultimoClick < 0.003 && !cola.empty()) {
            PlayLayer::pushButton(id, player2);
            return;
        }
        ultimoClick = t;

        if (cbfActivo) {
            ClickGuardado c;
            c.boton = id;
            c.tiempo = t - tiempoInicio;
            c.apretado = true;
            clicks.push_back(c);
            cola.push(c);
        }

        PlayLayer::pushButton(id, player2);
    }

    void releaseButton(int id, bool player2) {
        double t = ahora();
        if (cbfActivo) {
            ClickGuardado c;
            c.boton = id;
            c.tiempo = t - tiempoInicio;
            c.apretado = false;
            clicks.push_back(c);
            cola.push(c);
        }

        PlayLayer::releaseButton(id, player2);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        // tira los clicks que quedaron en cola
        // si esta el cos, los tira a 240 tps
        while (!cola.empty()) {
            auto c = cola.front();
            cola.pop();
            if (c.apretado) {
                PlayLayer::pushButton(c.boton, false);
            } else {
                PlayLayer::releaseButton(c.boton, false);
            }
            if (!cosActivo) break;
        }
    }

    void togglePracticeMode(bool p0) {
        PlayLayer::togglePracticeMode(p0);
        limpiar();
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        limpiar();
    }

    void onQuit() {
        PlayLayer::onQuit();
        limpiar();
    }

    void loadFromCheckpoint(CheckpointObject* p0) {
        PlayLayer::loadFromCheckpoint(p0);
        limpiar();
    }

    void deleteCheckpoint() {
        PlayLayer::deleteCheckpoint();
        limpiar();
    }

    void onPause() {
        PlayLayer::onPause();
        limpiar();
    }
};
