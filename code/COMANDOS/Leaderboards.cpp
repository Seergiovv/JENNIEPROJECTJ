#include "Leaderboards.h"
#include <sstream>
#include <string>
#include <vector>

#include "../embeds/UIHelpers.h"

namespace {

std::string formatearNumero(long long num) {
    std::string s = std::to_string(num);
    int n = static_cast<int>(s.length()) - 3;
    while (n > 0) {
        s.insert(n, ".");
        n -= 3;
    }
    return s;
}

std::string medallaPosicion(int pos) {
    switch (pos) {
        case 1: return "<:GOLDMEDAL:1574794600860880996>";
        case 2: return "<:SILVERMEDAL:1574794586126028822>";
        case 3: return "<:BRONZEMEDAL:1574794566589095988>";
        default: return "`#" + std::to_string(pos) + "`";
    }
}

dpp::component crearTexto(const std::string& contenido) {
    return dpp::component()
        .set_type(dpp::cot_text_display)
        .set_content(contenido);
}

dpp::component crearSeparador(bool divisor = true, dpp::separator_spacing espaciado = dpp::sep_small) {
    return dpp::component()
        .set_type(dpp::cot_separator)
        .set_divider(divisor)
        .set_spacing(espaciado);
}

dpp::component construirMenuNavegacion(const std::string& userId, const std::string& seleccionActual = "") {
    dpp::component selectMenu;
    selectMenu.set_type(dpp::cot_selectmenu)
              .set_placeholder("Selecciona una categoría")
              .set_id("lb_menu_" + userId);

    selectMenu.add_select_option(
        dpp::select_option("Inicio · Bienvenida", "home", "Volver al menú principal de Leaderboards y Rankings")
            .set_default(seleccionActual == "home")
    );
    selectMenu.add_select_option(
        dpp::select_option("Leaderboard · JCOINS", "lb_monedas", "Top 10 mundial con más monedas")
            .set_emoji("JCOIN", 1568627776485855283ULL)
            .set_default(seleccionActual == "lb_monedas")
    );
    selectMenu.add_select_option(
        dpp::select_option("Leaderboard · JRUBYS", "lb_rubies", "Top 10 mundial con más rubíes")
            .set_emoji("JRUBY", 1568627761789280296ULL)
            .set_default(seleccionActual == "lb_rubies")
    );
    selectMenu.add_select_option(
        dpp::select_option("Leaderboard · Fans (Próximamente)", "lb_fans", "Clasificación mundial de popularidad y fans")
            .set_emoji("🌟")
            .set_default(seleccionActual == "lb_fans")
    );
    selectMenu.add_select_option(
        dpp::select_option("Ranking Cartas · Global", "rk_cartas_all", "Top 10 coleccionistas con más cartas en total")
            .set_emoji("DROP", 1568627772203728967ULL)
            .set_default(seleccionActual == "rk_cartas_all")
    );
    selectMenu.add_select_option(
        dpp::select_option("Ranking Cartas · Filtrar...", "rk_filtrar", "Filtra por Grupo, Era, Idol o Índice personalizado")
            .set_default(seleccionActual == "rk_filtrar")
    );

    return dpp::component()
        .set_type(dpp::cot_action_row)
        .add_component(selectMenu);
}

dpp::message armarMensajeV2(dpp::component& contenedor, const std::string& userId, const std::string& seleccionActual) {
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(construirMenuNavegacion(userId, seleccionActual));

    dpp::message msg;
    msg.set_flags(dpp::m_using_components_v2);
    msg.add_component_v2(contenedor);
    return msg;
}

dpp::message construirVistaBienvenida(const std::string& userId) {
    dpp::component contenedor;
    contenedor.set_type(dpp::cot_container)
              .set_accent(UIHelpers::COLOR_PROJECTJ);

    contenedor.add_component_v2(crearTexto(
        "### <:TROPHIE:1574794614387515392> ***LEADERBOARDS PANEL***\n"
        "-# *Consulta quién domina el bot o filtra las colecciones más exclusivas.*"
    ));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(
        "**<:TROPHIE:1574794614387515392> LEADERBOARDS GLOBALES**\n"
        "> <:JCOIN:1568627776485855283> **Monedas:** *Los mayores magnates de la economía.*\n"
        "> <:JRUBY:1568627761789280296> **Rubíes:** *Los coleccionistas con más gemas.*\n"
        "> 🌟 **Fans:** ***Próximamente disponible.***"
    ));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(
        "**<:DROP:1568627772203728967> RANKINGS DE CARTAS**\n"
        "> <:STATS_20261123185741:1574487440331251839> **Top Global:** *Quién posee más photocards en total.*\n"
        "> **Filtros Personalizados:** *Busca por* ***Grupo***, ***Era***, ***Idol*** *o* ***Índice***."
    ));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(
        "-# 💡 *Usa el menú desplegable de abajo o escribe* `/leaderboards grupo:... era:...`"
    ));

    return armarMensajeV2(contenedor, userId, "home");
}

