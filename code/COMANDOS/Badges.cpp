#include "Badges.h"
#include "../embeds/UIHelpers.h"
#include "../DATABASE(CODE)/LogrosDB.h"

#include <dpp/dpp.h>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace {

    constexpr int LOGROS_POR_PAGINA = 3;

    std::string generarBarraProgreso(int actual, int meta) {
        if (meta <= 0) meta = 1;
        int clamped = std::min(actual, meta);
        if (clamped >= meta) return "`[■■■■■■■■■■] 100%`";

        const int totalBloques = 10;
        int bloquesLlenos = static_cast<int>(std::floor((static_cast<double>(clamped) / meta) * totalBloques));
        bloquesLlenos = std::clamp(bloquesLlenos, 0, totalBloques);

        std::string barra = "`[";
        for (int i = 0; i < totalBloques; ++i) {
            barra += (i < bloquesLlenos) ? "■" : "□";
        }

        int porcentaje = static_cast<int>((static_cast<double>(clamped) / meta) * 100);
        barra += "] " + std::to_string(porcentaje) + "%`";
        return barra;
    }

    // Formato de custom_id:
    // badges:claim:<discordId>:<pagina>:<logroId>
    // badges:page:<discordId>:<paginaDestino>
    std::vector<std::string> dividirCustomId(const std::string& customId) {
        std::vector<std::string> partes;
        std::stringstream ss(customId);
        std::string item;
        while (std::getline(ss, item, ':')) {
            partes.push_back(item);
        }
        return partes;
    }

    dpp::message construirPanelBadges(
        const std::string& discordId,
        const std::string& username,
        int paginaSolicitada,
        LogrosDB& logrosDB,
        JugadorDB& jugadores,
        InventarioDB& inventarioDB
    ) {
        std::vector<InfoLogro> todos = logrosDB.obtenerTodosLosLogros();

        const int totalLogros = static_cast<int>(todos.size());
        const int totalPaginas = std::max(1, (totalLogros + LOGROS_POR_PAGINA - 1) / LOGROS_POR_PAGINA);
        const int paginaActual = std::clamp(paginaSolicitada, 0, totalPaginas - 1);

        const int inicio = paginaActual * LOGROS_POR_PAGINA;
        const int fin = std::min(inicio + LOGROS_POR_PAGINA, totalLogros);

        const int reclamadosTotal = logrosDB.obtenerCantidadLogrosReclamados(discordId);

        dpp::component contenedor = UIHelpers::crearContenedorBase();

        contenedor.add_component_v2(
            UIHelpers::crearTexto("🏆 ***MY BADGES***")
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "> Coleccionista: **" + username + "** · Desbloqueados: `" +
                std::to_string(reclamadosTotal) + "/" + std::to_string(totalLogros) + "`"
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // Fila 1 de botones: 1 botón de reclamar por cada logro visible (máx. 3 por página)
        dpp::component filaReclamo;
        filaReclamo.set_type(dpp::cot_action_row);

        if (todos.empty()) {
            contenedor.add_component_v2(
                UIHelpers::crearTexto("_No hay badges registrados en el catálogo todavía._")
            );
        } else {
            for (int i = inicio; i < fin; ++i) {
                const InfoLogro& logro = todos[i];
                const bool reclamado = logrosDB.estaReclamado(discordId, logro.id);
                const int progreso = logrosDB.obtenerProgresoLogro(discordId, logro, jugadores, inventarioDB);
                const bool completado = (progreso >= logro.metaValor);

                std::string estadoTxt;
                if (reclamado) {
                    estadoTxt = "<:TICK_20261123185752:1574487321452216451> **[Reclamado]**";
                } else if (completado) {
                    estadoTxt = "<:TICK_20261123185752:1574487321452216451> **[¡Listo para reclamar!]**";
                } else {
                    estadoTxt = "⏳ En progreso (`" + std::to_string(progreso) + "/" + std::to_string(logro.metaValor) + "`)";
                }

                std::string recompensaTxt = "`+" + std::to_string(logro.recompensaJcoins) + "` <:JCOIN:1568627776485855283>";
                if (logro.recompensaRubies > 0) {
                    recompensaTxt += " · `+" + std::to_string(logro.recompensaRubies) + "` <:JRUBY:1568627761789280296>";
                }

                std::string bloqueLogro =
                    "**#" + std::to_string(logro.id) + " · " + logro.nombre + "**\n"
                    "> -# _" + logro.descripcion + "_\n"
                    "> ***Recompensa:*** " + recompensaTxt + "\n"
                    "> _Progreso:_ " + generarBarraProgreso(progreso, logro.metaValor) + "\n"
                    "> _Estado:_ " + estadoTxt;

                contenedor.add_component_v2(UIHelpers::crearTexto(bloqueLogro));

                if (i < fin - 1) {
                    contenedor.add_component_v2(UIHelpers::crearSeparador());
                }

                // Botón individual de reclamo para este logro (gris dpp::cos_secondary)
                dpp::component btnClaim;
                btnClaim.set_type(dpp::cot_button)
                        .set_style(dpp::cos_secondary)
                        .set_id("badges:claim:" + discordId + ":" + std::to_string(paginaActual) + ":" + std::to_string(logro.id));

                if (reclamado) {
                    btnClaim.set_label("#" + std::to_string(logro.id) + " Reclamado")
                            .set_emoji("TICK_20261123185752", 1574487321452216451ULL)
                            .set_disabled(true);
                } else if (completado) {
                    btnClaim.set_label("Reclamar #" + std::to_string(logro.id))
                            .set_emoji("TICK_20261123185752", 1574487321452216451ULL);
                } else {
                    btnClaim.set_label("Reclamar #" + std::to_string(logro.id));
                }

                filaReclamo.add_component(btnClaim);
            }
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "-# JENNIE ✦ Página " + std::to_string(paginaActual + 1) + " de " + std::to_string(totalPaginas)
            )
        );

        if (!todos.empty()) {
            contenedor.add_component_v2(filaReclamo);
        }

        // Fila 2 de botones: Paginación (si hay más de 1 página)
        if (totalPaginas > 1) {
            dpp::component filaPaginacion;
            filaPaginacion.set_type(dpp::cot_action_row);

            dpp::component btnPrev;
            btnPrev.set_type(dpp::cot_button)
                   .set_style(dpp::cos_secondary)
                   .set_label("◀ Anterior")
                   .set_id("badges:page:" + discordId + ":" + std::to_string(paginaActual - 1))
                   .set_disabled(paginaActual <= 0);

            dpp::component btnInfo;
            btnInfo.set_type(dpp::cot_button)
                   .set_style(dpp::cos_secondary)
                   .set_label(std::to_string(paginaActual + 1) + " / " + std::to_string(totalPaginas))
                   .set_id("badges:noop:" + discordId)
                   .set_disabled(true);

            dpp::component btnNext;
            btnNext.set_type(dpp::cot_button)
                   .set_style(dpp::cos_secondary)
                   .set_label("Siguiente ▶")
                   .set_id("badges:page:" + discordId + ":" + std::to_string(paginaActual + 1))
                   .set_disabled(paginaActual >= totalPaginas - 1);

            filaPaginacion.add_component(btnPrev);
            filaPaginacion.add_component(btnInfo);
            filaPaginacion.add_component(btnNext);

            contenedor.add_component_v2(filaPaginacion);
        }

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);

        return msg;
    }

} // namespace

