#include "Train.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Fan.h"

#include <dpp/dpp.h>
#include <random>
#include <string>
#include <ctime>

namespace {
    constexpr long long COOLDOWN_SEGUNDOS = 20 * 60; // 20 minutos
    constexpr uint32_t COLOR_TRAIN = 0x2ECC71;     // Color verde entrenamiento
    constexpr int FANS_TRAIN = 10;

    struct ResultadoSuerte {
        std::string tipoSuerte;
        int jcoins;
        std::string mensajeFlavor;
    };

    ResultadoSuerte calcularRecompensaTrain() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(1, 100);
        int roll = dis(gen);

        ResultadoSuerte res;

        if (roll <= 60) {
            std::uniform_int_distribution<> coinDis(50, 90);
            res.tipoSuerte = "unlucky";
            res.jcoins = coinDis(gen);
            res.mensajeFlavor = "🏃‍♂️ Has dado un par de vueltas al circuito. Sesión ligera.";
        } else if (roll <= 90) {
            std::uniform_int_distribution<> coinDis(95, 140);
            res.tipoSuerte = "lucky";
            res.jcoins = coinDis(gen);
            res.mensajeFlavor = "⚡ ¡Gran sesión de práctica! Has clavado la coreografía.";
        } else {
            std::uniform_int_distribution<> coinDis(150, 200);
            res.tipoSuerte = "jackpot";
            res.jcoins = coinDis(gen);
            res.mensajeFlavor = "🌟 ¡ENTRENAMIENTO ÉPICO! Los instructores están impresionados con tu nivel.";
        }

        return res;
    }
} // namespace

void Train::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    event.thinking();

    const std::string discordId = std::to_string(event.command.usr.id);

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "TRAINING",
                "❌ Aún no tienes una cuenta registrada. Usa **/start** para empezar a jugar."
            )
        );
        return;
    }

    const long long ahora = std::time(nullptr);
    const long long ultimoTrain = jugadores.obtenerUltimoTrain(discordId);

    if (ahora - ultimoTrain < COOLDOWN_SEGUNDOS) {
        long long tiempoRestante = COOLDOWN_SEGUNDOS - (ahora - ultimoTrain);
        long long minutosRestantes = tiempoRestante / 60;
        long long segundosRestantes = tiempoRestante % 60;

        event.edit_response(
            UIHelpers::crearMensajeError(
                "TRAINING COOLDOWN",
                "⏳ Estás cansado de tanto entrenar. Descansa un poco más.\n"
                "Podrás volver a entrenar en **" + std::to_string(minutosRestantes) + "m " + std::to_string(segundosRestantes) + "s**."
            )
        );
        return;
    }

    ResultadoSuerte resultado = calcularRecompensaTrain();

    jugadores.añadirDinero(discordId, resultado.jcoins);
    jugadores.actualizarUltimoTrain(discordId);
    ResultadoGananciaFans fanRes = jugadores.ganarFans(discordId, FANS_TRAIN);

    dpp::component contenedor = UIHelpers::crearContenedorBase();
    contenedor.set_accent(COLOR_TRAIN);

    contenedor.add_component_v2(UIHelpers::crearTexto("🏋️ ***TRAINING SESSION COMPLETED***"));
    contenedor.add_component_v2(UIHelpers::crearSeparador(true));

    std::string descripcion =
        resultado.mensajeFlavor + "\n\n" +
        "💰 **Recompensa:** `+" + std::to_string(resultado.jcoins) + " JCoins`\n" +
        "⭐ **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)\n" +
        "🎲 **Tipo de Suerte:** `" + resultado.tipoSuerte + "`";

    if (fanRes.subioNivel) {
        descripcion += "\n🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                       "** (*" + fanRes.etiquetaFama + "*)";
    }

    contenedor.add_component_v2(UIHelpers::crearTexto(descripcion));
    contenedor.add_component_v2(UIHelpers::crearSeparador());
    contenedor.add_component_v2(UIHelpers::crearTexto("-# Vuelve en 20 minutos para otra sesión de práctica."));

    dpp::message mensaje;
    mensaje.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);

    event.edit_response(mensaje);
}