dpp::message construirVistaLeaderboard(
    RankingDB& rankingDB,
    TipoLeaderboard tipo,
    const std::string& userId,
    const std::string& opcionId
) {
    if (tipo == TipoLeaderboard::FANS) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(UIHelpers::COLOR_PROJECTJ);

        contenedor.add_component_v2(crearTexto(
            "### 🌟 ***LEADERBOARD GLOBAL · FANS***\n"
            "-# *Clasificación mundial de popularidad e influencia*"
        ));
        contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
        contenedor.add_component_v2(crearTexto(
            "🚧 ***Sistema en desarrollo (Próximamente)***\n"
            "*Pronto podrás ganar* **Fans** *mediante performances, comebacks y logros para competir por el Top Mundial.*"
        ));
        contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
        contenedor.add_component_v2(crearTexto(
            "-# *Selecciona otra categoría en el menú desplegable para continuar.*"
        ));

        return armarMensajeV2(contenedor, userId, opcionId);
    }

    ResultadoRanking res = rankingDB.obtenerLeaderboardGlobal(tipo, userId, 10);

    std::string cabecera = (tipo == TipoLeaderboard::MONEDAS)
        ? "### <:JCOIN:1568627776485855283> ***LEADERBOARD GLOBAL · TOP JCOINS***\n-# *Los 10 jugadores más ricos del servidor*"
        : "### <:JRUBY:1568627761789280296> ***LEADERBOARD GLOBAL · TOP JRUBYS***\n-# *Los 10 mayores coleccionistas de rubíes*";

    std::string unidad = (tipo == TipoLeaderboard::MONEDAS) ? "monedas" : "rubíes";
    uint32_t color = (tipo == TipoLeaderboard::MONEDAS) ? 0xFFC107 : 0xE91E63;

    std::ostringstream lista;
    if (res.top.empty()) {
        lista << "*Todavía no hay jugadores registrados en esta clasificación.*";
    } else {
        for (size_t i = 0; i < res.top.size(); ++i) {
            const auto& entry = res.top[i];
            if (i > 0) lista << "\n";
            if (entry.posicion <= 3) {
                lista << medallaPosicion(entry.posicion) << " <@" << entry.discordId << "> — ***"
                      << formatearNumero(entry.valor) << "*** *" << unidad << "*";
            } else {
                lista << medallaPosicion(entry.posicion) << " <@" << entry.discordId << "> — **"
                      << formatearNumero(entry.valor) << "** *" << unidad << "*";
            }
        }
    }

    std::string pieUsuario = (res.posicionUsuario > 0)
        ? "-# <:TROPHIE:1574794614387515392> *Tu posición global:* **#" + std::to_string(res.posicionUsuario) +
          "** (*" + formatearNumero(res.valorUsuario) + " " + unidad + "*)"
        : "-# <:TROPHIE:1574794614387515392> *Aún no figuras en esta clasificación.*";

    dpp::component contenedor;
    contenedor.set_type(dpp::cot_container)
              .set_accent(UIHelpers::COLOR_PROJECTJ);

    contenedor.add_component_v2(crearTexto(cabecera));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(lista.str()));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(pieUsuario));

    return armarMensajeV2(contenedor, userId, opcionId);
}

