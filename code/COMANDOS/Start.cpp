#include "Start.h"
#include "../embeds/UIHelpers.h"
#include "../DATABASE(CODE)/LogrosDB.h"

#include <string>

namespace {

    constexpr dpp::snowflake GUILD_ID(1554248280995659926);

    // ==========================================
    // CREACIÓN DEL EMBED DE BIENVENIDA (V2)
    // ==========================================
    dpp::message crearMensajeBienvenida(
        const std::string& username,
        int dinero,
        int rubies
    ) {
        dpp::component contenedor = UIHelpers::crearContenedorBase();

        // Título
        contenedor.add_component_v2(
            UIHelpers::crearTexto("✦ ***NEW ACCOUNT***")
        );

        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        // Mensaje de bienvenida
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "***Bienvenido,*** " + username + " ***!***\n"
                "_Tu cuenta en_ ***PROJECTJ - THE.CLAIMER*** "
                "_ha sido creada exitosamente!_"
            )
        );

        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // Saldo inicial de la Base de Datos (Monedas + Rubíes v0.0.4 + Logro Jennie Experience)
        std::string infoSaldo =
            "🪙 **KCOINS:** `" + std::to_string(dinero) + "`\n" +
            "♦️ **RUBÍES:** `" + std::to_string(rubies) + "`";

        contenedor.add_component_v2(
            UIHelpers::crearTexto(infoSaldo)
        );

        contenedor.add_component_v2(UIHelpers::crearSeparador());

        // Pie de mensaje con /help al final en texto pequeño
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "-# ✦ Usa /help para recibir ayuda con los comandos."
            )
        );

        dpp::message mensaje;
        mensaje.set_flags(dpp::m_using_components_v2)
               .add_component_v2(contenedor);

        return mensaje;
    }

} // namespace

// ==========================================
// REGISTRAR COMANDO SLASH
// ==========================================
void Start::registerCommand(dpp::cluster& bot) {
    dpp::slashcommand command(
        "start",
        "Crea tu cuenta en PROJECTJ",
        bot.me.id
    );

    bot.guild_command_create(command, GUILD_ID);
}

// ==========================================
// EJECUTAR COMANDO START
// ==========================================
void Start::execute(
    const dpp::slashcommand_t& event,
    Database& database,
    JugadorDB& jugadores
) {
    const dpp::user& usuario = event.command.get_issuing_user();
    const std::string discordId = usuario.id.str();
    const std::string username = usuario.username;

    // 1. Comprobar si ya existe el jugador
    if (jugadores.existeJugador(discordId)) {
        event.reply(
            UIHelpers::crearMensajeError(
                "START",
                "❌ Ya tienes una cuenta registrada en THE CLAIMER."
            )
        );
        return;
    }

    // 2. Crear cuenta en base de datos
    if (!jugadores.crearJugador(discordId, username)) {
        if (jugadores.existeJugador(discordId)) {
            event.reply(
                UIHelpers::crearMensajeError(
                    "START",
                    "❌ Ya tienes una cuenta registrada en THE CLAIMER."
                )
            );
            return;
        }

        event.reply(
            UIHelpers::crearMensajeError(
                "START",
                "❌ No se ha podido crear tu cuenta. Inténtalo de nuevo más tarde."
            )
        );
        return;
    }

    // 3. Reclamar automáticamente el logro ID 1 ("JENNIE EXPERIENCE") al registrarse
    LogrosDB logrosDB(database);
    logrosDB.reclamarLogro(discordId, 1, jugadores);

    // 4. Obtener saldos actualizados con la recompensa del logro aplicada
    const int dinero = jugadores.obtenerDinero(discordId);
    const int rubies = jugadores.obtenerRubies(discordId);

    // 5. Enviar mensaje de bienvenida en V2 con el saldo total
    event.reply(crearMensajeBienvenida(username, dinero, rubies));
}