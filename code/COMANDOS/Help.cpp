//
// Created by sergi on 14/11/2026.
//

#include "Help.h"
#include "../embeds/UIHelpers.h"

#include <sstream>
#include <string>

namespace {

    constexpr uint32_t COLOR_HELP = 0xBF0F2F;

    // ⚠️ Pega aquí la URL de la imagen/banner que diseñes para el Help Center
    const std::string BANNER_HELP_URL = "";

    void agregarBannerSiExiste(dpp::component& contenedor) {
        if (BANNER_HELP_URL.empty()) return;

        dpp::component item;
        item.set_type(dpp::cot_thumbnail)
            .set_url(BANNER_HELP_URL);

        dpp::component gallery;
        gallery.set_type(dpp::cot_media_gallery)
               .add_media_gallery_item(item);

        contenedor.add_component_v2(gallery);
    }

    // Construye el Select Menu V2 persistente vinculado al usuario que ejecutó /help
    dpp::component crearMenuHelp(dpp::snowflake userId, const std::string& vistaActual) {
        dpp::component selectMenu;
        selectMenu.set_type(dpp::cot_selectmenu)
                  .set_id("help_menu_" + std::to_string(userId))
                  .set_placeholder("Selecciona un apartado de ayuda...");

        dpp::select_option optHub("Inicio · Help Center", "hub", "Volver a la portada del Centro de Ayuda");
        optHub.set_emoji("🏠");
        if (vistaActual == "hub") optHub.set_default(true);

        dpp::select_option optGaming("Gaming · Guía de Inicio", "gaming", "Cómo empezar, progresar y conseguir cartas");
        optGaming.set_emoji("🎮");
        if (vistaActual == "gaming") optGaming.set_default(true);

        dpp::select_option optCommands("Commands · Lista de Comandos", "commands", "Todos los comandos, cooldowns y recompensas");
        optCommands.set_emoji("📜");
        if (vistaActual == "commands") optCommands.set_default(true);

        selectMenu.add_select_option(optHub);
        selectMenu.add_select_option(optGaming);
        selectMenu.add_select_option(optCommands);

        dpp::component actionRow;
        actionRow.set_type(dpp::cot_action_row);
        actionRow.add_component(selectMenu);

        return actionRow;
    }

