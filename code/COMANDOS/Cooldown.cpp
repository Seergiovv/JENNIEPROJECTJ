#include "Cooldown.h"
#include "../embeds/UIHelpers.h"
#include "Drop.h"
#include "Daily.h"

#include <ctime>
#include <string>
#include <sstream>

namespace {
    constexpr uint32_t COLOR_COOLDOWNS = 0x932F60;

    // Tiempos totales en segundos
    constexpr long long COOLDOWN_PACK_SEGS = 28800;         // 8 horas
    constexpr long long COOLDOWN_TRAIN_SEGS = 20 * 60;      // 20 minutos
    constexpr long long COOLDOWN_PERF_SEGS = 5 * 3600;      // 5 horas
    constexpr long long COOLDOWN_COMEBACK_SEGS = 12 * 3600; // 12 horas

    // Estructura de estado para los botones de paginación
    struct EstadoCooldown {
        dpp::snowflake usuarioId;
        int pagina = 0; // 0 = Cooldowns generales, 1 = Assignments
    };

    std::string serializarEstado(const std::string& accion, const EstadoCooldown& estado) {
        std::stringstream ss;
        ss << "cd_" << accion << "_" << estado.usuarioId << "_" << estado.pagina;
        return ss.str();
    }

    bool deserializarEstado(const std::string& customId, std::string& accion, EstadoCooldown& estado) {
        if (customId.rfind("cd_", 0) != 0) return false;

        std::size_t p1 = customId.find('_', 3);
        if (p1 == std::string::npos) return false;
        accion = customId.substr(3, p1 - 3);

        std::size_t p2 = customId.find('_', p1 + 1);
        if (p2 == std::string::npos) {
            estado.usuarioId = dpp::snowflake(customId.substr(p1 + 1));
            estado.pagina = 0;
            return true;
        }

        estado.usuarioId = dpp::snowflake(customId.substr(p1 + 1, p2 - p1 - 1));
        estado.pagina = std::stoi(customId.substr(p2 + 1));
        return true;
    }

    std::string formatoTiempo(long long segundos) {
        if (segundos <= 0) return "**Disponible**";

        const long long horas = segundos / 3600;
        const long long minutos = (segundos % 3600) / 60;
        const long long seg = segundos % 60;

        if (horas > 0) {
            return "⏳ **" + std::to_string(horas) + "h " + std::to_string(minutos) + "m " + std::to_string(seg) + "s**";
        }
        if (minutos > 0) {
            return "⏳ **" + std::to_string(minutos) + "m " + std::to_string(seg) + "s**";
        }
        return "⏳ **" + std::to_string(seg) + "s**";
    }

    long long calcularRestante(long long ultimoUso, long long cooldownTotal) {
        if (ultimoUso <= 0) return 0;
        const long long ahora = static_cast<long long>(std::time(nullptr));
        const long long restante = cooldownTotal - (ahora - ultimoUso);
        return (restante > 0) ? restante : 0;
    }

