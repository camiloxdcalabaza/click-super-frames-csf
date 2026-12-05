#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <queue>
#include <chrono>
#include <string>

using namespace geode::prelude;

// Click Super Frames
// el juego va a 60/120/240 fps pero el mouse clickea cuando quiere
// si clickeas entre 2 frames, vanilla lo pierde y sentis que apretaste y no salto
// aca guardo los clicks y los meto en el update

struct Click {
    bool abajo;
    double cuando;
    int boton;
};

static std::queue<Click> cola;

static bool sosteniendo = false;
static bool apretadoPendiente = false;

static double ultimoReal = 0;
static bool ultimoEstado = false;
static bool primerClick = true;

static std::string modoCache = "cbf";
static double ultimoCheckModo = 0;

static double ultimoCos = 0;
static double inicioSeg = 0;
static int clicksSeg = 0;

static bool pausoApretado = false;
static double horaResume = 0;
static bool esperandoSoltarPostPausa = false;

static double ahora() {
    auto t = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration<double>(t).count();
}

static void limpiar() {
    while (!cola.empty()) cola.pop();
    sosteniendo = false;
    apretadoPendiente = false;
    clicksSeg = 0;
    ultimoCos = 0;
    inicioSeg = 0;
    pausoApretado = false;
    esperandoSoltarPostPausa = false;
}

static std::string modo() {
    double t = ahora();
    // no tiene sentido pedir el setting 60 veces por segundo
    if (t - ultimoCheckModo > 1.0 || modoCache.empty()) {
        ultimoCheckModo = t;
        modoCache = Mod::get()->getSettingValue<std::string>("input-mode");
    }
    return modoCache;
}

$on_mod(Loaded) {
    log::info("CFS cargado");
    modoCache = Mod::get()->getSettingValue<std::string>("input-mode");
    ultimoCheckModo = ahora();
    limpiar();
}

class $modify(PlayLayer) {

    void update(float dt) {
        std::string m = modo();

        if (m == "off") {
            // si pasas a off con un click en cola, despues te entra viejo de golpe
            if (!cola.empty()) {
                limpiar();
            }
            PlayLayer::update(dt);
            return;
        }

        {
            double tAhora = ahora();

            if (tAhora - inicioSeg >= 1.0) {
                inicioSeg = tAhora;
                clicksSeg = 0;
            }

            // pausaste apretando y soltaste en el menu, el juego queda creyendo que seguis apretando
            // si pasan 0.3s sin que llegue un soltar de verdad, lo suelto yo
            if (esperandoSoltarPostPausa && tAhora - horaResume > 0.3) {
                esperandoSoltarPostPausa = false;
                if (sosteniendo && !apretadoPendiente) {
                    cola.push({false, tAhora, 0});
                }
            }

            while (!cola.empty()) {
                Click c = cola.front();
                cola.pop();

                if (m == "cos" && c.abajo) {
                    if (c.cuando - ultimoCos < 1.0 / 240.0) {
                        apretadoPendiente = sosteniendo;
                        continue;
                    }
                    if (clicksSeg >= 240) {
                        apretadoPendiente = sosteniendo;
                        continue;
                    }
                    ultimoCos = c.cuando;
                    clicksSeg++;
                }

                if (c.abajo) {
                    if (sosteniendo) {
                        apretadoPendiente = sosteniendo;
                        continue;
                    }
                    PlayLayer::pushButton(c.boton, false);
                    sosteniendo = true;
                } else {
                    if (!sosteniendo) {
                        apretadoPendiente = false;
                        continue;
                    }
                    PlayLayer::releaseButton(c.boton, false);
                    sosteniendo = false;
                }
                apretadoPendiente = sosteniendo;
            }
        }

        PlayLayer::update(dt);
    }

    void pushButton(int id, bool player2) {
        std::string m = modo();

        if (m == "off" || id != 0) {
            PlayLayer::pushButton(id, player2);
            return;
        }

        double t = ahora();

        // apretar-apretar en menos de 3ms es el mouse mandando doble
        if (!primerClick && ultimoEstado == true && t - ultimoReal < 0.003) {
            return;
        }

        if (apretadoPendiente) return;

        primerClick = false;
        ultimoReal = t;
        ultimoEstado = true;
        apretadoPendiente = true;

        esperandoSoltarPostPausa = false;

        cola.push({true, t, id});
    }

    void releaseButton(int id, bool player2) {
        std::string m = modo();

        if (m == "off" || id != 0) {
            PlayLayer::releaseButton(id, player2);
            return;
        }

        double t = ahora();

        // mismo tema, soltar-soltar en menos de 3ms es fantasma
        if (!primerClick && ultimoEstado == false && t - ultimoReal < 0.003) {
            return;
        }

        primerClick = false;
        ultimoReal = t;
        ultimoEstado = false;

        // ojo: aca NO toco apretadoPendiente, lo arregla solo el update
        // antes lo ponia en false y dejaba entrar un apretar duplicado

        esperandoSoltarPostPausa = false;

        if (!sosteniendo && cola.empty()) return;

        cola.push({false, t, id});
    }

    void resetLevel() {
        // si moris apretado revivis saltando solo, pasa un monton en wave
        limpiar();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        limpiar();
        PlayLayer::onQuit();
    }

    void pauseGame(bool p0) {
        pausoApretado = sosteniendo || apretadoPendiente;
        PlayLayer::pauseGame(p0);
    }

    void resume() {
        if (pausoApretado) {
            // no lo suelto de una, capaz sigue apretando de verdad
            esperandoSoltarPostPausa = true;
            horaResume = ahora();
            pausoApretado = false;
        }
        PlayLayer::resume();
    }

    void togglePracticeMode(bool p0) {
        limpiar();
        PlayLayer::togglePracticeMode(p0);
    }

    void loadCheckpoint(bool p0) {
        // si no limpio aca, el click de antes de morir te hace saltar al revivir
        limpiar();
        PlayLayer::loadCheckpoint(p0);
    }

    void deleteCheckpoint() {
        limpiar();
        PlayLayer::deleteCheckpoint();
    }
};