dpp::message construirVistaRankingCartas(
    RankingDB& rankingDB,
    const FiltroRankingCartas& filtros,
    const std::string& userId,
    const std::string& opcionId
) {
    ResultadoRanking res = rankingDB.obtenerRankingCartas(filtros, userId, 10);

    std::vector<std::string> etiquetas;
    if (!filtros.grupo.empty())  etiquetas.push_back("Grupo: ***" + filtros.grupo + "***");
    if (!filtros.era.empty())    etiquetas.push_back("Era: ***" + filtros.era + "***");
    if (!filtros.idol.empty())   etiquetas.push_back("Idol: ***" + filtros.idol + "***");
    if (!filtros.indice.empty()) etiquetas.push_back("Índice: ***#" + filtros.indice + "***");

    std::ostringstream cabecera;
    cabecera << "### <:DROP:1568627772203728967> ***RANKING DE COLECCIONISTAS · CARTAS***\n";
    if (!etiquetas.empty()) {
        cabecera << "-# *Filtros activos:* ";
        for (size_t i = 0; i < etiquetas.size(); ++i) {
            if (i > 0) cabecera << " · ";
            cabecera << etiquetas[i];
        }
    } else {
        cabecera << "-# *Mostrando el total de colecciones sin filtros*";
    }

    std::ostringstream lista;
    if (res.top.empty()) {
        lista << "*Ningún jugador tiene cartas que coincidan con estos filtros.*";
    } else {
        for (size_t i = 0; i < res.top.size(); ++i) {
            const auto& entry = res.top[i];
            const std::string palabraCarta = (entry.valor == 1 ? "carta" : "cartas");
            if (i > 0) lista << "\n";
            if (entry.posicion <= 3) {
                lista << medallaPosicion(entry.posicion) << " <@" << entry.discordId << "> — ***"
                      << formatearNumero(entry.valor) << "*** *" << palabraCarta << "*";
            } else {
                lista << medallaPosicion(entry.posicion) << " <@" << entry.discordId << "> — **"
                      << formatearNumero(entry.valor) << "** *" << palabraCarta << "*";
            }
        }
    }

    std::string pieUsuario = (res.posicionUsuario > 0)
        ? "-# <:TROPHIE:1574794614387515392> *Tu posición en este ranking:* **#" + std::to_string(res.posicionUsuario) +
          "** (*" + formatearNumero(res.valorUsuario) + " cartas*)"
        : "-# <:TROPHIE:1574794614387515392> *Aún no tienes cartas que coincidan con este filtro.*";

    dpp::component contenedor;
    contenedor.set_type(dpp::cot_container)
              .set_accent(UIHelpers::COLOR_PROJECTJ);

    contenedor.add_component_v2(crearTexto(cabecera.str()));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(lista.str()));
    contenedor.add_component_v2(crearSeparador(true, dpp::sep_small));
    contenedor.add_component_v2(crearTexto(pieUsuario));

    return armarMensajeV2(contenedor, userId, opcionId);
}

} // namespace

dpp::slashcommand Leaderboards::getSlashCommand() {
    dpp::slashcommand cmd("leaderboards", "Abre el centro de Leaderboards globales y Rankings de cartas", 0);

    cmd.add_option(dpp::command_option(dpp::co_string, "grupo", "Filtrar directamente por grupo (ej. BLACKPINK, AESPA)", false));
    cmd.add_option(dpp::command_option(dpp::co_string, "era", "Filtrar directamente por era (ej. THE ALBUM, LEMONADE)", false));
    cmd.add_option(dpp::command_option(dpp::co_string, "idol", "Filtrar directamente por idol (ej. Jennie, Karina)", false));
    cmd.add_option(dpp::command_option(dpp::co_string, "indice", "Filtrar directamente por índice de copia (ej. 1)", false));

    return cmd;
}

void Leaderboards::execute(const dpp::slashcommand_t& event, RankingDB& rankingDB) {
    const std::string userId = std::to_string(event.command.get_issuing_user().id);

    FiltroRankingCartas filtros;
    auto pGrupo  = event.get_parameter("grupo");
    auto pEra    = event.get_parameter("era");
    auto pIdol   = event.get_parameter("idol");
    auto pIndice = event.get_parameter("indice");

    if (std::holds_alternative<std::string>(pGrupo))  filtros.grupo  = std::get<std::string>(pGrupo);
    if (std::holds_alternative<std::string>(pEra))    filtros.era    = std::get<std::string>(pEra);
    if (std::holds_alternative<std::string>(pIdol))   filtros.idol   = std::get<std::string>(pIdol);
    if (std::holds_alternative<std::string>(pIndice)) filtros.indice = std::get<std::string>(pIndice);

    const bool tieneFiltros = !filtros.grupo.empty() || !filtros.era.empty() ||
                              !filtros.idol.empty()  || !filtros.indice.empty();

    if (tieneFiltros) {
        event.reply(construirVistaRankingCartas(rankingDB, filtros, userId, "rk_filtrar"));
    } else {
        event.reply(construirVistaBienvenida(userId));
    }
}

