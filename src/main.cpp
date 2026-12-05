#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <queue>
#include <chrono>
#include <string>
#include <vector>
#include <array>

using namespace geode::prelude;

// click super frames
// idea simple: el juego corre a 60/120/240 fps pero tu mouse
// puede clickear entre frames, entonces esos clicks se pierden
// esto los guarda y los tira en el frame que toca

struct ClickGuardado {
    int boton;
    double tiempo;
    bool apretado;
    bool player2;
};

static std::vector<ClickGuardado> clicks;
static std::queue<ClickGuardado> cola;
static double tiempoInicio = 0;
static bool cbfActivo = true;
static bool cosActivo = false;
static double ultimoClickP1 = 0;
static double ultimoClickP2 = 0;
static bool arrancado = false;
// un estado por jugador y por boton, no uno solo por jugador
// sino el salto te bloqueaba el otro boton
static std::array<std::array<bool, 8>, 2> apretadoBtn{};

static double ahora() {
    auto t = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(t.time_since_epoch()).count();
}

static void limpiar() {
    clicks.clear();
    while (!cola.empty()) cola.pop();
    tiempoInicio = ahora();
    ultimoClickP1 = 0;
    ultimoClickP2 = 0;
    arrancado = true;
    apretadoBtn = {};
}

// solo vacia la cola, no toca ni el tiempo ni que boton esta apretado
// es para el checkpoint, porque ahi seguis en el mismo intento
// y capaz seguis con el boton apretado
static void limpiarCheckpoint() {
    clicks.clear();
    while (!cola.empty()) cola.pop();
}

class $modify(PlayLayer) {

    bool init(GJGameLevel* level, bool p1, bool p2) {
        if (!PlayLayer::init(level, p1, p2)) return false;
        limpiar();
        return true;
    }

    void pushButton(int id, bool player2) {
        double t = ahora();
        if (!arrancado) limpiar();

        // click fantasma, menos de 3ms del anterior, no se tira
        // uno por jugador, sino el p2 te bloqueaba al p1
        double& ultimo = player2 ? ultimoClickP2 : ultimoClickP1;
        if (t - ultimo < 0.003) {
            return;
        }
        ultimo = t;

        // si ese boton ya esta apretado, no lo volvemos a apretar
        int pj = player2 ? 1 : 0;
        int b = id < 0 ? 0 : (id > 7 ? 7 : id);
        if (apretadoBtn[pj][b]) return;
        apretadoBtn[pj][b] = true;

        if (cbfActivo) {
            ClickGuardado c;
            c.boton = id;
            c.tiempo = t - tiempoInicio;
            c.apretado = true;
            c.player2 = player2;
            clicks.push_back(c);
            cola.push(c);
            return;
        }

        GJBaseGameLayer::pushButton(id, player2);
    }

    void releaseButton(int id, bool player2) {
        double t = ahora();
        if (!arrancado) limpiar();

        // si ese boton no estaba apretado, no hay nada que soltar
        // esto evita el release huerfano cuando el push fue filtrado
        int pj = player2 ? 1 : 0;
        int b = id < 0 ? 0 : (id > 7 ? 7 : id);
        if (!apretadoBtn[pj][b]) return;
        apretadoBtn[pj][b] = false;

        if (cbfActivo) {
            ClickGuardado c;
            c.boton = id;
            c.tiempo = t - tiempoInicio;
            c.apretado = false;
            c.player2 = player2;
            clicks.push_back(c);
            cola.push(c);
            return;
        }

        GJBaseGameLayer::releaseButton(id, player2);
    }

    void update(float dt) {
        PlayLayer::update(dt);

        // tira los clicks que quedaron en cola
        // solo los que ya llegaron a su tiempo, no todos juntos
        double ahoraEnNivel = ahora() - tiempoInicio;
        while (!cola.empty()) {
            auto c = cola.front();
            if (c.tiempo > ahoraEnNivel) break;
            cola.pop();
            if (c.apretado) {
                GJBaseGameLayer::pushButton(c.boton, c.player2);
            } else {
                GJBaseGameLayer::releaseButton(c.boton, c.player2);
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
        limpiarCheckpoint();
    }

    void deleteCheckpoint() {
        PlayLayer::deleteCheckpoint();
        limpiarCheckpoint();
    }
};
