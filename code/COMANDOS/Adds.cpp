//
// Created by sergi on 02/11/2026.
//

#include "Adds.h"
#include "../embeds/UIHelpers.h"

#include <dpp/dpp.h>
#include <string>
#include <iostream>

dpp::slashcommand Adds::registrarComando(dpp::snowflake clientId) {
    dpp::slashcommand addsCmd("adds", "[DEV] Añade recursos o cajas a tu cuenta", clientId);

    addsCmd.add_option(
        dpp::command_option(dpp::co_string, "recurso", "Qué recurso quieres añadir", true)
            .add_choice(dpp::command_option_choice("JCoins (Monedas)", std::string("jcoins")))
            .add_choice(dpp::command_option_choice("Rubíes", std::string("rubies")))
            .add_choice(dpp::command_option_choice("Mini Box", std::string("mini")))
            .add_choice(dpp::command_option_choice("Special Box", std::string("special")))
            .add_choice(dpp::command_option_choice("Empowered Box", std::string("empowered")))
            .add_choice(dpp::command_option_choice("Chest", std::string("chest")))
    );

    addsCmd.add_option(
        dpp::command_option(dpp::co_integer, "cantidad", "Cantidad a añadir", true)
    );

    return addsCmd;
}

void Adds::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    try {
        event.thinking(true); // true para que sea efímero (solo lo veas tú)
        const std::string discordId = std::to_string(event.command.get_issuing_user().id);

        if (!jugadores.existeJugador(discordId)) {
            event.edit_response(UIHelpers::crearMensajeError("ADDS", "No tienes una cuenta registrada."));
            return;
        }

        std::string recurso = std::get<std::string>(event.get_parameter("recurso"));
        int cantidad = static_cast<int>(std::get<int64_t>(event.get_parameter("cantidad")));

        if (cantidad <= 0) {
            event.edit_response(UIHelpers::crearMensajeError("ADDS", "La cantidad debe ser mayor a 0."));
            return;
        }

        std::string mensajeExito = "";

        if (recurso == "jcoins") {
            jugadores.añadirDinero(discordId, cantidad);
            mensajeExito = "Has añadido **" + std::to_string(cantidad) + " JCoins** a tu cuenta.";
        }
        else if (recurso == "rubies") {
            jugadores.añadirRubies(discordId, cantidad);
            mensajeExito = "Has añadido **" + std::to_string(cantidad) + " Rubíes** a tu cuenta.";
        }
        else if (recurso == "mini") {
            jugadores.modificarMiniBoxes(discordId, cantidad);
            mensajeExito = "Has recibido **" + std::to_string(cantidad) + " Mini Box(es)**.";
        }
        else if (recurso == "special") {
            jugadores.modificarSpecialBoxes(discordId, cantidad);
            mensajeExito = "Has recibido **" + std::to_string(cantidad) + " Special Box(es)**.";
        }
        else if (recurso == "empowered") {
            jugadores.modificarEmpoweredBoxes(discordId, cantidad);
            mensajeExito = "Has recibido **" + std::to_string(cantidad) + " Empowered Box(es)**.";
        }
        else if (recurso == "chest") {
            jugadores.modificarChest(discordId, cantidad);
            mensajeExito = "Has recibido **" + std::to_string(cantidad) + " Cofre(s)**.";
        }

        event.edit_response(UIHelpers::crearMensajeError("ADDS", "✅ " + mensajeExito));

    } catch (const std::exception& e) {
        std::cerr << "[ERROR EXCEPCIÓN EN ADDS]: " << e.what() << '\n';
        try {
            event.edit_response(UIHelpers::crearMensajeError("ADDS", std::string("❌ Error interno: ") + e.what()));
        } catch (...) {}
    } catch (...) {
        std::cerr << "[ERROR EXCEPCIÓN DESCONOCIDA EN ADDS]\n";
        try {
            event.edit_response(UIHelpers::crearMensajeError("ADDS", "❌ Error interno desconocido."));
        } catch (...) {}
    }
}