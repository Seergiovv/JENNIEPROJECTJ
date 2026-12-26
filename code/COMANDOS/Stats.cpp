#include "Stats.h"
#include "../embeds/UIHelpers.h"

#include <ctime>
#include <sstream>
#include <string>
#include <vector>

namespace {

    constexpr uint32_t COLOR_STATS = UIHelpers::COLOR_PROJECTJ;

    // ⚠️ Pega aquí la URL de la imagen/banner que diseñes para el Centro de Stats
    const std::string BANNER_STATS_URL = "";

    // Convierte timestamp Unix a texto relativo de Discord (<t:ts:R> y <t:ts:D>)
    std::string formatearAntiguedad(long long timestamp) {
        if (timestamp <= 0) return "_Desconocido_";
        return "<t:" + std::to_string(timestamp) + ":D> (<t:" + std::to_string(timestamp) + ":R>)";
    }

    std::string formatearRanking(const std::vector<RankingItem>& items, const std::string& textoVacio) {
        if (items.empty()) return "> _" + textoVacio + "_";

        std::stringstream ss;
        for (size_t i = 0; i < items.size(); ++i) {
            std::string medalla = (i == 0) ? "<:GOLDMEDAL:1574794600860880996>" : (i == 1) ? "<:SILVERMEDAL:1574794586126028822>" : (i == 2) ? "<:BRONZEMEDAL:1574794566589095988>" : "•";
            ss << "> " << medalla << " **" << items[i].nombre << "** — `" << items[i].cantidad << "` cartas";
            if (i + 1 < items.size()) ss << "\n";
        }
        return ss.str();
    }

    // Construye el Select Menu V2 persistente con el ID del usuario consultado
    dpp::component crearMenuStats(dpp::snowflake targetUserId, const std::string& vistaActual) {
        dpp::component selectMenu;
        selectMenu.set_type(dpp::cot_selectmenu)
                  .set_id("stats_menu_" + std::to_string(targetUserId))
                  .set_placeholder("Selecciona una categoría de estadísticas...");

        dpp::select_option optHub("Inicio · Stats Center", "hub", "Volver a la portada del Centro de Estadísticas");
        optHub.set_emoji("STATS_20261123185741", 1574487440331251839ULL);
        if (vistaActual == "hub") optHub.set_default(true);

        dpp::select_option optPlayer("Estadísticas de Jugador", "player", "Logros, tiempo, cartas, Unique, Secret, trades y fans");
        optPlayer.set_emoji("👤");
        if (vistaActual == "player") optPlayer.set_default(true);

        dpp::select_option optCards("Estadísticas de Cartas", "cards", "Tus grupos, solistas, eras e idols más coleccionados");
        optCards.set_emoji("DROP", 1568627772203728967ULL);
        if (vistaActual == "cards") optCards.set_default(true);

        selectMenu.add_select_option(optHub);
        selectMenu.add_select_option(optPlayer);
        selectMenu.add_select_option(optCards);

        dpp::component actionRow;
        actionRow.set_type(dpp::cot_action_row);
        actionRow.add_component(selectMenu);

        return actionRow;
    }

    // Añade la imagen/banner V2 si está configurada
    void agregarBannerSiExiste(dpp::component& contenedor) {
        if (BANNER_STATS_URL.empty()) return;

        dpp::component item;
        item.set_type(dpp::cot_thumbnail)
            .set_url(BANNER_STATS_URL);

        dpp::component gallery;
        gallery.set_type(dpp::cot_media_gallery)
               .add_media_gallery_item(item);

        contenedor.add_component_v2(gallery);
    }