void Leaderboards::handleSelectMenu(const dpp::select_click_t& event, RankingDB& rankingDB) {
    const std::string autorId = event.custom_id.substr(std::string("lb_menu_").length());
    const std::string clickerId = std::to_string(event.command.get_issuing_user().id);

    if (autorId != clickerId) {
        event.reply(dpp::message("❌ Este menú pertenece a otro usuario. Usa `/leaderboards` para abrir el tuyo.")
                        .set_flags(dpp::m_ephemeral));
        return;
    }

    if (event.values.empty()) return;
    const std::string seleccion = event.values[0];

    if (seleccion == "rk_filtrar") {
        dpp::interaction_modal_response modal("lb_modal_" + clickerId, "🔍 Filtrar Ranking de Cartas");

        modal.add_component(
            dpp::component()
                .set_label("Grupo (opcional)")
                .set_id("filtro_grupo")
                .set_type(dpp::cot_text)
                .set_placeholder("Ej: BLACKPINK, AESPA, ATEEZ...")
                .set_required(false)
                .set_text_style(dpp::text_short)
        );
        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Era (opcional)")
                .set_id("filtro_era")
                .set_type(dpp::cot_text)
                .set_placeholder("Ej: THE ALBUM, LEMONADE, RUBY...")
                .set_required(false)
                .set_text_style(dpp::text_short)
        );
        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Idol (opcional)")
                .set_id("filtro_idol")
                .set_type(dpp::cot_text)
                .set_placeholder("Ej: Jennie, Karina, Lisa...")
                .set_required(false)
                .set_text_style(dpp::text_short)
        );
        modal.add_row();
        modal.add_component(
            dpp::component()
                .set_label("Índice / Número de copia (opcional)")
                .set_id("filtro_indice")
                .set_type(dpp::cot_text)
                .set_placeholder("Ej: 1, 7, 150...")
                .set_required(false)
                .set_text_style(dpp::text_short)
        );

        event.dialog(modal);
        return;
    }

    if (seleccion == "home") {
        event.reply(dpp::ir_update_message, construirVistaBienvenida(clickerId));
    } else if (seleccion == "lb_monedas") {
        event.reply(dpp::ir_update_message, construirVistaLeaderboard(rankingDB, TipoLeaderboard::MONEDAS, clickerId, seleccion));
    } else if (seleccion == "lb_rubies") {
        event.reply(dpp::ir_update_message, construirVistaLeaderboard(rankingDB, TipoLeaderboard::RUBIES, clickerId, seleccion));
    } else if (seleccion == "lb_fans") {
        event.reply(dpp::ir_update_message, construirVistaLeaderboard(rankingDB, TipoLeaderboard::FANS, clickerId, seleccion));
    } else if (seleccion == "rk_cartas_all") {
        FiltroRankingCartas vacio;
        event.reply(dpp::ir_update_message, construirVistaRankingCartas(rankingDB, vacio, clickerId, seleccion));
    }
}

void Leaderboards::handleModalSubmit(const dpp::form_submit_t& event, RankingDB& rankingDB) {
    const std::string clickerId = std::to_string(event.command.get_issuing_user().id);

    FiltroRankingCartas filtros;
    for (const auto& row : event.components) {
        for (const auto& comp : row.components) {
            if (!std::holds_alternative<std::string>(comp.value)) continue;
            const std::string val = std::get<std::string>(comp.value);
            if (comp.custom_id == "filtro_grupo")  filtros.grupo  = val;
            if (comp.custom_id == "filtro_era")    filtros.era    = val;
            if (comp.custom_id == "filtro_idol")   filtros.idol   = val;
            if (comp.custom_id == "filtro_indice") filtros.indice = val;
        }
    }

    event.reply(dpp::ir_update_message, construirVistaRankingCartas(rankingDB, filtros, clickerId, "rk_filtrar"));
}