#include "Daily.h"
#include "../RENDERING/ImageUtils.h"
#include "../RENDERING/DownloadUtils.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Carta.h"
#include "../CCODE/Fan.h"
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

#include <ctime>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {
    constexpr uint32_t COLOR_DAILY = 0xBF0F2F;
    constexpr int FANS_DAILY = 30;
}

long long Daily::obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadorDB) {
    const std::string idStr = std::to_string(usuarioId);
    const long long ultimo = jugadorDB.obtenerUltimoDaily(idStr);
    const long long cooldown = jugadorDB.obtenerCooldownDaily(idStr);

    if (ultimo <= 0 || cooldown <= 0) return 0;

    const long long restante = cooldown - (std::time(nullptr) - ultimo);
    return restante > 0 ? restante : 0;
}

void Daily::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadorDB,
    StockDB& stockDB,
    InventarioDB& /*inventarioDB*/
) {
    event.thinking();

    const auto usuarioId = event.command.usr.id;
    const std::string idStr = std::to_string(usuarioId);
    const std::string nombreUsuario = event.command.usr.username;

    if (!jugadorDB.existeJugador(idStr)) {
        jugadorDB.crearJugador(idStr, nombreUsuario);
    }

    const long long restante = obtenerCooldown(usuarioId, jugadorDB);
    if (restante > 0) {
        const long long horas = restante / 3600;
        const long long minutos = (restante % 3600) / 60;
        const long long segundos = restante % 60;
        event.edit_response("**DAILY is on cooldown.**\n\nCome back in **" + std::to_string(horas) + "h " + std::to_string(minutos) + "m " + std::to_string(segundos) + "s**.");
        return;
    }

    static std::random_device rd;
    static std::mt19937 generador(rd());
    std::uniform_int_distribution<int> suerteDist(1, 100);

    const int tirada = suerteDist(generador);
    int monedas = 0;
    int cantidadCartas = 1;
    std::string nombreSuerte;

    if (tirada <= 55) {
        nombreSuerte = "UNLUCKY";
        monedas = 60;
        cantidadCartas = 1;
    } else if (tirada <= 97) {
        nombreSuerte = "LUCKY <:LUCK:1568627759696187413>";
        monedas = 100;
        cantidadCartas = 2;
    } else {
        nombreSuerte = "JACKPOT! <:LUCK:1568627759696187413>";
        monedas = 200;
        cantidadCartas = 3;
    }

    if (!jugadorDB.intentarReclamarDaily(idStr)) {
        event.edit_response("❌ No se pudo reclamar el daily, intentalo más tarde.");
        return;
    }

    std::vector<Carta> cartasObtenidas;
    if (!stockDB.reclamarCartasMultiples(idStr, cantidadCartas, cartasObtenidas)) {
        event.edit_response("❌ No hay suficientes cartas en el stock actualmente.");
        return;
    }

    if (!jugadorDB.añadirDinero(idStr, monedas)) {
        event.edit_response("❌ Error al ingresar tus <:JCOIN:1568627776485855283> en el banco.");
        return;
    }

    ResultadoGananciaFans fanRes = jugadorDB.ganarFans(idStr, FANS_DAILY);
    const long long saldo = jugadorDB.obtenerDinero(idStr);

    std::vector<std::vector<unsigned char>> buffersCartas = DownloadUtils::descargarMultiplesImagenesAsync(cartasObtenidas);
    std::vector<unsigned char> pngCollage = ImageUtils::generarColageCartas(buffersCartas);

    dpp::embed embed;
    embed.set_color(COLOR_DAILY)
         .set_title("✦ DAILY <:DAILY:1568627768894427208>")
         .set_description("***-# Tus recompensas:***");

    std::string bloqueRecompensas =
        "> " + nombreSuerte + " `" + std::to_string(tirada) + "/100`\n"
        "> <:JCOIN:1568627776485855283> **+" + std::to_string(monedas) + " JCOINS** (Total: `" + std::to_string(saldo) + "` <:JCOIN:1568627776485855283>)\n"
        "> ⭐ **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)";

    if (fanRes.subioNivel) {
        bloqueRecompensas += "\n> 🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                             "** (*" + fanRes.etiquetaFama + "*)";
    }

    embed.add_field("> ***REWARDS***", bloqueRecompensas, false);

    std::string infoCartas = "";
    for (size_t i = 0; i < cartasObtenidas.size(); ++i) {
        const auto& carta = cartasObtenidas[i];

        infoCartas +=
            "**CARD " + std::to_string(i + 1) + "** · `" + carta.getCodigo() + "`\n";

        if (!carta.getEntidadPrincipal().empty() && carta.getEntidadPrincipal() != "NULL") {
            infoCartas += "> **" + carta.getEtiquetaEntidad() + ":** `" + carta.getEntidadPrincipal() + "`\n";
        }

        infoCartas +=
            "> **" + carta.getEtiquetaArtista() + ":** `" + carta.getArtista() + "` | ***ERA:*** `" + carta.getEra() + "`\n\n";
    }

    embed.add_field(" <:DROP:1568627772203728967> CARDS OBTAINED (" + std::to_string(cartasObtenidas.size()) + ")", infoCartas, false);

    dpp::message msg;
    if (!pngCollage.empty()) {
        std::string contenidoPng(pngCollage.begin(), pngCollage.end());
        msg.add_file("daily_collage.png", contenidoPng);
        embed.set_image("attachment://daily_collage.png");
    }

    embed.set_footer(dpp::embed_footer().set_text("Come back tomorrow for another reward."));
    msg.add_embed(embed);

    event.edit_response(msg);
}