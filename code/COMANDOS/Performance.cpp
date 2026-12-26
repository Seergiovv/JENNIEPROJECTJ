//
// Created by sergi on 01/11/2026.
//

#include "Performance.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Fan.h"

#include <dpp/dpp.h>
#include <random>
#include <string>
#include <ctime>

namespace {
    constexpr long long COOLDOWN_SEGUNDOS = 5 * 60 * 60; // 5 horas
    constexpr uint32_t COLOR_PERFORMANCE = 0x9B59B6;     // Color morado actuación
    constexpr int FANS_PERFORMANCE = 18;

    struct ResultadoPerformance {
        std::string tipoSuerte;
        int jcoins;
        int rubies;
        std::string mensajeFlavor;
    };

    ResultadoPerformance calcularRecompensaPerformance() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(1, 100);
        int roll = dis(gen);

        ResultadoPerformance res;
        res.rubies = 0;

        if (roll <= 55) {
            std::uniform_int_distribution<> coinDis(200, 350);
            res.tipoSuerte = "unlucky";
            res.jcoins = coinDis(gen);
            res.mensajeFlavor = "🎤 Un directo correcto, aunque con algunos pequeños fallos de afinación.";
        } else if (roll <= 88) {
            std::uniform_int_distribution<> coinDis(400, 650);
            res.tipoSuerte = "lucky";
            res.jcoins = coinDis(gen);
            res.rubies = 1;
            res.mensajeFlavor = "✨ ¡Espectacular puesta en escena! El público coreó cada canción con energía.";
        } else {
            std::uniform_int_distribution<> coinDis(700, 1000);
            res.tipoSuerte = "jackpot";
            res.jcoins = coinDis(gen);
            res.rubies = 1;
            res.mensajeFlavor = "👑 ¡SOLD OUT HISTÓRICO! Tu actuación se ha vuelto viral en todas las redes sociales.";
        }

        return res;
    }
} // namespace

void Performance::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    event.thinking();

    const std::string discordId = std::to_string(event.command.usr.id);

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "PERFORMANCE",
                "❌ Aún no tienes una cuenta registrada. Usa **/start** para empezar a jugar."
            )
        );
        return;
    }

    const long long ahora = std::time(nullptr);
    const long long ultimoPerf = jugadores.obtenerUltimoPerformance(discordId);

    if (ahora - ultimoPerf < COOLDOWN_SEGUNDOS) {
        long long tiempoRestante = COOLDOWN_SEGUNDOS - (ahora - ultimoPerf);
        long long horasRestantes = tiempoRestante / 3600;
        long long minutosRestantes = (tiempoRestante % 3600) / 60;

        event.edit_response(
            UIHelpers::crearMensajeError(
                "PERFORMANCE COOLDOWN",
                "⏳ Estás descansando tras tu última actuación.\n"
                "Podrás volver a actuar en **" + std::to_string(horasRestantes) + "h " + std::to_string(minutosRestantes) + "m**."
            )
        );
        return;
    }

    ResultadoPerformance resultado = calcularRecompensaPerformance();

    jugadores.añadirDinero(discordId, resultado.jcoins);
    if (resultado.rubies > 0) {
        jugadores.añadirRubies(discordId, resultado.rubies);
    }
    jugadores.actualizarUltimoPerformance(discordId);
    ResultadoGananciaFans fanRes = jugadores.ganarFans(discordId, FANS_PERFORMANCE);

    dpp::component contenedor = UIHelpers::crearContenedorBase();
    contenedor.set_accent(COLOR_PERFORMANCE);

    contenedor.add_component_v2(UIHelpers::crearTexto("🌟 ***STAGE PERFORMANCE COMPLETED***"));
    contenedor.add_component_v2(UIHelpers::crearSeparador(true));

    std::string descripcion =
        resultado.mensajeFlavor + "\n\n" +
        "💰 **Recompensa:** `+" + std::to_string(resultado.jcoins) + " JCoins`\n";

    if (resultado.rubies > 0) {
        descripcion += "💎 **Bonus Especial:** `+" + std::to_string(resultado.rubies) + " Rubí`\n";
    }

    descripcion +=
        "⭐ **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)\n" +
        "🎲 **Tipo de Suerte:** `" + resultado.tipoSuerte + "`";

    if (fanRes.subioNivel) {
        descripcion += "\n🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                       "** (*" + fanRes.etiquetaFama + "*)";
    }

    contenedor.add_component_v2(UIHelpers::crearTexto(descripcion));
    contenedor.add_component_v2(UIHelpers::crearSeparador());
    contenedor.add_component_v2(UIHelpers::crearTexto("-# Vuelve en 5 horas para tu próximo gran concierto."));

    dpp::message mensaje;
    mensaje.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);

    event.edit_response(mensaje);
}