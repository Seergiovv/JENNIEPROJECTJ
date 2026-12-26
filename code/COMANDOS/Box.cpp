#include "Box.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Caja.h"
#include "../RENDERING/DownloadUtils.h"
#include "../RENDERING/ImageUtils.h"

#include <dpp/dpp.h>
#include <string>
#include <vector>
#include <chrono>

dpp::slashcommand Box::registrarComando(dpp::snowflake clientId) {
    dpp::slashcommand boxCmd("box", "Gestiona, abre o regala tus cajas de cartas", clientId);

    boxCmd.add_option(
        dpp::command_option(dpp::co_string, "accion", "Qué quieres hacer con la caja", true)
            .add_choice(dpp::command_option_choice("Abrir", std::string("abrir")))
            .add_choice(dpp::command_option_choice("Regalar", std::string("regalar")))
    );

    boxCmd.add_option(
        dpp::command_option(dpp::co_string, "tipo", "Tipo de caja", true)
            .add_choice(dpp::command_option_choice("Mini Box (4 cartas)", std::string("mini")))
            .add_choice(dpp::command_option_choice("Special Box (8 cartas)", std::string("special")))
            .add_choice(dpp::command_option_choice("Empowered Box (15 cartas)", std::string("empowered")))
    );

    boxCmd.add_option(
        dpp::command_option(dpp::co_user, "usuario", "A quién quieres regalar la caja", false)
    );

    return boxCmd;
}

