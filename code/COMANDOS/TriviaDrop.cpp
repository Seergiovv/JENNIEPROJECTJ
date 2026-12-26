#include "TriviaDrop.h"
#include "../embeds/UIHelpers.h"
#include "../CCODE/Carta.h"
#include "../CCODE/Fan.h"
#include <random>
#include <vector>
#include <sstream>
#include <iostream>
#include <ctime>

namespace {

    constexpr int FANS_TRIVIA_ACIERTO = 12;

    struct PreguntaCompleta {
        std::string pregunta;
        std::vector<std::string> opciones;
        int opcionCorrecta;
    };

    std::vector<std::string> dividirId(const std::string& customId) {
        std::vector<std::string> partes;
        std::stringstream ss(customId);
        std::string item;
        while (std::getline(ss, item, '_')) {
            partes.push_back(item);
        }
        return partes;
    }

} // namespace

dpp::slashcommand TriviaDrop::registrarComando(dpp::snowflake clientId) {
    return dpp::slashcommand("triviadrop", "Responde una trivia de K-pop y consigue recompensas (Cooldown: 1 hora)", clientId);
}

void TriviaDrop::execute(
    const dpp::slashcommand_t& event,
    Database& /*database*/,
    JugadorDB& jugadores
) {
    try {
        event.thinking(false);
        const std::string discordId = event.command.get_issuing_user().id.str();

        if (!jugadores.existeJugador(discordId)) {
            event.edit_response(UIHelpers::crearMensajeError("TRIVIA", "❌ No tienes una cuenta registrada. Usa **/start** primero."));
            return;
        }

        if (!jugadores.intentarReclamarTriviaDrop(discordId)) {
            long long ultimo = jugadores.obtenerUltimoTriviaDrop(discordId);
            long long cooldown = jugadores.obtenerCooldownTriviaDrop(discordId);
            long long ahora = static_cast<long long>(std::time(nullptr));
            long long tiempoRestante = (ultimo + cooldown) - ahora;

            long long minutos = tiempoRestante / 60;
            long long segundos = tiempoRestante % 60;

            std::string tiempoStr = (minutos > 0)
                ? std::to_string(minutos) + "m " + std::to_string(segundos) + "s"
                : std::to_string(segundos) + "s";

            event.edit_response(
                UIHelpers::crearMensajeError("TRIVIA", "⏳ Estás en cooldown. Podrás hacer otro Trivia Drop en **" + tiempoStr + "**.")
            );
            return;
        }

        std::vector<PreguntaCompleta> banco = {
            { "¿Cuál es el nombre del fandom oficial de BLACKPINK?", {"BLINK", "ARMY", "ONCE", "MIDZY"}, 0 },
            { "¿En qué año debutó el icónico grupo masculino BTS?", {"2011", "2013", "2015", "2017"}, 1 },
            { "¿Qué miembro de BLACKPINK lanzó el exitoso sencillo en solitario titulado 'SOLO'?", {"Lisa", "Rosé", "Jennie", "Jisoo"}, 2 },
            { "¿A qué agencia o empresa pertenece el grupo femenino TWICE?", {"SM Entertainment", "JYP Entertainment", "YG Entertainment", "HYBE"}, 1 },
            { "¿Cuál es la canción debut con la que saltó a la fama el grupo aespa?", {"Next Level", "Savage", "Black Mamba", "Girls"}, 2 },
            { "¿Qué integrante de BTS es conocido mundialmente por su apodo 'Worldwide Handsome'?", {"Jimin", "Suga", "Jin", "Jungkook"}, 2 },
            { "¿Cuántas integrantes componen originalmente el grupo femenino ITZY?", {"4", "5", "7", "9"}, 1 },
            { "¿Con qué canción debutó el grupo Stray Kids bajo JYP Entertainment?", {"God's Menu", "Back Door", "District 9", "Miroh"}, 2 },
            { "¿Cuál es el nombre del primer álbum de estudio de LE SSERAFIM?", {"Unforgiven", "Antifragile", "Fearless", "Perfect Night"}, 0 },
            { "¿Qué grupo interpretó el exitoso tema 'DDU-DU DDU-DU' en 2018?", {"Red Velvet", "ITZY", "BLACKPINK", "(G)I-DLE"}, 2 },
            { "¿Cómo se llama el líder del grupo Stray Kids?", {"Felix", "Hyunjin", "Bang Chan", "Lee Know"}, 2 },
            { "¿Qué canción de NewJeans se convirtió en un fenómeno viral global en 2022?", {"Ditto", "Hype Boy", "Super Shy", "Attention"}, 1 },
            { "¿A qué grupo pertenece la famosa artista solista IU?", {"Es solista / EDAM", "BLACKPINK", "TWICE", "Red Velvet"}, 0 },
            { "¿Cuál es el color oficial del fandom de BTS (ARMY)?", {"Rosa", "Morado", "Amarillo", "Verde"}, 1 },
            { "¿Qué grupo femenino lanzó el álbum 'The Album' en 2020?", {"TWICE", "aespa", "BLACKPINK", "Red Velvet"}, 2 },
            { "¿En qué año debutó el grupo femenino Red Velvet bajo SM Entertainment?", {"2012", "2014", "2016", "2018"}, 1 },
            { "¿Cómo se llama el sub-fandom o nombre oficial de los seguidores de Stray Kids?", {"STAY", "MY", "MOA", "Neverland"}, 0 },
            { "¿Qué miembro de TWICE es originaria de Japón y forma parte de la 'J-Line'?", {"Nayeon", "Jihyo", "Momo", "Dahyun"}, 2 },
            { "¿Cuál fue el primer sencillo de BTS en alcanzar el número 1 en el Billboard Hot 100 de EE. UU.?", {"DNA", "Fake Love", "Dynamite", "Butter"}, 2 },
            { "¿Qué grupo lanzó el EP titulado 'Get Up' con canciones como 'Super Shy' y 'ETA'?", {"IVE", "Le Sserafim", "NewJeans", "NMIXX"}, 2 }
        };

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<size_t> distIndex(0, banco.size() - 1);
        PreguntaCompleta p = banco[distIndex(gen)];

        dpp::component fila;
        fila.set_type(dpp::cot_action_row);

        for (size_t i = 0; i < p.opciones.size(); ++i) {
            std::string customId = "trivia_" + discordId + "_" + std::to_string(i) + "_" + std::to_string(p.opcionCorrecta);

            dpp::component boton;
            boton.set_type(dpp::cot_button)
                 .set_style(dpp::cos_secondary)
                 .set_label(p.opciones[i])
                 .set_id(customId);

            fila.add_component(boton);
        }

        dpp::embed embed;
        embed.set_title("❓ ¡Trivia Drop de K-pop!")
             .set_color(0xBF0F2F)
             .set_description(
                 "**" + p.pregunta + "**\n\n"
                 "-# Pulsa la respuesta correcta para reclamar una carta aleatoria + JCoins."
             );

        dpp::message msg(event.command.channel_id, embed);
        msg.add_component(fila);

        event.edit_response(msg);

    } catch (const std::exception& e) {
        std::cerr << "[ERROR EXCEPCIÓN EN TRIVIA DROP]: " << e.what() << '\n';
        try {
            event.edit_response(UIHelpers::crearMensajeError("TRIVIA", std::string("❌ Error interno: ") + e.what()));
        } catch (...) {}
    }
}

