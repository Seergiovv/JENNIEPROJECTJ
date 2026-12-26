//
// Created by sergi on 01/11/2026.
//

#include "Bazaar.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Caja.h"

#include <dpp/dpp.h>
#include <string>
#include <sstream>

namespace {
    constexpr uint32_t COLOR_BAZAAR = 0xBF0F2F;

    enum class TipoCompra {
        ComprarMini,
        ComprarSpecial,
        ComprarEmpowered
    };

    struct EstadoBazaar {
        dpp::snowflake usuarioId;
        TipoCompra tipo;
    };

    std::string serializarBazaar(const std::string& accion, const EstadoBazaar& estado) {
        std::stringstream ss;
        ss << "bazaar_" << accion << "_" << estado.usuarioId << "_" << static_cast<int>(estado.tipo);
        return ss.str();
    }

    bool deserializarBazaar(const std::string& customId, std::string& accion, EstadoBazaar& estado) {
        if (customId.rfind("bazaar_", 0) != 0) return false;

        std::size_t p1 = customId.find('_', 7);
        if (p1 == std::string::npos) return false;
        accion = customId.substr(7, p1 - 7);

        std::size_t p2 = customId.find('_', p1 + 1);
        if (p2 == std::string::npos) return false;

        estado.usuarioId = dpp::snowflake(customId.substr(p1 + 1, p2 - p1 - 1));
        estado.tipo = static_cast<TipoCompra>(std::stoi(customId.substr(p2 + 1)));
        return true;
    }

    // ==========================================
    // CREAR PANEL DEL BAZAAR
    // ==========================================
    dpp::message crearPanelBazaar(dpp::snowflake usuarioId, JugadorDB& jugadores) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_BAZAAR);

        const std::string idStr = std::to_string(usuarioId);
        int monedas = jugadores.obtenerDinero(idStr);
        int rubies = jugadores.obtenerRubies(idStr);
        int mini = jugadores.obtenerMiniBoxes(idStr);
        int special = jugadores.obtenerSpecialBoxes(idStr);
        int empowered = jugadores.obtenerEmpoweredBoxes(idStr);

        // CABECERA Y SALDO
        contenedor.add_component_v2(UIHelpers::crearTexto("🏛️ ***BAZAAR DE K-POP***"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "> **_Mis Jcoins_ <:JCOIN:1568627776485855283> :** `" + std::to_string(monedas) + "` |  **_Mis JRubys_ <:JRUBY:1568627761789280296> :** `" + std::to_string(rubies) + "`\n"
                "-# _Tus cajas actuales:_ <:MINIBOX:1568627773688520894> ***MiniBox:*** **" + std::to_string(mini) +
                "** | <:SPECIALBOX:1568627775093477456> ***SpecialBox:*** **" + std::to_string(special) +
                "** | <:EMPOWEREDBOX:1574487182553645140> ***EmpoweredBox:*** **" + std::to_string(empowered) + "**"
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // PRODUCTOS
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "• <:MINIBOX:1568627773688520894> **Mini Box **\n"
                "> _Precio:_ **1.000 <:JCOIN:1568627776485855283>**\n"
                "-# _Contiene 4 cartas._"
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "• <:SPECIALBOX:1568627775093477456> **Special Box**\n"
                "> _Precio:_ **2.500 <:JCOIN:1568627776485855283>**\n"
                "-# _Contiene 8 cartas._"
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "• <:EMPOWEREDBOX:1574487182553645140> **Empowered Box**\n"
                "> _Precio:_ **5.000 <:JCOIN:1568627776485855283> + 1 <:JRUBY:1568627761789280296>**\n"
                "-# _Contiene 15 cartas._"
            )
        );

        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // BOTONES DE COMPRA
        dpp::component fila;
        fila.set_type(dpp::cot_action_row);

        dpp::component btnMini;
        btnMini.set_type(dpp::cot_button)
               .set_style(dpp::cos_secondary)
               .set_label("MINI")
               .set_id(serializarBazaar("comprar", {usuarioId, TipoCompra::ComprarMini}));

        dpp::component btnSpecial;
        btnSpecial.set_type(dpp::cot_button)
                  .set_style(dpp::cos_secondary)
                  .set_label("SPECIAL")
                  .set_id(serializarBazaar("comprar", {usuarioId, TipoCompra::ComprarSpecial}));

        dpp::component btnEmpowered;
        btnEmpowered.set_type(dpp::cot_button)
                    .set_style(dpp::cos_secondary)
                    .set_label("EMPOWERED")
                    .set_id(serializarBazaar("comprar", {usuarioId, TipoCompra::ComprarEmpowered}));

        fila.add_component(btnMini);
        fila.add_component(btnSpecial);
        fila.add_component(btnEmpowered);

        contenedor.add_component_v2(fila);

        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2)
               .add_component_v2(contenedor);
        return mensaje;
    }

} // namespace

