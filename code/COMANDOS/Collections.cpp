#include "Collections.h"
#include "../embeds/UIHelpers.h"
#include "../embeds/ProgressBar.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace {

    constexpr int ERAS_POR_PAGINA = 3;

    std::vector<std::string> dividirCustomId(const std::string& customId) {
        std::vector<std::string> partes;
        std::stringstream ss(customId);
        std::string item;
        while (std::getline(ss, item, ':')) {
            partes.push_back(item);
        }
        return partes;
    }

    std::string normalizarTexto(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    }

    std::string generarBarraProgreso(int conseguidos, int total) {
        if (total <= 0) return "`[□□□□□□□□□□] 0%`";
        if (conseguidos >= total) return "`[■■■■■■■■■■] 100%`";

        const int bloques = 10;
        int llenos = static_cast<int>(std::floor((static_cast<double>(conseguidos) / total) * bloques));
        llenos = std::clamp(llenos, 0, bloques);

        std::string barra = "`[";
        for (int i = 0; i < bloques; ++i) {
            barra += (i < llenos) ? "■" : "□";
        }
        int porcentaje = static_cast<int>((static_cast<double>(conseguidos) / total) * 100);
        barra += "] " + std::to_string(porcentaje) + "%`";
        return barra;
    }

    dpp::component crearGaleriaImagen(const std::string& url) {
        dpp::component galeria;
        galeria.set_type(dpp::cot_media_gallery);
        galeria.add_media_gallery_item(
            dpp::component()
                .set_type(dpp::cot_thumbnail)
                .set_thumbnail(url)
        );
        return galeria;
    }

    // 1. PORTADA BETA
    dpp::message construirPortada(
        const std::string& userId,
        const std::string& username,
        CollectionsDB& collections
    ) {
        ResumenColeccionesUsuario resumen = collections.obtenerResumenUsuario(userId);

        dpp::component contenedor = UIHelpers::crearContenedorBase();

        contenedor.add_component_v2(
            UIHelpers::crearTexto("🏆 ***COLLECTIONS*** `BETA`")
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "Coleccionista: **" + username + "**\n"
                "-# Archivo fotográfico global de JENNIE · Versión experimental."
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "**📊 Tu Progreso Global**\n"
                "> **Eras completadas:** `" + std::to_string(resumen.erasCompletadas) + "/" + std::to_string(resumen.totalEras) + "`\n"
                "> **Photocards únicas:** `" + std::to_string(resumen.idolsConseguidos) + "/" + std::to_string(resumen.totalIdols) + "`\n"
                "> **Avance total:** " + generarBarraProgreso(resumen.idolsConseguidos, resumen.totalIdols)
            )
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "🌟 **Grupos**\n"
                "-# JENNIE ✦ Elige una categoría para explorar"
            )
        );

        dpp::component menuInicio;
        menuInicio.set_type(dpp::cot_selectmenu)
                  .set_id("col:home_menu:" + userId)
                  .set_placeholder("Selecciona una categoría...")
                  .set_min_values(1)
                  .set_max_values(1);

        menuInicio.add_select_option(
            dpp::select_option("Grupos", "grupo", "Explorar colecciones de grupos")
                .set_emoji("🌟")
        );

        dpp::component filaMenu;
        filaMenu.set_type(dpp::cot_action_row)
                .add_component(menuInicio);

        contenedor.add_component_v2(filaMenu);

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // 2. MENÚ DE SELECCIÓN DE ARTISTA / GRUPO / EVENTO
    dpp::message construirSelectorCategoria(
        const std::string& userId,
        const std::string& tipo,
        CollectionsDB& collections
    ) {
        std::string titulo = "🌟 ***COLLECTIONS · GRUPOS*** `BETA`";
        if (tipo == "solista") titulo = "🎤 ***COLLECTIONS · SOLISTAS*** `BETA`";
        else if (tipo == "evento") titulo = "🎪 ***COLLECTIONS · EVENTOS*** `BETA`";

        std::vector<std::string> entidades = collections.obtenerEntidadesPorTipo(tipo);

        dpp::component contenedor = UIHelpers::crearContenedorBase();
        contenedor.add_component_v2(UIHelpers::crearTexto(titulo));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        if (entidades.empty()) {
            contenedor.add_component_v2(
                UIHelpers::crearTexto("_Todavía no hay colecciones configuradas en esta categoría._")
            );
        } else {
            contenedor.add_component_v2(
                UIHelpers::crearTexto("Selecciona una opción del menú inferior para ver sus eras y tu progreso:")
            );

            dpp::component menu;
            menu.set_type(dpp::cot_selectmenu)
                .set_id("col:sel:" + userId + ":" + tipo)
                .set_placeholder("Elige un grupo, solista o evento...")
                .set_min_values(1)
                .set_max_values(1);

            std::size_t maxItems = std::min<std::size_t>(entidades.size(), 25);
            for (std::size_t i = 0; i < maxItems; ++i) {
                menu.add_select_option(
                    dpp::select_option(entidades[i], entidades[i], "Explorar eras de " + entidades[i])
                );
            }

            dpp::component filaMenu;
            filaMenu.set_type(dpp::cot_action_row)
                    .add_component(menu);
            contenedor.add_component_v2(filaMenu);
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());
        contenedor.add_component_v2(UIHelpers::crearTexto("-# JENNIE ✦ Collections Beta"));

        dpp::component filaVolver;
        filaVolver.set_type(dpp::cot_action_row)
                  .add_component(
                      dpp::component()
                          .set_type(dpp::cot_button)
                          .set_style(dpp::cos_secondary)
                          .set_label("◀ Volver")
                          .set_id("col:home:" + userId)
                  );
        contenedor.add_component_v2(filaVolver);

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // 3. VISTA DE ERAS DE UNA ENTIDAD
    dpp::message construirVistaEntidad(
        const std::string& userId,
        const std::string& tipo,
        const std::string& entidad,
        int paginaSolicitada,
        CollectionsDB& collections
    ) {
        std::vector<EraProgreso> eras = collections.obtenerProgresoEntidad(userId, entidad);

        const int totalEras = static_cast<int>(eras.size());
        const int totalPaginas = std::max(1, (totalEras + ERAS_POR_PAGINA - 1) / ERAS_POR_PAGINA);
        const int paginaActual = std::clamp(paginaSolicitada, 0, totalPaginas - 1);

        const int inicio = paginaActual * ERAS_POR_PAGINA;
        const int fin = std::min(inicio + ERAS_POR_PAGINA, totalEras);

        dpp::component contenedor = UIHelpers::crearContenedorBase();
        contenedor.add_component_v2(UIHelpers::crearTexto("💿 ***" + entidad + "*** `BETA`"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        if (eras.empty()) {
            contenedor.add_component_v2(
                UIHelpers::crearTexto("_No hay eras registradas para **" + entidad + "**._")
            );
        } else {
            for (int i = inicio; i < fin; ++i) {
                const EraProgreso& era = eras[i];

                std::string listaIdols;
                for (size_t j = 0; j < era.idols.size(); ++j) {
                    if (era.idols[j].obtenido) {
                        listaIdols += "**" + era.idols[j].nombre + "**";
                    } else {
                        listaIdols += era.idols[j].nombre;
                    }
                    if (j + 1 < era.idols.size()) listaIdols += " · ";
                }

                std::string estado = era.completada()
                    ? "<:TICK_20261123185752:1574487321452216451> **[Completada]**"
                    : "`" + std::to_string(era.conseguidos()) + "/" + std::to_string(era.totalIdols()) + "`";

                std::string bloque =
                    "**• " + era.era + "** — " + estado + "\n" +
                    (listaIdols.empty() ? "_Sin integrantes asignados_" : listaIdols) + "\n" +
                    "> _Progreso:_ " + generarBarraProgreso(era.conseguidos(), era.totalIdols());

                contenedor.add_component_v2(UIHelpers::crearTexto(bloque));

                // Barra gráfica de progreso de la era (justo encima de la foto grupal)
                contenedor.add_component_v2(
                    ProgressBar::crearGaleriaCollection(era.conseguidos(), era.totalIdols())
                );

                // Si la era está completada al 100%, mostrar su Special Photo
                std::string urlLimpia = UIHelpers::sanitizarUrlImagen(era.specialImage);
                if (era.completada() && !urlLimpia.empty()) {
                    contenedor.add_component_v2(crearGaleriaImagen(urlLimpia));
                }

                if (i < fin - 1) {
                    contenedor.add_component_v2(UIHelpers::crearSeparador());
                }
            }
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());
        contenedor.add_component_v2(
            UIHelpers::crearTexto(
                "-# JENNIE ✦ Página " + std::to_string(paginaActual + 1) + " de " + std::to_string(totalPaginas)
            )
        );

        dpp::component filaNav;
        filaNav.set_type(dpp::cot_action_row);

        filaNav.add_component(
            dpp::component()
                .set_type(dpp::cot_button)
                .set_style(dpp::cos_secondary)
                .set_label("◀ Volver")
                .set_id("col:cat:" + userId + ":" + tipo)
        );

        if (totalPaginas > 1) {
            filaNav.add_component(
                dpp::component()
                    .set_type(dpp::cot_button)
                    .set_style(dpp::cos_secondary)
                    .set_label("◀ Anterior")
                    .set_id("col:page:" + userId + ":" + tipo + ":" + entidad + ":" + std::to_string(paginaActual - 1))
                    .set_disabled(paginaActual <= 0)
            );
            filaNav.add_component(
                dpp::component()
                    .set_type(dpp::cot_button)
                    .set_style(dpp::cos_secondary)
                    .set_label("Siguiente ▶")
                    .set_id("col:page:" + userId + ":" + tipo + ":" + entidad + ":" + std::to_string(paginaActual + 1))
                    .set_disabled(paginaActual >= totalPaginas - 1)
            );
        }

        contenedor.add_component_v2(filaNav);

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // 4. GALERÍA DE ERAS COMPLETADAS
    dpp::message construirVistaCompletadas(
        const std::string& userId,
        CollectionsDB& collections,
        int collectionIdSeleccionada = -1
    ) {
        std::vector<EraProgreso> completadas = collections.obtenerErasCompletadas(userId);

        dpp::component contenedor = UIHelpers::crearContenedorBase();
        contenedor.add_component_v2(UIHelpers::crearTexto("🏆 ***COLECCIONES COMPLETADAS*** `BETA`"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        if (completadas.empty()) {
            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "_Aún no has completado ninguna era al 100%._\n"
                    "-# Reúne todas las photocards de una era para desbloquear su Special Photo."
                )
            );
        } else {
            const EraProgreso* activa = &completadas[0];
            if (collectionIdSeleccionada != -1) {
                for (const auto& c : completadas) {
                    if (c.collectionId == collectionIdSeleccionada) {
                        activa = &c;
                        break;
                    }
                }
            }

            std::string listaIdols;
            for (size_t j = 0; j < activa->idols.size(); ++j) {
                listaIdols += "**" + activa->idols[j].nombre + "**";
                if (j + 1 < activa->idols.size()) listaIdols += " · ";
            }

            contenedor.add_component_v2(
                UIHelpers::crearTexto(
                    "**" + activa->grupo + " — " + activa->era + "** <:TICK_20261123185752:1574487321452216451>\n" +
                    listaIdols + "\n" +
                    "> _Progreso:_ `[■■■■■■■■■■] 100%`"
                )
            );

            std::string urlLimpia = UIHelpers::sanitizarUrlImagen(activa->specialImage);
            if (!urlLimpia.empty()) {
                contenedor.add_component_v2(crearGaleriaImagen(urlLimpia));
            } else {
                contenedor.add_component_v2(
                    UIHelpers::crearTexto("-# _Esta era aún no tiene Special Photo configurada._")
                );
            }

            dpp::component menu;
            menu.set_type(dpp::cot_selectmenu)
                .set_id("col:sel_comp:" + userId)
                .set_placeholder("Elegir otra era completada...")
                .set_min_values(1)
                .set_max_values(1);

            std::size_t maxItems = std::min<std::size_t>(completadas.size(), 25);
            for (std::size_t i = 0; i < maxItems; ++i) {
                std::string etiqueta = completadas[i].grupo + " — " + completadas[i].era;
                menu.add_select_option(
                    dpp::select_option(etiqueta, std::to_string(completadas[i].collectionId), "Ver Special Photo")
                        .set_default(completadas[i].collectionId == activa->collectionId)
                );
            }

            dpp::component filaMenu;
            filaMenu.set_type(dpp::cot_action_row)
                    .add_component(menu);
            contenedor.add_component_v2(filaMenu);
        }

        contenedor.add_component_v2(UIHelpers::crearSeparador());
        contenedor.add_component_v2(
            UIHelpers::crearTexto("-# JENNIE ✦ Total completadas: `" + std::to_string(completadas.size()) + "`")
        );

        dpp::component filaVolver;
        filaVolver.set_type(dpp::cot_action_row)
                  .add_component(
                      dpp::component()
                          .set_type(dpp::cot_button)
                          .set_style(dpp::cos_secondary)
                          .set_label("◀ Volver")
                          .set_id("col:home:" + userId)
                  );
        contenedor.add_component_v2(filaVolver);

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

} // namespace

dpp::slashcommand Collections::registrarComando(dpp::snowflake clientId) {
    dpp::slashcommand cmd("collections", "[BETA] Explora el archivo fotográfico global y tus colecciones", clientId);
    cmd.add_option(
        dpp::command_option(dpp::co_string, "buscar", "Buscar directamente un grupo o solista (ej. BLACKPINK, Jennie)", false)
    );
    return cmd;
}

void Collections::execute(
    const dpp::slashcommand_t& event,
    CollectionsDB& collections,
    InventarioDB& /*inventario*/
) {
    const dpp::user& usuario = event.command.get_issuing_user();
    const std::string userId = usuario.id.str();

    auto pBuscar = event.get_parameter("buscar");
    if (std::holds_alternative<std::string>(pBuscar)) {
        std::string busqueda = std::get<std::string>(pBuscar);
        if (!busqueda.empty()) {
            const std::string busqNorm = normalizarTexto(busqueda);
            for (const std::string& tipo : { "grupo", "solista", "evento" }) {
                for (const std::string& nombre : collections.obtenerEntidadesPorTipo(tipo)) {
                    if (normalizarTexto(nombre) == busqNorm) {
                        event.reply(construirVistaEntidad(userId, tipo, nombre, 0, collections));
                        return;
                    }
                }
            }
            event.reply(
                UIHelpers::crearMensajeError("COLLECTIONS BETA", "❌ No se encontró ninguna colección llamada **" + busqueda + "**.")
            );
            return;
        }
    }

    event.reply(construirPortada(userId, usuario.username, collections));
}

bool Collections::handleButton(
    const dpp::button_click_t& event,
    CollectionsDB& collections,
    InventarioDB& /*inventario*/
) {
    if (event.custom_id.rfind("col:", 0) != 0) return false;

    const auto partes = dividirCustomId(event.custom_id);
    if (partes.size() < 3) return true;

    const std::string& accion  = partes[1];
    const std::string& duenoId = partes[2];
    const dpp::user& clicker   = event.command.get_issuing_user();

    if (clicker.id.str() != duenoId) {
        event.reply(
            dpp::message("❌ Este panel de colecciones pertenece a otro usuario. Usa `/collections` para abrir el tuyo.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    if (accion == "home") {
        event.reply(dpp::ir_update_message, construirPortada(duenoId, clicker.username, collections));
    } else if (accion == "cat" && partes.size() >= 4) {
        event.reply(dpp::ir_update_message, construirSelectorCategoria(duenoId, partes[3], collections));
    } else if (accion == "comp") {
        event.reply(dpp::ir_update_message, construirVistaCompletadas(duenoId, collections));
    } else if (accion == "page" && partes.size() >= 6) {
        const std::string& tipo = partes[3];
        const std::string& entidad = partes[4];
        int pagina = std::stoi(partes[5]);
        event.reply(dpp::ir_update_message, construirVistaEntidad(duenoId, tipo, entidad, pagina, collections));
    }

    return true;
}

bool Collections::handleSelectMenu(
    const dpp::select_click_t& event,
    CollectionsDB& collections,
    InventarioDB& /*inventario*/
) {
    if (event.custom_id.rfind("col:", 0) != 0) return false;

    const auto partes = dividirCustomId(event.custom_id);
    if (partes.size() < 3) return true;

    const std::string& accion  = partes[1];
    const std::string& duenoId = partes[2];
    const dpp::user& clicker   = event.command.get_issuing_user();

    if (clicker.id.str() != duenoId) {
        event.reply(
            dpp::message("❌ Este menú pertenece a otro usuario. Usa `/collections` para abrir el tuyo.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    if (event.values.empty()) return true;

    if (accion == "home_menu") {
        const std::string& seleccion = event.values[0];
        if (seleccion == "comp") {
            event.reply(dpp::ir_update_message, construirVistaCompletadas(duenoId, collections));
        } else {
            event.reply(dpp::ir_update_message, construirSelectorCategoria(duenoId, seleccion, collections));
        }
    } else if (accion == "sel" && partes.size() >= 4) {
        event.reply(dpp::ir_update_message, construirVistaEntidad(duenoId, partes[3], event.values[0], 0, collections));
    } else if (accion == "sel_comp") {
        int colId = std::stoi(event.values[0]);
        event.reply(dpp::ir_update_message, construirVistaCompletadas(duenoId, collections, colId));
    }

    return true;
}