bool TriviaDrop::handleButton(
    const dpp::button_click_t& event,
    Database& database,
    JugadorDB& jugadores,
    StockDB& stockDB
) {
    if (event.custom_id.rfind("trivia_", 0) != 0) {
        return false;
    }

    const auto partes = dividirId(event.custom_id);
    if (partes.size() < 4) {
        return true;
    }

    const std::string& duenoId = partes[1];
    const int indiceElegido = std::stoi(partes[2]);
    const int indiceCorrecto = std::stoi(partes[3]);
    const std::string clickerId = event.command.get_issuing_user().id.str();

    if (clickerId != duenoId) {
        event.reply(
            dpp::message("❌ Esta trivia pertenece a otro jugador. Usa `/triviadrop` para jugar la tuya.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    dpp::component filaDesactivada;
    filaDesactivada.set_type(dpp::cot_action_row);

    if (!event.command.msg.components.empty()) {
        for (const auto& btnOriginal : event.command.msg.components[0].components) {
            dpp::component btnCopy = btnOriginal;
            btnCopy.set_style(dpp::cos_secondary)
                   .set_disabled(true);
            filaDesactivada.add_component(btnCopy);
        }
    }

    dpp::embed embedResultado;
    embedResultado.set_color(0xBF0F2F);

    if (indiceElegido == indiceCorrecto) {
        const int recompensaJcoins = 300;
        jugadores.añadirDinero(duenoId, recompensaJcoins);
        ResultadoGananciaFans fanRes = jugadores.ganarFans(duenoId, FANS_TRIVIA_ACIERTO);

        Carta cartaObtenida;
        database.SQLEjecution("BEGIN IMMEDIATE TRANSACTION;");
        bool hayCarta = stockDB.reclamarCartaAleatoria(duenoId, cartaObtenida);
        if (hayCarta) {
            database.SQLEjecution("COMMIT;");
        } else {
            database.SQLEjecution("ROLLBACK;");
        }

        embedResultado.set_title("🎉 ¡Respuesta Correcta!");

        std::string bloqueFans =
            "\n> **Fans:** `+" + std::to_string(fanRes.fansGanados) + "` (Total: `" + std::to_string(fanRes.fansTotales) + "`)";
        if (fanRes.subioNivel) {
            bloqueFans += "\n> 🎉 **¡LEVEL UP!** Ahora eres **Nivel " + std::to_string(fanRes.nivelActual) +
                          "** (*" + fanRes.etiquetaFama + "*)";
        }

        if (hayCarta) {
            const std::string artista = cartaObtenida.getArtista().empty() ? "Unknown" : cartaObtenida.getArtista();
            std::string desc =
                "¡Has acertado la trivia y reclamado tus recompensas!\n\n"
                "> **Carta obtenida:** `" + cartaObtenida.getCodigo() + "` · **" + artista + "** (`" + cartaObtenida.getEra() + "`)\n"
                "> **Monedas:** `+" + std::to_string(recompensaJcoins) + "` <:JCOIN:1568627776485855283>" +
                bloqueFans;

            embedResultado.set_description(desc);

            if (!cartaObtenida.getImagen().empty() && cartaObtenida.getImagen().rfind("https://", 0) == 0) {
                embedResultado.set_image(cartaObtenida.getImagen());
            }
        } else {
            embedResultado.set_description(
                "¡Has acertado la trivia!\n\n"
                "> **Monedas:** `+" + std::to_string(recompensaJcoins) + "` <:JCOIN:1568627776485855283>" +
                bloqueFans + "\n"
                "-# No quedaban cartas disponibles en el stock en este momento."
            );
        }
    } else {
        embedResultado.set_title("❌ Respuesta Incorrecta")
                      .set_description(
                          "Esa no era la respuesta correcta.\n"
                          "-# Podrás volver a intentarlo cuando pase el cooldown de 1 hora."
                      );
    }

    dpp::message msgActualizado;
    msgActualizado.add_embed(embedResultado);
    if (!filaDesactivada.components.empty()) {
        msgActualizado.add_component(filaDesactivada);
    }

    event.reply(dpp::ir_update_message, msgActualizado);
    return true;
}