    // VISTA 1: PORTADA DE BIENVENIDA
    dpp::message crearVistaHub(dpp::snowflake userId) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_HELP);

        agregarBannerSiExiste(contenedor);

        contenedor.add_component_v2(UIHelpers::crearTexto("## 📖 HELP CENTER (BETA)"));
        contenedor.add_component_v2(UIHelpers::crearTexto(
            "¡Bienvenido al **Centro de Ayuda**! Aquí encontrarás todo lo necesario para convertirte en el mejor mánager, "
            "dominar la economía del juego y completar tus colecciones.\n\n"
            "> 🎮 **Gaming:** Guía paso a paso sobre cómo empezar y progresar.\n"
            "> 📜 **Commands:** Listado detallado de comandos, cooldowns y recompensas.\n\n"
            "-# Usa el menú desplegable inferior para navegar entre secciones."
        ));

        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuHelp(userId, "hub"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // VISTA 2: GAMING (CÓMO EMPEZAR Y MECÁNICAS)
    dpp::message crearVistaGaming(dpp::snowflake userId) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_HELP);

        contenedor.add_component_v2(UIHelpers::crearTexto("## 🎮 GAMING · GUÍA DE INICIO"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::stringstream guia;
        guia << "**1️⃣ Primeros Pasos**\n"
             << "> Usa `/start` para crear tu perfil de mánager y recibir **5,000 JCoins** iniciales.\n\n"
             << "**2️⃣ Consigue tus Primeras Cartas**\n"
             << "> • Tira `/drop` de forma periódica para reclamar cartas del stock activo.\n"
             << "> • Abre sobres con `/pack` y pon a prueba tus conocimientos en `/triviadrop`.\n"
             << "> • Consulta tus tiempos de espera en cualquier momento con `/cooldown`.\n\n"
             << "**3️⃣ Genera Recursos (JCoins y Rubíes)**\n"
             << "> • Realiza actividades de carrera con `/train`, `/performance` y `/comeback`.\n"
             << "> • Reclama tu recompensa diaria con `/daily` y visita el `/bazaar` para comprar cajas (`Mini`, `Special`, `Empowered`).\n\n"
             << "**4️⃣ Coleccionismo y Rarezas**\n"
             << "> • Explora tus cartas con `/inventory` (con filtros por grupo, idol o era) e inspecciónalas con `/card`.\n"
             << "> • Completa álbumes en `/collections` y busca cartas **UNIQUE** (índice más exclusivo) o **SECRET** (ocultas hasta que alguien las descubre).";

        contenedor.add_component_v2(UIHelpers::crearTexto(guia.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuHelp(userId, "gaming"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

    // VISTA 3: LISTA DE COMANDOS, COOLDOWNS Y RECOMPENSAS
    dpp::message crearVistaCommands(dpp::snowflake userId) {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_HELP);

        contenedor.add_component_v2(UIHelpers::crearTexto("## 📜 COMMANDS · REFERENCIA RÁPIDA"));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::stringstream bloqueCartas;
        bloqueCartas << "**🃏 Obtención de Cartas**\n"
                     << "> `/drop` · Obtén cartas aleatorias del stock *(1 carta)*\n"
                     << "> `/pack` · Abre un sobre de cartas *(CD: 8h)*\n"
                     << "> `/triviadrop` · Responde trivia para ganar recompensas *(CD: 1h)*\n"
                     << "> `/box` · Abre tus cajas (`Mini`, `Special`, `Empowered`)\n"
                     << "> `/chest` · Abre cofres especiales acumulados";

        contenedor.add_component_v2(UIHelpers::crearTexto(bloqueCartas.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        std::stringstream bloqueEconomia;
        bloqueEconomia << "**💰 Economía y Carrera**\n"
                       << "> `/daily` · Recompensa diaria de JCoins/Rubíes *(CD: 24h)*\n"
                       << "> `/train` · Entrena para ganar JCoins *(CD: 20m)*\n"
                       << "> `/performance` · Actuación en directo *(CD: 5h)*\n"
                       << "> `/comeback` · Lanza tu comeback musical *(CD: 12h)*\n"
                       << "> `/bazaar` · Tienda de cajas y artículos especiales";

        contenedor.add_component_v2(UIHelpers::crearTexto(bloqueEconomia.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador());

        std::stringstream bloqueGestion;
        bloqueGestion << "**📊 Perfil, Colección y Utilidad**\n"
                      << "> `/start` · Crea tu cuenta y recibe `5,000` JCoins\n"
                      << "> `/inventory` · Lista tus cartas *(filtros por grupo, idol, era, categoría)*\n"
                      << "> `/card <codigo>` · Muestra la ficha completa de una carta\n"
                      << "> `/collections` · Galería y progreso de colecciones\n"
                      << "> `/profile` · Tu tarjeta de presentación como mánager\n"
                      << "> `/stats` · Centro de estadísticas detalladas *(Beta)*\n"
                      << "> `/badges` · Consulta tus insignias y logros\n"
                      << "> `/cooldown` · Revisa todos tus tiempos de espera activos";

        contenedor.add_component_v2(UIHelpers::crearTexto(bloqueGestion.str()));
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));
        contenedor.add_component_v2(crearMenuHelp(userId, "commands"));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

} // namespace

dpp::slashcommand Help::registrarComando(dpp::snowflake botId) {
    return dpp::slashcommand("help", "Abre el Centro de Ayuda y guía de comandos del bot", botId);
}

void Help::execute(const dpp::slashcommand_t& event) {
    event.reply(crearVistaHub(event.command.usr.id));
}

void Help::handleSelectMenu(const dpp::select_click_t& event) {
    if (event.custom_id.rfind("help_menu_", 0) != 0) return;

    // Solo el usuario que abrió el /help puede cambiar sus pestañas
    std::string idStr = event.custom_id.substr(10);
    if (std::to_string(event.command.usr.id) != idStr) {
        event.reply(
            dpp::message().set_flags(dpp::m_ephemeral).set_content("⚠️ Ejecuta `/help` para navegar por tu propio menú de ayuda.")
        );
        return;
    }

    if (event.values.empty()) return;
    const std::string& opcion = event.values[0];

    if (opcion == "gaming") {
        event.reply(dpp::ir_update_message, crearVistaGaming(event.command.usr.id));
    } else if (opcion == "commands") {
        event.reply(dpp::ir_update_message, crearVistaCommands(event.command.usr.id));
    } else {
        event.reply(dpp::ir_update_message, crearVistaHub(event.command.usr.id));
    }
}