dpp::slashcommand Badges::registrarComando(dpp::snowflake clientId) {
    return dpp::slashcommand("badges", "Muestra tu camino como collector en JENNIE", clientId);
}

void Badges::execute(
    const dpp::slashcommand_t& event,
    Database& database,
    JugadorDB& jugadores,
    InventarioDB& inventarioDB
) {
    event.thinking(false);
    const dpp::user& usuario = event.command.get_issuing_user();
    const std::string discordId = usuario.id.str();
    const std::string username = usuario.username;

    if (!jugadores.existeJugador(discordId)) {
        event.edit_response(
            UIHelpers::crearMensajeError("BADGES", "❌ No tienes una cuenta registrada. Usa **/start** primero.")
        );
        return;
    }

    LogrosDB logrosDB(database);
    logrosDB.crearTablas();

    event.edit_response(
        construirPanelBadges(discordId, username, 0, logrosDB, jugadores, inventarioDB)
    );
}

bool Badges::handleButton(
    const dpp::button_click_t& event,
    Database& database,
    JugadorDB& jugadores,
    InventarioDB& inventarioDB
) {
    if (event.custom_id.rfind("badges:", 0) != 0) {
        return false; // No es un botón de Badges
    }

    const auto partes = dividirCustomId(event.custom_id);
    if (partes.size() < 3) {
        return true;
    }

    const std::string& accion = partes[1];
    const std::string& duenoId = partes[2];
    const dpp::user& clicker = event.command.get_issuing_user();
    const std::string clickerId = clicker.id.str();

    // Solo el dueño del panel puede pulsar sus botones
    if (clickerId != duenoId) {
        event.reply(
            dpp::message("❌ Este panel de badges pertenece a otro jugador. Usa `/badges` para ver el tuyo.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    LogrosDB logrosDB(database);

    if (accion == "page" && partes.size() >= 4) {
        int paginaDestino = std::stoi(partes[3]);
        event.reply(
            dpp::ir_update_message,
            construirPanelBadges(duenoId, clicker.username, paginaDestino, logrosDB, jugadores, inventarioDB)
        );
        return true;
    }

    if (accion == "claim" && partes.size() >= 5) {
        int paginaActual = std::stoi(partes[3]);
        int logroId = std::stoi(partes[4]);

        // Buscar el logro en el catálogo
        std::vector<InfoLogro> todos = logrosDB.obtenerTodosLosLogros();
        const InfoLogro* logroObjetivo = nullptr;
        for (const auto& l : todos) {
            if (l.id == logroId) {
                logroObjetivo = &l;
                break;
            }
        }

        if (!logroObjetivo) {
            event.reply(
                dpp::message("❌ Ese logro ya no existe en el catálogo.")
                    .set_flags(dpp::m_ephemeral)
            );
            return true;
        }

        if (logrosDB.estaReclamado(duenoId, logroId)) {
            event.reply(
                dpp::message("✅ Ya habías reclamado **" + logroObjetivo->nombre + "** anteriormente.")
                    .set_flags(dpp::m_ephemeral)
            );
            return true;
        }

        int progresoActual = logrosDB.obtenerProgresoLogro(duenoId, *logroObjetivo, jugadores, inventarioDB);
        if (progresoActual < logroObjetivo->metaValor) {
            event.reply(
                dpp::message(
                    "⏳ **Aún no has completado** `" + logroObjetivo->nombre + "`.\n"
                    "Tu progreso actual es **" + std::to_string(progresoActual) + "/" +
                    std::to_string(logroObjetivo->metaValor) + "**. ¡Sigue jugando para desbloquearlo!"
                ).set_flags(dpp::m_ephemeral)
            );
            return true;
        }

        // ¡Completado! Reclamar, entregar premios y actualizar el panel en vivo
        if (logrosDB.reclamarLogro(duenoId, logroId, jugadores)) {
            event.reply(
                dpp::ir_update_message,
                construirPanelBadges(duenoId, clicker.username, paginaActual, logrosDB, jugadores, inventarioDB)
            );

            std::string msgPremio = "**¡Badge reclamado!** Has desbloqueado **" + logroObjetivo->nombre +
                                    "** y recibido **+" + std::to_string(logroObjetivo->recompensaJcoins) + " JCoins**";
            if (logroObjetivo->recompensaRubies > 0) {
                msgPremio += " y **+" + std::to_string(logroObjetivo->recompensaRubies) + " Rubíes**";
            }
            msgPremio += ".";

            event.follow_up(dpp::message(msgPremio).set_flags(dpp::m_ephemeral));
        } else {
            event.reply(
                dpp::message("❌ No se pudo reclamar el logro en este momento.")
                    .set_flags(dpp::m_ephemeral)
            );
        }
        return true;
    }

    return true;
}