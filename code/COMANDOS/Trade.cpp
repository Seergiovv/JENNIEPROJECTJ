#include "Trade.h"

#include <string>
#include <vector>
#include <unordered_set>
#include <sstream>
#include <algorithm>

#include "../DATABASE(CODE)/InventarioDB.h"

void Trade::registerCommand(
    dpp::cluster& bot,
    InventarioDB& inventario
) {
    // =========================================
    // COMANDO /trade
    // =========================================

    bot.on_slashcommand(
        [&inventario](const dpp::slashcommand_t& event) {

            if (event.command.get_command_name() != "trade") {
                return;
            }

            const std::string emisorId =
                std::to_string(event.command.usr.id);

            const auto receptor =
                std::get<dpp::snowflake>(
                    event.get_parameter("usuario")
                );

            const std::string receptorId =
                std::to_string(receptor);

            // =========================================
            // COMPROBAR USUARIOS
            // =========================================

            if (emisorId == receptorId) {
                event.reply(
                    dpp::message(
                        "❌ No puedes transferirte cartas a ti mismo."
                    ).set_flags(dpp::m_ephemeral)
                );
                return;
            }

            // =========================================
            // LEER CÓDIGOS SEPARADOS POR ESPACIOS
            // =========================================

            const std::string textoCodigos =
                std::get<std::string>(
                    event.get_parameter("codigos")
                );

            std::vector<std::string> codigos;
            std::unordered_set<std::string> codigosUnicos;

            std::istringstream flujo(textoCodigos);
            std::string codigo;

            while (flujo >> codigo) {

                // Evitar códigos duplicados
                if (!codigosUnicos.insert(codigo).second) {
                    event.reply(
                        dpp::message(
                            "❌ Has escrito el código `" +
                            codigo + "` más de una vez."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                codigos.push_back(codigo);
            }

            if (codigos.empty()) {
                event.reply(
                    dpp::message(
                        "❌ Debes escribir al menos un código de carta."
                    ).set_flags(dpp::m_ephemeral)
                );
                return;
            }

            // =========================================
            // COMPROBAR PROPIEDAD DE TODAS LAS CARTAS
            // =========================================

            const std::vector<Carta> cartasUsuario =
                inventario.obtenerInventario(emisorId);

            for (const auto& codigoActual : codigos) {

                const auto encontrada = std::find_if(
                    cartasUsuario.begin(),
                    cartasUsuario.end(),
                    [&codigoActual](const Carta& carta) {
                        return carta.getCodigo() == codigoActual;
                    }
                );

                if (encontrada == cartasUsuario.end()) {
                    event.reply(
                        dpp::message(
                            "❌ No tienes la carta `" +
                            codigoActual + "` en tu inventario.\n\n"
                            "No se ha transferido ninguna carta."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }
            }

            // =========================================
            // TRANSFERENCIA INMEDIATA
            // =========================================

            std::vector<std::string> transferidas;

            for (const auto& codigoActual : codigos) {

                const bool correcto =
                    inventario.transferirCarta(
                        emisorId,
                        receptorId,
                        codigoActual
                    );

                if (!correcto) {

                    // Intentar revertir las transferencias anteriores
                    bool rollbackCorrecto = true;

                    for (auto it = transferidas.rbegin();
                         it != transferidas.rend();
                         ++it) {

                        if (!inventario.transferirCarta(
                            receptorId,
                            emisorId,
                            *it
                        )) {
                            rollbackCorrecto = false;
                        }
                    }

                    std::string mensaje =
                        "❌ No se pudo completar el trade.";

                    if (rollbackCorrecto) {
                        mensaje +=
                            "\nNo se ha podido transferir la carta. "
                            "Se han revertido las transferencias "
                            "anteriores.";
                    } else {
                        mensaje +=
                            "\n⚠️ No se pudieron revertir todas las "
                            "transferencias. Revisa los inventarios.";
                    }

                    event.reply(
                        dpp::message(mensaje)
                            .set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                transferidas.push_back(codigoActual);
            }

            // =========================================
            // CONFIRMACIÓN
            // =========================================

            std::string listaCartas;

            for (const auto& codigoActual : transferidas) {
                listaCartas += "• `" + codigoActual + "`\n";
            }

            dpp::embed embed;

            embed
                .set_title("✅ Transferencia completada")
                .set_description(
                    "Las cartas se han transferido correctamente.\n\n"
                    "**De:** <@" + emisorId + ">\n"
                    "**Para:** <@" + receptorId + ">\n\n"
                    "**Cartas transferidas:**\n" + listaCartas
                )
                .set_color(0x57F287);

            event.reply(
                dpp::message().add_embed(embed)
            );
        }
    );

    // =========================================
    // REGISTRAR COMANDO SLASH
    // =========================================

    dpp::slashcommand comando(
        "trade",
        "Transfiere cartas inmediatamente a otro jugador",
        bot.me.id
    );

    // Destinatario
    comando.add_option(
        dpp::command_option(
            dpp::co_user,
            "usuario",
            "Usuario que recibirá las cartas",
            true
        )
    );

    // Todos los códigos en un único campo
    comando.add_option(
        dpp::command_option(
            dpp::co_string,
            "codigos",
            "Códigos de las cartas separados por espacios",
            true
        )
    );

    bot.guild_command_create(
        comando,
        dpp::snowflake(1554248280995659926)
    );
}