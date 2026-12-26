#include "CollectionAdmin.h"

#include <cstdint>
#include <string>
#include <variant>
#include <vector>
/*
namespace {

constexpr dpp::snowflake ADMIN_USER_ID = 790315279380381746;
constexpr dpp::snowflake GUILD_ID = 1554248280995659926;

bool esUrlHttps(const std::string& url) {
    return url.rfind("https://", 0) == 0;
}

dpp::message respuesta(const std::string& texto, bool exito) {
    return dpp::message(texto)
        .set_flags(dpp::m_ephemeral);
}

} // namespace


void CollectionAdmin::registerCommand(
    dpp::cluster& bot,
    CollectionsDB& collections
) {
    dpp::slashcommand comando(
        "collection-admin",
        "Administrar las colecciones del bot",
        bot.me.id
    );

    // Añadir una era.
    dpp::command_option anadirEra(
        dpp::co_sub_command,
        "anadir-era",
        "Crear una nueva era para un grupo"
    );

    anadirEra.add_option(
        dpp::command_option(
            dpp::co_string,
            "grupo",
            "Nombre del grupo",
            true
        )
    );

    anadirEra.add_option(
        dpp::command_option(
            dpp::co_string,
            "era",
            "Nombre de la era",
            true
        )
    );

    anadirEra.add_option(
        dpp::command_option(
            dpp::co_string,
            "imagen",
            "URL HTTPS de la imagen especial",
            true
        )
    );

    comando.add_option(anadirEra);

    // Añadir un idol.
    dpp::command_option anadirIdol(
        dpp::co_sub_command,
        "anadir-idol",
        "Añadir un idol a una colección"
    );

    anadirIdol.add_option(
        dpp::command_option(
            dpp::co_integer,
            "collection_id",
            "ID numérico de la colección",
            true
        )
    );

    anadirIdol.add_option(
        dpp::command_option(
            dpp::co_string,
            "idol",
            "Nombre del idol",
            true
        )
    );

    comando.add_option(anadirIdol);

    // Cambiar la imagen especial.
    dpp::command_option editarImagen(
        dpp::co_sub_command,
        "editar-imagen",
        "Cambiar la imagen especial de una colección"
    );

    editarImagen.add_option(
        dpp::command_option(
            dpp::co_integer,
            "collection_id",
            "ID numérico de la colección",
            true
        )
    );

    editarImagen.add_option(
        dpp::command_option(
            dpp::co_string,
            "imagen",
            "Nueva URL HTTPS de la imagen",
            true
        )
    );

    comando.add_option(editarImagen);

    // Consultar las eras de un grupo.
    dpp::command_option verEras(
        dpp::co_sub_command,
        "ver-eras",
        "Consultar las eras registradas de un grupo"
    );

    verEras.add_option(
        dpp::command_option(
            dpp::co_string,
            "grupo",
            "Nombre del grupo",
            true
        )
    );

    comando.add_option(verEras);

    bot.guild_command_create(
        comando,
        GUILD_ID
    );

    bot.on_slashcommand(
        [&collections](const dpp::slashcommand_t& event) {
            if (
                event.command.get_command_name() !=
                "collection-admin"
            ) {
                return;
            }

            // Solo el propietario autorizado puede utilizarlo.
            if (event.command.usr.id != ADMIN_USER_ID) {
                event.reply(
                    dpp::message(
                        "❌ No tienes permiso para utilizar "
                        "este comando."
                    ).set_flags(dpp::m_ephemeral)
                );
                return;
            }

            const auto& opciones =
                event.command.get_command_interaction().options;

            if (opciones.empty()) {
                event.reply(
                    dpp::message(
                        "❌ No se ha seleccionado ninguna acción."
                    ).set_flags(dpp::m_ephemeral)
                );
                return;
            }

            const auto& subcomando = opciones.front();

            auto obtenerTexto =
                [&subcomando](const std::string& nombre)
                    -> std::string {
                    for (const auto& opcion : subcomando.options) {
                        if (opcion.name == nombre) {
                            if (
                                std::holds_alternative<std::string>(
                                    opcion.value
                                )
                            ) {
                                return std::get<std::string>(
                                    opcion.value
                                );
                            }
                        }
                    }

                    return "";
                };

            auto obtenerId =
                [&subcomando](const std::string& nombre)
                    -> int64_t {
                    for (const auto& opcion : subcomando.options) {
                        if (opcion.name == nombre) {
                            if (
                                std::holds_alternative<int64_t>(
                                    opcion.value
                                )
                            ) {
                                return std::get<int64_t>(
                                    opcion.value
                                );
                            }
                        }
                    }

                    return 0;
                };

            // ==========================================
            // AÑADIR ERA
            // ==========================================

            if (subcomando.name == "anadir-era") {
                const std::string grupo =
                    obtenerTexto("grupo");

                const std::string era =
                    obtenerTexto("era");

                const std::string imagen =
                    obtenerTexto("imagen");

                if (
                    grupo.empty() ||
                    era.empty() ||
                    !esUrlHttps(imagen)
                ) {
                    event.reply(
                        dpp::message(
                            "❌ Revisa el grupo, la era y la URL. "
                            "La imagen debe empezar por https://."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                const bool creado =
                    collections.añadirColeccion(
                        grupo,
                        era,
                        imagen
                    );

                if (creado) {
                    event.reply(
                        dpp::message(
                            "✅ **Colección creada**\n"
                            "Grupo: " + grupo + "\n"
                            "Era: " + era
                        ).set_flags(dpp::m_ephemeral)
                    );
                } else {
                    event.reply(
                        dpp::message(
                            "❌ No se pudo crear la colección. "
                            "Comprueba si esa era ya existe para "
                            "el grupo."
                        ).set_flags(dpp::m_ephemeral)
                    );
                }

                return;
            }

            // ==========================================
            // AÑADIR IDOL
            // ==========================================

            if (subcomando.name == "anadir-idol") {
                const int64_t id =
                    obtenerId("collection_id");

                const std::string idol =
                    obtenerTexto("idol");

                if (id <= 0 || id > INT32_MAX || idol.empty()) {
                    event.reply(
                        dpp::message(
                            "❌ Introduce un ID de colección válido "
                            "y un nombre de idol."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                const bool agregado =
                    collections.añadirIdol(
                        static_cast<int>(id),
                        idol
                    );

                event.reply(
                    dpp::message(
                        agregado
                            ? "✅ Idol añadido a la colección."
                            : "❌ No se pudo añadir. Comprueba el ID "
                              "o si ese idol ya está registrado."
                    ).set_flags(dpp::m_ephemeral)
                );

                return;
            }

            // ==========================================
            // EDITAR IMAGEN
            // ==========================================

            if (subcomando.name == "editar-imagen") {
                const int64_t id =
                    obtenerId("collection_id");

                const std::string imagen =
                    obtenerTexto("imagen");

                if (
                    id <= 0 ||
                    id > INT32_MAX ||
                    !esUrlHttps(imagen)
                ) {
                    event.reply(
                        dpp::message(
                            "❌ El ID o la URL no son válidos. "
                            "La imagen debe empezar por https://."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                const bool actualizado =
                    collections.actualizarImagen(
                        static_cast<int>(id),
                        imagen
                    );

                event.reply(
                    dpp::message(
                        actualizado
                            ? "✅ Imagen de la colección actualizada."
                            : "❌ No se pudo actualizar. "
                              "Comprueba que la colección exista."
                    ).set_flags(dpp::m_ephemeral)
                );

                return;
            }

            // ==========================================
            // VER ERAS
            // ==========================================

            if (subcomando.name == "ver-eras") {
                const std::string grupo =
                    obtenerTexto("grupo");

                if (grupo.empty()) {
                    event.reply(
                        dpp::message(
                            "❌ Introduce el nombre de un grupo."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                const std::vector<Collection> eras =
                    collections.obtenerColecciones(grupo);

                if (eras.empty()) {
                    event.reply(
                        dpp::message(
                            "No hay eras registradas para **" +
                            grupo + "**."
                        ).set_flags(dpp::m_ephemeral)
                    );
                    return;
                }

                std::string descripcion;

                for (const auto& coleccion : eras) {
                    descripcion +=
                        "• **" + coleccion.era + "** — ID: `" +
                        std::to_string(coleccion.id) + "`\n";
                }

                dpp::embed embed = dpp::embed()
                    .set_color(dpp::colors::purple)
                    .set_title("✦ Colecciones de " + grupo)
                    .set_description(descripcion);

                event.reply(
                    dpp::message()
                        .add_embed(embed)
                        .set_flags(dpp::m_ephemeral)
                );

                return;
            }

            event.reply(
                dpp::message(
                    "❌ Acción desconocida."
                ).set_flags(dpp::m_ephemeral)
            );
        }
    );
}*/