void Box::execute(
    const dpp::slashcommand_t& event,
    dpp::cluster& /*bot*/,
    Database& /*database*/,
    JugadorDB& jugadores,
    StockDB& stockDB,
    InventarioDB& /*inventarioDB*/
) {
    auto tiempoInicio = std::chrono::steady_clock::now();

    event.thinking();
    const auto usuarioId = event.command.get_issuing_user().id;
    const std::string idStr = std::to_string(usuarioId);

    if (!jugadores.existeJugador(idStr)) {
        event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ No tienes una cuenta registrada. Usa **/start** primero."));
        return;
    }

    std::string accion = std::get<std::string>(event.get_parameter("accion"));
    std::string tipoStr = std::get<std::string>(event.get_parameter("tipo"));

    TipoCaja tipoCaja = TipoCaja::Mini;
    if (tipoStr == "special") tipoCaja = TipoCaja::Special;
    else if (tipoStr == "empowered") tipoCaja = TipoCaja::Empowered;

    Caja caja(tipoCaja);

    if (accion == "abrir") {
        int cajasDisponibles = 0;
        if (tipoCaja == TipoCaja::Mini) cajasDisponibles = jugadores.obtenerMiniBoxes(idStr);
        else if (tipoCaja == TipoCaja::Special) cajasDisponibles = jugadores.obtenerSpecialBoxes(idStr);
        else if (tipoCaja == TipoCaja::Empowered) cajasDisponibles = jugadores.obtenerEmpoweredBoxes(idStr);

        if (cajasDisponibles <= 0) {
            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ No te quedan unidades de esta **" + caja.obtenerNombre() + "**.\nVisita el **/bazaar** para conseguir más."));
            return;
        }

        bool cajaDescontada = false;
        if (tipoCaja == TipoCaja::Mini) cajaDescontada = jugadores.modificarMiniBoxes(idStr, -1);
        else if (tipoCaja == TipoCaja::Special) cajaDescontada = jugadores.modificarSpecialBoxes(idStr, -1);
        else if (tipoCaja == TipoCaja::Empowered) cajaDescontada = jugadores.modificarEmpoweredBoxes(idStr, -1);

        if (!cajaDescontada) {
            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ Hubo un error al descontar la caja de tu inventario."));
            return;
        }

        std::vector<Carta> cartasObtenidas;
        int cantidadAConsultar = caja.obtenerCantidadCartas();

        if (!stockDB.reclamarCartasMultiples(idStr, cantidadAConsultar, cartasObtenidas)) {
            if (tipoCaja == TipoCaja::Mini) jugadores.modificarMiniBoxes(idStr, 1);
            else if (tipoCaja == TipoCaja::Special) jugadores.modificarSpecialBoxes(idStr, 1);
            else if (tipoCaja == TipoCaja::Empowered) jugadores.modificarEmpoweredBoxes(idStr, 1);

            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ No hay suficiente stock en la base de datos. ¡Se te ha devuelto la caja!"));
            return;
        }

        auto tiempoActual = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(tiempoActual - tiempoInicio).count() > 30) {
            if (tipoCaja == TipoCaja::Mini) jugadores.modificarMiniBoxes(idStr, 1);
            else if (tipoCaja == TipoCaja::Special) jugadores.modificarSpecialBoxes(idStr, 1);
            else if (tipoCaja == TipoCaja::Empowered) jugadores.modificarEmpoweredBoxes(idStr, 1);

            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ Tiempo de espera agotado. Caja devuelta por seguridad."));
            return;
        }

        std::vector<std::vector<unsigned char>> buffersCartas = DownloadUtils::descargarMultiplesImagenesAsync(cartasObtenidas);

        int columnas = 4;
        if (tipoCaja == TipoCaja::Empowered) {
            columnas = 5;
        }

        std::vector<unsigned char> pngCollage = ImageUtils::generarColageCartas(buffersCartas, columnas);

        dpp::embed embed;
        embed.set_title("¡Has abierto una " + caja.obtenerNombre() + "!");
        embed.set_color(UIHelpers::COLOR_PROJECTJ);
        embed.set_description("Se han añadido **" + std::to_string(cartasObtenidas.size()) + " ** <:DROP:1568627772203728967> a tu inventario:");

        std::string bloqueCartas = "";
        int contador = 1;

        for (const auto& carta : cartasObtenidas) {
            std::string tagIndice = (!carta.getIsSecret() && !carta.getIndiceFormateado().empty())
                ? " `" + carta.getIndiceFormateado() + "`"
                : " `SECRET COLLECTION`";

            bloqueCartas += "`" + std::to_string(contador++) + ".` **" + carta.getArtista() + "** · " + carta.getEra() + tagIndice + "\n";
        }

        embed.add_field("<:DROP:1568627772203728967> Cartas Obtenidas", bloqueCartas, false);
        embed.set_footer(dpp::embed_footer().set_text("JENNIE ✦ ").set_icon("https://cdn.discordapp.com/emojis/1568627767334142023.png"));

        dpp::message msg;
        if (!pngCollage.empty()) {
            std::string contenidoPng(pngCollage.begin(), pngCollage.end());
            msg.add_file("box_collage.png", contenidoPng);
            embed.set_image("attachment://box_collage.png");
        }

        msg.add_embed(embed);
        event.edit_response(msg);
    }
    else if (accion == "regalar") {
        auto usuarioDestinoOpt = event.get_parameter("usuario");

        if (!usuarioDestinoOpt.index()) {
            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ Debes especificar un **usuario** válido para regalar la caja."));
            return;
        }

        dpp::snowflake idDestino = std::get<dpp::snowflake>(usuarioDestinoOpt);

        if (idDestino == usuarioId) {
            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ ¡No puedes regalarte una caja a ti mismo!"));
            return;
        }

        int cajasDisponibles = 0;
        if (tipoCaja == TipoCaja::Mini) cajasDisponibles = jugadores.obtenerMiniBoxes(idStr);
        else if (tipoCaja == TipoCaja::Special) cajasDisponibles = jugadores.obtenerSpecialBoxes(idStr);
        else if (tipoCaja == TipoCaja::Empowered) cajasDisponibles = jugadores.obtenerEmpoweredBoxes(idStr);

        if (cajasDisponibles <= 0) {
            event.edit_response(UIHelpers::crearMensajeError("BOX", "❌ No tienes unidades de esta **" + caja.obtenerNombre() + "** para regalar."));
            return;
        }

        if (tipoCaja == TipoCaja::Mini) {
            jugadores.modificarMiniBoxes(idStr, -1);
            jugadores.modificarMiniBoxes(std::to_string(idDestino), 1);
        } else if (tipoCaja == TipoCaja::Special) {
            jugadores.modificarSpecialBoxes(idStr, -1);
            jugadores.modificarSpecialBoxes(std::to_string(idDestino), 1);
        } else if (tipoCaja == TipoCaja::Empowered) {
            jugadores.modificarEmpoweredBoxes(idStr, -1);
            jugadores.modificarEmpoweredBoxes(std::to_string(idDestino), 1);
        }

        event.edit_response(
            UIHelpers::crearMensajeExito(
                "BOX REGALADA",
                "<:MINIBOX:1568627773688520894> Has regalado con éxito una **" + caja.obtenerNombre() +
                "** a <@" + std::to_string(idDestino) + ">."
            )
        );
    }
}