#include "Chest.h"
#include "../embeds/UIHelpers.h"
#include <iostream>

dpp::slashcommand Chest::registrarComando(dpp::snowflake clientId) {
    dpp::slashcommand chestCmd("chest", "Gestiona y abre tus cofres de recompensas", clientId);

    // Subcomando: abrir
    dpp::command_option abrirOpt(dpp::co_sub_command, "abrir", "Abre un cofre de tu inventario");
    chestCmd.add_option(abrirOpt);

    // Subcomando: regalar (añadiendo las opciones de forma independiente)
    dpp::command_option regalarOpt(dpp::co_sub_command, "regalar", "Regala un cofre a otro usuario");
    regalarOpt.add_option(dpp::command_option(dpp::co_user, "usuario", "Usuario al que quieres regalar el cofre", true));
    regalarOpt.add_option(dpp::command_option(dpp::co_integer, "cantidad", "Cantidad de cofres a regalar (por defecto 1)", false));
    
    chestCmd.add_option(regalarOpt);

    return chestCmd;
}

void Chest::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    try {
        event.thinking(true);
        const std::string discordId = std::to_string(event.command.get_issuing_user().id);

        if (!jugadores.existeJugador(discordId)) {
            event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ No tienes una cuenta registrada."));
            return;
        }

        // Obtener el subcomando ejecutado
        auto command_data = event.command.get_command_interaction();
        if (command_data.options.empty()) {
            event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ Debes especificar un subcomando (abrir o regalar)."));
            return;
        }

        std::string subCommandName = command_data.options[0].name;

        if (subCommandName == "abrir") {
            int cofresDisponibles = jugadores.obtenerChest(discordId);

            if (cofresDisponibles <= 0) {
                event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ No tienes ningún cofre en tu inventario. ¡Consigue uno con `/speeddrop`!"));
                return;
            }

            // 1. Abrir el cofre (Genera 500-1000 monedas y 0-1 rubíes)
            RecompensaCofre recompensa = Cofre::abrirCofre();

            // 2. Modificar la base de datos (Restar 1 cofre, sumar monedas y rubíes)
            jugadores.modificarChest(discordId, -1);
            jugadores.añadirDinero(discordId, recompensa.monedas);
            if (recompensa.rubies > 0) {
                jugadores.añadirRubies(discordId, recompensa.rubies);
            }

            // 3. Crear embed de éxito limpio
            dpp::embed embed;
            embed.set_title("📦 ¡Cofre Abierto con Éxito!")
                 .set_color(0xFFD700) // Dorado
                 .add_field("🪙 Monedas obtenidas", "+" + std::to_string(recompensa.monedas), true)
                 .add_field("💎 Rubíes obtenidos", "+" + std::to_string(recompensa.rubies), true)
                 .set_footer(dpp::embed_footer{ "¡Sigue jugando para conseguir más cofres!" });

            event.edit_response(dpp::message().add_embed(embed));
        }
        else if (subCommandName == "regalar") {
            // Extraer parámetros del subcomando regalar
            const auto& subOptions = command_data.options[0].options;
            std::string targetUserId = "";
            int cantidadRegalo = 1;

            for (const auto& opt : subOptions) {
                if (opt.name == "usuario") {
                    targetUserId = std::to_string(std::get<dpp::snowflake>(opt.value));
                }
                else if (opt.name == "cantidad") {
                    cantidadRegalo = static_cast<int>(std::get<int64_t>(opt.value));
                }
            }

            if (targetUserId.empty() || targetUserId == discordId) {
                event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ No puedes regalarte cofres a ti mismo o el usuario no es válido."));
                return;
            }

            if (cantidadRegalo <= 0) {
                event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ La cantidad a regalar debe ser mayor a 0."));
                return;
            }

            // Comprobar si el emisor tiene suficientes cofres
            int cofresEmisor = jugadores.obtenerChest(discordId);
            if (cofresEmisor < cantidadRegalo) {
                event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ No tienes suficientes cofres. Tienes: " + std::to_string(cofresEmisor)));
                return;
            }

            // Asegurar que el receptor existe en la base de datos (puedes ajustarlo según tu lógica de registro)
            if (!jugadores.existeJugador(targetUserId)) {
                event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ El usuario receptor no está registrado en el bot."));
                return;
            }

            // Realizar la transferencia
            jugadores.modificarChest(discordId, -cantidadRegalo);
            jugadores.modificarChest(targetUserId, cantidadRegalo);

            dpp::embed embed;
            embed.set_title("🎁 ¡Regalo Enviado!")
                 .set_color(0x00FF00) // Verde
                 .set_description("Has regalado **" + std::to_string(cantidadRegalo) + " cofre(s)** correctamente.");

            event.edit_response(dpp::message().add_embed(embed));
        }

    } catch (const std::exception& e) {
        std::cerr << "[ERROR EXCEPCIÓN EN CHEST]: " << e.what() << '\n';
        try {
            event.edit_response(UIHelpers::crearMensajeError("CHEST", std::string("❌ Error interno: ") + e.what()));
        } catch (...) {}
    } catch (...) {
        std::cerr << "[ERROR EXCEPCIÓN DESCONOCIDA EN CHEST]\n";
        try {
            event.edit_response(UIHelpers::crearMensajeError("CHEST", "❌ Error interno desconocido."));
        } catch (...) {}
    }
}