dpp::slashcommand Bazaar::registrarComando(dpp::snowflake clientId) {
    return dpp::slashcommand("bazaar", "Tienda para la compra de objetos especiales", clientId);
}

void Bazaar::execute(
    const dpp::slashcommand_t& event,
    dpp::cluster& /*bot*/,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    event.thinking();
    const auto usuarioId = event.command.get_issuing_user().id;

    if (!jugadores.existeJugador(std::to_string(usuarioId))) {
        event.edit_response(UIHelpers::crearMensajeError("BAZAAR", "❌ No tienes una cuenta registrada. Usa **/start** primero."));
        return;
    }

    event.edit_response(crearPanelBazaar(usuarioId, jugadores));
}

void Bazaar::handleButton(
    const dpp::button_click_t& event,
    JugadorDB& jugadores
) {
    std::string accion;
    EstadoBazaar estado;

    if (!deserializarBazaar(event.custom_id, accion, estado)) return;

    if (event.command.get_issuing_user().id != estado.usuarioId) {
        event.reply(UIHelpers::crearMensajeError("BAZAAR", "🔒 Este panel de tienda pertenece a otro jugador."));
        return;
    }

    const std::string idStr = std::to_string(estado.usuarioId);
    bool compraExitosa = false;
    std::string nombreCajaComprada = "";

    if (estado.tipo == TipoCompra::ComprarMini) {
        if (jugadores.restarDinero(idStr, 1000)) {
            jugadores.modificarMiniBoxes(idStr, 1);
            compraExitosa = true;
            nombreCajaComprada = "Mini Box";
        }
    } else if (estado.tipo == TipoCompra::ComprarSpecial) {
        if (jugadores.restarDinero(idStr, 2500)) {
            jugadores.modificarSpecialBoxes(idStr, 1);
            compraExitosa = true;
            nombreCajaComprada = "Special Box";
        }
    } else if (estado.tipo == TipoCompra::ComprarEmpowered) {
        // Comprobar si tiene suficientes JCoins (5000) y Rubíes (1)
        if (jugadores.obtenerDinero(idStr) >= 5000 && jugadores.obtenerRubies(idStr) >= 1) {
            if (jugadores.restarDinero(idStr, 5000) && jugadores.restarRubies(idStr, 1)) {
                jugadores.modificarEmpoweredBoxes(idStr, 1);
                compraExitosa = true;
                nombreCajaComprada = "Empowered Box";
            }
        }
    }

    if (!compraExitosa) {
        event.reply(UIHelpers::crearMensajeError("BAZAAR", "❌ **Fondos insuficientes** para realizar esta compra. ¡Ahorra más JCoins o Rubíes!"));
        return;
    }

    // Actualizar el panel con los nuevos saldos y recuentos
    event.reply(
        dpp::ir_update_message,
        crearPanelBazaar(estado.usuarioId, jugadores)
    );
}