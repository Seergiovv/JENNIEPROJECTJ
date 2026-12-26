#include "Comeback.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Fan.h"

#include <dpp/dpp.h>
#include <random>
#include <string>
#include <ctime>

namespace {
    constexpr long long COOLDOWN_SEGUNDOS = 12 * 60 * 60; // 12 horas
    constexpr uint32_t COLOR_COMEBACK = 0xE74C3C;         // Color rojo/naranja llamativo para comeback
    constexpr int FANS_COMEBACK = 28;

    struct ResultadoComeback {
        std::string tipoSuerte;
        int jcoins;
        int rubies;
        std::string mensajeFlavor;
    };

    ResultadoComeback calcularRecompensaComeback() {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(1, 100);
        int roll = dis(gen);

        ResultadoComeback res;
        res.rubies = 0;

        if (roll <= 50) {
            std::uniform_int_distribution<> coinDis(800, 1200);
            res.tipoSuerte = "unlucky";
            res.jcoins = coinDis(gen);
            res.mensajeFlavor = "💿 Tu nuevo single ha entrado en listas de forma discreta. Buena acogida inicial.";
        } else if (roll <= 85) {
            std::uniform_int_distribution<> coinDis(1300, 1800);
            res.tipoSuerte = "lucky";
            res.jcoins = coinDis(gen);
            res.rubies = 1;
            res.mensajeFlavor = "🔥 ¡KILLING PART! El videoclip es tendencia mundial número 1 en YouTube.";
        } else {
            std::uniform_int_distribution<> coinDis(1900, 2500);
            res.tipoSuerte = "jackpot";
            res.jcoins = coinDis(gen);
            res.rubies = 2;
            res.mensajeFlavor = "👑 ¡SUCCESSFUL ALL-KILL! Has roto todos los récords de la industria musical global.";
        }

        return res;
    }
} // namespace

void Comeback::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    event.thinking();

    const std::string discordId = std::to_string(event.command.usr.id);

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError(
                "COMEBACK",
                "❌ Aún no tienes una cuenta registrada. Usa **/start** para empezar a jugar."
            )
        );
        return;
    }

    const long long ahora = std::time(nullptr);
    const long long ultimoComeback = jugadores.obtenerUltimoComeback(discordId);

    if (ahora - ultimoComeback < COOLDOWN_SEGUNDOS) {
        long long tiempoRestante = COOLDOWN_SEGUNDOS - (ahora - ultimoComeback);
        long long horasRestantes = tiempoRestante / 3600;
        long long minutosRestantes = (tiempoRestante % 3600) / 60;

        event.edit_response(
            UIHelpers::crearMensajeError(
                "COMEBACK COOLDOWN",
                "⏳ Tu agencia te obliga a descansar antes de anunciar el próximo gran lanzamiento.\n"
                "Podrás hacer un Comeback en **" + std::to_string(horasRestantes) + "h " + std::to_string(minutosRestantes) + "m**."
            )
        );
        return;
    }

    ResultadoComeback resultado = calcularRecompensaComeback();

    jugadores.añadirDinero(discordId, resultado.jcoins);
    if (resultado.rubies > 0) {
        jugadores.añadirRubies(discordId, resultado.rubies);
    }
    jugadores.actualizarUltimoComeback(discordId);
    ResultadoGananciaFans fanRes = jugadores.ganarFans(discordId, FANS_COMEBACK);

    dpp::component contenedor = UIHelpers::crearContenedorBase();
    contenedor.set_accent(COLOR_COMEBACK);

    contenedor.add_component_v2(UIHelpers::crearTexto("🚨 ***GLOBAL COMEBACK RELEASED***"));
    contenedor.add_component_v2(UIHelpers::crearSeparador(true));

    std::string descripcion =
        resultado.mensajeFlavor + "\n\n" +
        "💰 **Recompensa:** `+" + std::to_string(resultado.jcoins) + " JCoins`\n";

    if (resultado.rubies > 0) {
        descripcion += "💎 **Rubíes de la gira:** `+" + std::to_string(resultado.rubies) + " Rubíes`\n";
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
    contenedor.add_component_v2(UIHelpers::crearTexto("-# Tómate un respiro. Tu próximo Comeback estará disponible en 12 horas."));

    dpp::message mensaje;
    mensaje.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);

    event.edit_response(mensaje);
}