#include "Pack.h"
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
#include <chrono>

namespace {
    constexpr uint32_t COLOR_PACK = 0xBF0F2F;
    constexpr int FANS_PACK = 22;
}

long long Pack::obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadorDB) {
    const std::string idStr = std::to_string(usuarioId);
    const long long ultimo = jugadorDB.obtenerUltimoPack(idStr);
    const long long cooldown = jugadorDB.obtenerCooldownPack(idStr);

    if (ultimo <= 0 || cooldown <= 0) return 0;

    const long long restante = cooldown - (std::time(nullptr) - ultimo);
    return restante > 0 ? restante : 0;
}

void Pack::execute(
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
        event.edit_response("**Pack is on cooldown.**\n\nCome back in **" + std::to_string(horas) + "h " + std::to_string(minutos) + "m " + std::to_string(segundos) + "s**.");
        return;
    }

    if (!jugadorDB.intentarReclamarPack(idStr)) {
        event.edit_response("❌ No se pudo abrir el pack, inténtalo más tarde.");
        return;
    }

    const int cantidadCartas = 4;
    std::vector<Carta> cartasObtenidas;
    if (!stockDB.reclamarCartasMultiples(idStr, cantidadCartas, cartasObtenidas)) {
        event.edit_response("❌ No hay suficientes cartas en el stock actualmente.");
        return;
    }

    ResultadoGananciaFans fanRes = jugadorDB.ganarFans(idStr, FANS_PACK);

    std::vector<std::vector<unsigned char>> buffersCartas = DownloadUtils::descargarMultiplesImagenesAsync(cartasObtenidas);
    std::vector<unsigned char> pngCollage = ImageUtils::generarColageCartas(buffersCartas);

    dpp::embed embed;
    embed.set_color(COLOR_PACK)
         .set_title("✦ PACK <:PACK:1568627770957889536>");

    std::string infoCartas = "";
    for (size_t i = 0; i < cartasObtenidas.size(); ++i) {
        const auto& carta = cartasObtenidas[i];

        infoCartas +=
            "**CARD " + std::to_string(i + 1) + "** · `" + carta.getCodigo() + "` \n";

        if (!carta.getEntidadPrincipal().empty() && carta.getEntidadPrincipal() != "NULL") {
            infoCartas += "> **" + carta.getEtiquetaEntidad() + ":** `" + carta.getEntidadPrincipal() + "` \n";
        }

        infoCartas +=
            "> **" + carta.getEtiquetaArtista() + ":** `" + carta.getArtista() + "` | **ERA:** `" + carta.getEra() + "`\n\n";
    }

    std::string bloqueFans =
        "> ⭐ **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)";
    if (fanRes.subioNivel) {
        bloqueFans += "\n> 🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                      "** (*" + fanRes.etiquetaFama + "*)";
    }

    embed.add_field("> ⭐ PROGRESIÓN", bloqueFans, false);
    embed.add_field(" <:DROP:1568627772203728967> ***CARDS OBTAINED***", infoCartas, false);

    dpp::message msg;
    if (!pngCollage.empty()) {
        std::string contenidoPng(pngCollage.begin(), pngCollage.end());
        msg.add_file("pack_collage.png", contenidoPng);
        embed.set_image("attachment://pack_collage.png");
    }

    embed.set_footer(dpp::embed_footer().set_text("Come back in 8 hours."));
    msg.add_embed(embed);

    event.edit_response(msg);
}