    // VISTA 1: HUB DE BIENVENIDA
    dpp::message crearVistaHub(dpp::snowflake targetUserId) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_STATS);

        agregarBannerSiExiste(contenedor);

        contenedor.add_component_v2(UIHelpers::crearTexto("## <:STATS_20261123185741:1574487440331251839> STATS CENTER · <@" + std::to_string(targetUserId) + ">"));
        contenedor.add_component_v2(UIHelpers::crearTexto(
            "¡Bienvenido al **Centro de Estadísticas**! Aquí puedes consultar todo tu progreso como mánager, "
            "tus registros exclusivos y el desglose completo de tu colección.\n\n"
            "-# Selecciona una categoría en el menú desplegable inferior para explorar tus datos."
        ));

        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuStats(targetUserId, "hub"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // VISTA 2: ESTADÍSTICAS DE JUGADOR
dpp::message crearVistaJugador(
        dpp::snowflake targetUserId,
        JugadorDB& jugadores,
        InventarioDB& inventario
    ) {
        const std::string userIdStr = std::to_string(targetUserId);
        StatsJugador sJugador = jugadores.obtenerStatsJugador(userIdStr);
        StatsCartasJugador sCartas = inventario.obtenerStatsCartas(userIdStr, 1);

        const int dinero = jugadores.obtenerDinero(userIdStr);
        const int rubies = jugadores.obtenerRubies(userIdStr);
        const int miniBoxes = jugadores.obtenerMiniBoxes(userIdStr);
        const int specialBoxes = jugadores.obtenerSpecialBoxes(userIdStr);
        const int empoweredBoxes = jugadores.obtenerEmpoweredBoxes(userIdStr);

        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_STATS);

        contenedor.add_component_v2(UIHelpers::crearTexto("## 👤 PLAYER STATS · <@" + userIdStr + ">"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::stringstream infoGeneral;
        infoGeneral << "> 📅 **En el bot desde:** " << formatearAntiguedad(sJugador.fechaCreacion) << "\n"
                    << "> <:TROPHIE:1574794614387515392> **Logros desbloqueados:** `" << sJugador.logrosDesbloqueados << "`\n"
                    << "> 🤝 **Trades realizados:** `" << sJugador.tradesRealizados << "`\n"
                    << "> 🌟 **Fans (EXP):** `" << sJugador.fans << "` *(Próximamente)*\n"
                    << "> <:STATS_20261123185741:1574487440331251839> **Leaderboard Global:** `"
                    << (sJugador.fans > 0 ? "#" + std::to_string(sJugador.rankingGlobal) : "Sin clasificar aún")
                    << "` *(Próximamente)*";

        contenedor.add_component_v2(UIHelpers::crearTexto(infoGeneral.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        std::stringstream infoBalance;
        infoBalance << "**Balance**\n"
                    << "> <:JCOIN:1568627776485855283> **Jcoins:** `" << dinero << "`\n"
                    << "> <:JRUBY:1568627761789280296> **JRUBYS:** `" << rubies << "`\n"
                    << "> <:DROP:1568627772203728967> **Cartas:** `" << sCartas.totalCartas << "`";

        contenedor.add_component_v2(UIHelpers::crearTexto(infoBalance.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        std::stringstream infoBoxes;
        infoBoxes << "**Boxes**\n"
                  << "> <:MINIBOX:1568627773688520894> **Mini Boxes:** `" << miniBoxes << "`\n"
                  << "> <:SPECIALBOX:1568627775093477456> **Special Boxes:** `" << specialBoxes << "`\n"
                  << "> <:EMPOWEREDBOX:1574487182553645140> **Empowered Boxes:** `" << empoweredBoxes << "`";

        contenedor.add_component_v2(UIHelpers::crearTexto(infoBoxes.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        std::stringstream infoColeccion;
        infoColeccion << "**Resumen de Colección**\n"
                      << "> <:DROP:1568627772203728967> **Cartas coleccionadas:** `" << sCartas.totalCartas << "`\n"
                      << "> 💎 **Cartas UNIQUE:** `" << sCartas.totalUnique << "`\n"
                      << "> 🕵️ **Cartas SECRET:** `" << sCartas.totalSecret << "`";

        contenedor.add_component_v2(UIHelpers::crearTexto(infoColeccion.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuStats(targetUserId, "player"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // VISTA 3: ESTADÍSTICAS DE CARTAS Y COLECCIÓN
    dpp::message crearVistaCartas(
        dpp::snowflake targetUserId,
        InventarioDB& inventario
    ) {
        StatsCartasJugador sCartas = inventario.obtenerStatsCartas(std::to_string(targetUserId), 3);

        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_STATS);

        contenedor.add_component_v2(UIHelpers::crearTexto("## <:DROP:1568627772203728967> CARD STATS · <@" + std::to_string(targetUserId) + ">"));
        contenedor.add_component_v2(UIHelpers::crearTexto("-# Desglose de tus artistas, grupos y eras más coleccionados (Total: `" + std::to_string(sCartas.totalCartas) + "`)"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::stringstream bloqueRankings;
        bloqueRankings << "> **Grupos más coleccionados**\n"
                       << formatearRanking(sCartas.topGrupos, "Aún no tienes cartas de grupos.") << "\n\n"
                       << "> **Solistas más coleccionados**\n"
                       << formatearRanking(sCartas.topSolistas, "Aún no tienes cartas de solistas.") << "\n\n"
                       << "> **Eras más coleccionadas**\n"
                       << formatearRanking(sCartas.topEras, "Aún no tienes eras registradas.") << "\n\n"
                       << "> **Idols más coleccionados (Global)**\n"
                       << formatearRanking(sCartas.topIdols, "Aún no tienes cartas de idols.");

        contenedor.add_component_v2(UIHelpers::crearTexto(bloqueRankings.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuStats(targetUserId, "cards"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

} // namespace

dpp::slashcommand Stats::registrarComando(dpp::snowflake botId) {
    dpp::slashcommand cmd("stats", "Abre el Centro de Estadísticas de jugador y colección", botId);
    cmd.add_option(
        dpp::command_option(dpp::co_user, "usuario", "Usuario cuyas estadísticas deseas consultar", false)
    );
    return cmd;
}

void Stats::execute(
    const dpp::slashcommand_t& event,
    JugadorDB& jugadores,
    InventarioDB& inventario
) {
    dpp::snowflake targetUserId = event.command.usr.id;
    if (event.get_parameter("usuario").index() != 0) {
        targetUserId = std::get<dpp::snowflake>(event.get_parameter("usuario"));
    }

    if (!jugadores.existeJugador(std::to_string(targetUserId))) {
        event.reply(
            UIHelpers::crearMensajeError(
                "STATS CENTER",
                "Este usuario aún no ha empezado su coleccion. Usa `/start` primero."
            )
        );
        return;
    }

    event.reply(crearVistaHub(targetUserId));
}

void Stats::handleSelectMenu(
    const dpp::select_click_t& event,
    JugadorDB& jugadores,
    InventarioDB& inventario
) {
    if (event.custom_id.rfind("stats_menu_", 0) != 0) return;

    std::string idStr = event.custom_id.substr(11);
    dpp::snowflake targetUserId(idStr);

    if (event.values.empty()) return;
    const std::string& opcion = event.values[0];

    if (opcion == "player") {
        event.reply(dpp::ir_update_message, crearVistaJugador(targetUserId, jugadores, inventario));
    } else if (opcion == "cards") {
        event.reply(dpp::ir_update_message, crearVistaCartas(targetUserId, inventario));
    } else {
        event.reply(dpp::ir_update_message, crearVistaHub(targetUserId));
    }
}