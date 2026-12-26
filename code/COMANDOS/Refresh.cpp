#include "Refresh.h"
#include <string>

// ⚠️ REEMPLAZA ESTE NÚMERO POR TU ID REAL DE DISCORD
constexpr dpp::snowflake DEVELOPER_ID = 790315279380381746;

void Refresh::execute(
    const dpp::slashcommand_t& event,
    Database& database,
    JugadorDB& jugadorDB
) {
    // 1. Filtro de seguridad: Solo el desarrollador puede ejecutar este comando
    if (event.command.usr.id != DEVELOPER_ID) {
        event.reply(dpp::message("❌ **Acceso denegado.** Este comando es solo para desarrolladores.").set_flags(dpp::m_ephemeral));
        return;
    }

    event.thinking();

    // 2. Obtener el usuario objetivo (si no se especifica, te lo aplicas a ti mismo)
    dpp::snowflake targetId = event.command.usr.id;
    dpp::command_value userParam = event.get_parameter("usuario");
    if (std::holds_alternative<dpp::snowflake>(userParam)) {
        targetId = std::get<dpp::snowflake>(userParam);
    }

    const std::string idStr = std::to_string(targetId);

    // 3. Comprobar que el jugador existe en la base de datos
    if (!jugadorDB.existeJugador(idStr)) {
        event.edit_response("❌ El usuario seleccionado no tiene un perfil registrado.");
        return;
    }

    // 4. Obtener qué cooldown se quiere resetear
    std::string opcion = std::get<std::string>(event.get_parameter("comando"));

    std::string query = "";
    std::string mensajeExito = "";

    // 5. Lógica de reseteo según la opción elegida
    if (opcion == "drop") {
        query = "UPDATE jugadores SET ultimo_drop = 0 WHERE discord_id = '" + idStr + "';";
        mensajeExito = "✅ **Cooldown de DROP reseteado** para <@" + idStr + ">.";
    }
    else if (opcion == "daily") {
        query = "UPDATE jugadores SET ultimo_daily = 0 WHERE discord_id = '" + idStr + "';";
        mensajeExito = "✅ **Cooldown de DAILY reseteado** para <@" + idStr + ">.";
    }
    else if (opcion == "pack") {
        query = "UPDATE jugadores SET ultimo_pack = 0 WHERE discord_id = '" + idStr + "';";
        mensajeExito = "✅ **Cooldown de PACK reseteado** para <@" + idStr + ">.";
    }
    else if (opcion == "triviadrop") {
        query = "UPDATE jugadores SET ultimo_trivdrop = 0 WHERE discord_id = '" + idStr + "';";
        mensajeExito = "✅ **Cooldown de TRIVIA DROP reseteado** para <@" + idStr + ">.";
    }
    else if (opcion == "all") {
        query = "UPDATE jugadores SET ultimo_drop = 0, ultimo_daily = 0, ultimo_pack = 0, ultimo_trivdrop = 0 WHERE discord_id = '" + idStr + "';";
        mensajeExito = "✅ **TODOS los cooldowns han sido reseteados** para <@" + idStr + ">.";
    }
    else {
        event.edit_response("❌ Opción de reseteo no válida.");
        return;
    }

    // 6. Ejecutar la actualización en la base de datos
    bool exito = database.SQLEjecution(query.c_str());

    if (exito) {
        event.edit_response(mensajeExito);
    } else {
        event.edit_response("❌ Fallo al resetear el cooldown en la base de datos.");
    }
}