    // ==========================================
    // CONSTRUCTOR DE PÁGINAS V2
    // ==========================================
    dpp::component crearPanelCooldownPagina(dpp::snowflake usuarioId, JugadorDB& jugadores, int pagina) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_COOLDOWNS);

        const std::string idStr = std::to_string(usuarioId);
        const long long ahora = static_cast<long long>(std::time(nullptr));

       if (pagina == 0) {
            // ================= PÁGINA 0: COOLDOWNS GENERALES =================
            contenedor.add_component_v2(UIHelpers::crearTexto("✦ ***MY COOLDOWNS (1/2)***"));
            contenedor.add_component_v2(UIHelpers::crearSeparador(true));

            // DROP
            const long long cooldownDrop = Drop::obtenerCooldown(usuarioId, jugadores);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "### <:DROP:1568627772203728967> ***DROP***  ·  `/drop`\n"
                    "-# Obtén una carta disponible en stock\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownDrop)
                )
            );
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            // DAILY
            const long long cooldownDaily = Daily::obtenerCooldown(usuarioId, jugadores);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "### <:DIARIO:1568627768894427208> ***DAILY***  ·  `/daily`\n"
                    "-# De una a tres cartas, ¡prueba tu suerte!\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownDaily)
                )
            );
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            // PACK
            const long long ultimoPack = jugadores.obtenerUltimoPack(idStr);
            const long long cooldownPack = calcularRestante(ultimoPack, COOLDOWN_PACK_SEGS);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "### <:PAQUETE:1568627770957889536> ***PACK***  ·  `/pack`\n"
                    "-# Abre tu caja y obtén 4 cartas\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownPack)
                )
            );
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            // TRIVIA DROP (NUEVO)
            const long long ultimoTriviaDrop = jugadores.obtenerUltimoTriviaDrop(idStr);
            const long long cooldownTriviaDrop = jugadores.obtenerCooldownTriviaDrop(idStr);
            const long long tiempoTriviaDrop = calcularRestante(ultimoTriviaDrop, cooldownTriviaDrop);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "### <:TRIVIADROP:1574487385583124601> ***TRIVIA DROP***  ·  `/triviadrop`\n"
                    "-# Responde la trivia y consigue cofres o cartas\n"
                    "> _Tiempo:_ " + formatoTiempo(tiempoTriviaDrop)
                )
            );

        } else {
            // ================= PÁGINA 1: ASSIGNMENTS =================
            contenedor.add_component_v2(UIHelpers::crearTexto("✦ ***AGENCY ASSIGNMENTS (2/2)***"));
            contenedor.add_component_v2(UIHelpers::crearSeparador(true));

            // TRAIN
            const long long ultimoTrain = jugadores.obtenerUltimoTrain(idStr);
            const long long cooldownTrain = calcularRestante(ultimoTrain, COOLDOWN_TRAIN_SEGS);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "### <:TRAIN:1574487524733358381> ***TRAIN***  ·  `/train`\n"
                    "-# Sesión rápida de entrenamiento (JCoins)\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownTrain)
                )
            );
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            // PERFORMANCE
            const long long ultimoPerf = jugadores.obtenerUltimoPerformance(idStr);
            const long long cooldownPerf = calcularRestante(ultimoPerf, COOLDOWN_PERF_SEGS);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "• ***PERFORMANCE***  ·  `/performance`\n"
                    "-# Actuación en directo con opción a Rubí\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownPerf)
                )
            );
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            // COMEBACK
            const long long ultimoComeback = jugadores.obtenerUltimoComeback(idStr);
            const long long cooldownComeback = calcularRestante(ultimoComeback, COOLDOWN_COMEBACK_SEGS);
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "• ***COMEBACK***  ·  `/comeback`\n"
                    "-# Gran lanzamiento musical (Altas recompensas)\n"
                    "> _Tiempo:_ " + formatoTiempo(cooldownComeback)
                )
            );
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // BOTONES DE PAGINACIÓN V2
        dpp::component fila;
        fila.set_type(dpp::cot_action_row);

        EstadoCooldown estadoAnt{usuarioId, 0};
        dpp::component btnGeneral;
        btnGeneral.set_type(dpp::cot_button)
                  .set_style(pagina == 0 ? dpp::cos_primary : dpp::cos_secondary)
                  .set_label("📦 Cooldowns")
                  .set_id(serializarEstado("pag", estadoAnt))
                  .set_disabled(pagina == 0);

        EstadoCooldown estadoSig{usuarioId, 1};
        dpp::component btnAssignments;
        btnAssignments.set_type(dpp::cot_button)
                      .set_style(pagina == 1 ? dpp::cos_primary : dpp::cos_secondary)
                      .set_label("📋 Assignments")
                      .set_id(serializarEstado("pag", estadoSig))
                      .set_disabled(pagina == 1);

        fila.add_component(btnGeneral);
        fila.add_component(btnAssignments);
        contenedor.add_component_v2(fila);

        return contenedor;
    }

    dpp::message crearMensajeCooldown(dpp::snowflake usuarioId, JugadorDB& jugadores, int pagina) {
        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2)
               .add_component_v2(crearPanelCooldownPagina(usuarioId, jugadores, pagina));
        return mensaje;
    }

} // namespace

// ==========================================
// EJECUCIÓN DEL COMANDO SLASH (/cooldown)
// ==========================================
void Cooldown::execute(
    const dpp::slashcommand_t& event,
    dpp::cluster& /*bot*/,
    JugadorDB& jugadores,
    StockDB& /*stock*/,
    InventarioDB& /*inventario*/
) {
    event.thinking();
    const auto usuarioId = event.command.get_issuing_user().id;
    event.edit_response(crearMensajeCooldown(usuarioId, jugadores, 0));
}

// ==========================================
// MANEJO DE CLICS DE BOTONES (Paginación)
// ==========================================
void Cooldown::handleButton(
    const dpp::button_click_t& event,
    JugadorDB& jugadores
) {
    std::string accion;
    EstadoCooldown estado;

    if (!deserializarEstado(event.custom_id, accion, estado)) return;

    if (event.command.get_issuing_user().id != estado.usuarioId) {
        event.reply(UIHelpers::crearMensajeError("COOLDOWNS", "No puedes ver los ***COOLDOWNS*** de otro jugador."));
        return;
    }

    event.reply(
        dpp::ir_update_message,
        crearMensajeCooldown(estado.usuarioId, jugadores, estado.pagina)
    );
}