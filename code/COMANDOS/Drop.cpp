#include "Drop.h"
#include "../CCODE/Carta.h"
#include "../CCODE/Fan.h"
#include "../EXCEPTION/CommandRunner.h"
#include "../EXCEPTION/BotException.h"

#include <ctime>
#include <string>
#include <iostream>

namespace {

    constexpr int COOLDOWN_SECONDS = 600; // 10 minutos
    constexpr uint32_t COLOR_PROJECTJ = 0xBF0F2F;
    constexpr int FANS_DROP = 8;

    dpp::message crearMensajeDrop(const Carta& carta, const ResultadoGananciaFans& fanRes) {
        dpp::embed embed;
        embed.set_color(COLOR_PROJECTJ);
        embed.set_title("✦ ***DROP*** <:DROP:1568627772203728967>");

        std::string detalles =
            "-# Carta obtenida:\n"
            "> -# _Código:_ `" + carta.getCodigo() + "`\n";

        if (!carta.getIsSecret() && !carta.getIndiceFormateado().empty()) {
            detalles += "> -# _Indice:_ `" + carta.getIndiceFormateado() + "`\n";
        }

        detalles += "> -# _Categoría:_ `" + carta.getCategory() + "`\n";

        if (!carta.getEntidadPrincipal().empty() && carta.getEntidadPrincipal() != "NULL") {
            detalles += "> _" + carta.getEtiquetaEntidad() + ":_ `" + carta.getEntidadPrincipal() + "`\n";
        }

        detalles +=
            "> -# _" + carta.getEtiquetaArtista() + ":_ `" + carta.getArtista() + "`\n" +
            "> -# _Era:_ `" + carta.getEra() + "`\n\n" +
            "> ⭐ **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)";

        if (fanRes.subioNivel) {
            detalles += "\n> 🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                        "** (*" + fanRes.etiquetaFama + "*)";
        }

        if (carta.getIsSecret()) {
            detalles += "\n\n🕵️ **SECRE!** Has revelado una ***SECRET COLLECTION***.";
        } else if (carta.getIsUnique()) {
            detalles += "\n\n💎 **UNIQUE** Has revelado la copia única de esta era.";
        }

        embed.set_description(detalles);
        embed.set_footer(dpp::embed_footer().set_text("Duplicadas: próximamente"));

        const std::string imagen = carta.getImagen();
        if (!imagen.empty() && imagen.length() < 2048 && imagen.rfind("http", 0) == 0) {
            embed.set_image(imagen);
        }

        return dpp::message().add_embed(embed);
    }

} // namespace

long long Drop::obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadorDB) {
    const std::string idStr = std::to_string(usuarioId);
    const long long ultimoDrop = jugadorDB.obtenerUltimoDrop(idStr);
    if (ultimoDrop == 0) return 0;

    const long long ahora = static_cast<long long>(std::time(nullptr));
    const long long transcurrido = ahora - ultimoDrop;
    const long long restante = COOLDOWN_SECONDS - transcurrido;

    return restante > 0 ? restante : 0;
}

void Drop::execute(
    const dpp::slashcommand_t& event,
    Database& database,
    JugadorDB& jugadorDB,
    StockDB& stockDB,
    InventarioDB& /*inventarioDB*/
) {
    std::cout << "[DEBUG] Drop::execute iniciado para usuario: " << event.command.usr.id << std::endl;

    event.thinking();

    try {
        const auto usuarioId = event.command.usr.id;
        const std::string idStr = std::to_string(usuarioId);
        const std::string usuarioNombre = event.command.usr.username;

        if (!jugadorDB.existeJugador(idStr)) {
            jugadorDB.crearJugador(idStr, usuarioNombre);
        }

        const long long restante = obtenerCooldown(usuarioId, jugadorDB);
        if (restante > 0) {
            const long long minutos = restante / 60;
            const long long segundos = restante % 60;
            event.edit_response("⏳ Todavía no puedes hacer otro drop. Podrás hacerlo en **" + std::to_string(minutos) + "m " + std::to_string(segundos) + "s**.");
            return;
        }

        if (!database.SQLEjecution("BEGIN IMMEDIATE TRANSACTION;")) {
            std::cerr << "[ERROR] No se pudo iniciar la transacción." << std::endl;
            event.edit_response("❌ Error interno de base de datos (BEGIN).");
            return;
        }

        Carta cartaObtenida;
        if (!stockDB.reclamarCartaAleatoria(idStr, cartaObtenida)) {
            database.SQLEjecution("ROLLBACK;");
            event.edit_response("❌ No hay cartas disponibles en el stock actualmente.");
            return;
        }

        jugadorDB.actualizarUltimoDrop(idStr);

        if (!database.SQLEjecution("COMMIT;")) {
            std::cerr << "[ERROR] Fallo al hacer COMMIT." << std::endl;
            database.SQLEjecution("ROLLBACK;");
            event.edit_response("❌ Error al guardar el drop en la base de datos.");
            return;
        }

        ResultadoGananciaFans fanRes = jugadorDB.ganarFans(idStr, FANS_DROP);
        event.edit_response(crearMensajeDrop(cartaObtenida, fanRes));

    } catch (const std::exception& e) {
        std::cerr << "[CRÍTICO] Excepción capturada en Drop::execute: " << e.what() << std::endl;
        database.SQLEjecution("ROLLBACK;");
        event.edit_response("❌ Ha ocurrido un error crítico al procesar el drop.");
    }
}