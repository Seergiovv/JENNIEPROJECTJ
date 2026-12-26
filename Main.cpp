#include <cstdlib>
#include <dpp/dpp.h>
#include <iostream>
#include <string>

#include "code/DATABASE(CODE)/CatalogoDB.h"
#include "code/DATABASE(CODE)/CollectionsDB.h"
#include "code/DATABASE(CODE)/Database.h"
#include "code/DATABASE(CODE)/InventarioDB.h"
#include "code/DATABASE(CODE)/JugadorDB.h"
#include "code/DATABASE(CODE)/LogrosDB.h"
#include "code/DATABASE(CODE)/StockDB.h"
#include "code/DATABASE(CODE)/RankingDB.h"
#include "code/DATABASE(CODE)/DisplayDB.h"
#include "code/CCODE/CardFactory.h"
#include "code/COMANDOS/Allcommands.h"
#include "code/COMANDOS/CommandManager.h"

int main() {
    const char* token = std::getenv("DISCORD_TOKEN");

    if (token == nullptr) {
        std::cout << "ERROR: no se ha encontrado DISCORD_TOKEN\n";
        return 1;
    }

    // ==========================================
    // BASE DE DATOS E INICIALIZACIÓN DE TABLAS
    // ==========================================
    Database database;
    if (!database.abrirDatabase()) {
        std::cout << "ERROR: no se pudo abrir la database\n";
        return 1;
    }

    JugadorDB jugadores(database);
    jugadores.crearTabla();

    database.actualizarBaseDatos();
    database.comprobarDatos();

    CatalogoDB catalogo(database);
    catalogo.crearTabla();

    StockDB stock(database);
    stock.crearTablaStock();

    InventarioDB inventario(database);
    inventario.crearTabla();

    LogrosDB logrosDB(database);
    logrosDB.crearTablas();

    CollectionsDB collections(database);
    collections.crearTablas();

    RankingDB rankingDB(database);
    rankingDB.crearIndices();

    DisplayDB displayDB(database);
    displayDB.crearTabla();

    if (collections.verificarCatalogo()) {
        std::cout << "🚀 Base de datos sincronizada y IDs de catalogo aplicados correctamente.\n";
    } else {
        std::cerr << "⚠️ Hubo un problema al sincronizar los collection_id del inventario.\n";
    }

    //CREAR LAS CARTAS
    std::cout << "[INFO] Iniciando carga de stock (150 copias por carta)...\n";
    database.SQLEjecution("BEGIN IMMEDIATE TRANSACTION;");

    /*
    constexpr int COPIAS = 150;
    const std::string BASE_URL = "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main";

    // =========================================================================
    // 1. GROUPS
    // =========================================================================

    // --- BLACKPINK · DEADLINE ---
    CardFactory::crearCartasGrupo("BLACKPINK", "Jisoo",  "DEADLINE", BASE_URL + "/GRUPOS/BLACKPINK/JISOODEADLINEBLACKPINK.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Jennie", "DEADLINE", BASE_URL + "/GRUPOS/BLACKPINK/JENNIEDEADLINEBLACKPINK.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Rosé",   "DEADLINE", BASE_URL + "/GRUPOS/BLACKPINK/ROSEDEADLINEBLACKPINK.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Lisa",   "DEADLINE", BASE_URL + "/GRUPOS/BLACKPINK/LISADEADLINEBLACKPINK.png",   COPIAS, catalogo, stock);

    // --- BLACKPINK · THE_ALBUM ---
    CardFactory::crearCartasGrupo("BLACKPINK", "Jisoo",  "THE_ALBUM", BASE_URL + "/GRUPOS/BLACKPINK/JISOOTHEALBUMBLACKPINK.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Jennie", "THE_ALBUM", BASE_URL + "/GRUPOS/BLACKPINK/JENNIETHEALBUMBLACKPINK.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Rosé",   "THE_ALBUM", BASE_URL + "/GRUPOS/BLACKPINK/ROSETHEALBUMBLACKPINK.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("BLACKPINK", "Lisa",   "THE_ALBUM", BASE_URL + "/GRUPOS/BLACKPINK/LISATHEALBUMBLACKPINK.png",   COPIAS, catalogo, stock);

    // --- AESPA · DIRTY_WORK ---
    CardFactory::crearCartasGrupo("AESPA", "Karina",  "DIRTY_WORK", BASE_URL + "/GRUPOS/AESPA/AESPADIRTYWORKKARINA.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Giselle", "DIRTY_WORK", BASE_URL + "/GRUPOS/AESPA/AESPADIRTYWORKGISELLE.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Winter",  "DIRTY_WORK", BASE_URL + "/GRUPOS/AESPA/AESPADIRTYWORKWINTER.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Ningning","DIRTY_WORK", BASE_URL + "/GRUPOS/AESPA/AESPADIRTYWORKNINGNING.png",COPIAS, catalogo, stock);

    // --- AESPA · LEMONADE ---
    CardFactory::crearCartasGrupo("AESPA", "Karina",  "LEMONADE", BASE_URL + "/GRUPOS/AESPA/AESPALEMONADEKARINA.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Giselle", "LEMONADE", BASE_URL + "/GRUPOS/AESPA/AESPALEMONADEGISELLE.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Winter",  "LEMONADE", BASE_URL + "/GRUPOS/AESPA/AESPALEMONADEWINTER.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("AESPA", "Ningning","LEMONADE", BASE_URL + "/GRUPOS/AESPA/AESPALEMONADENINGNING.png",COPIAS, catalogo, stock);

    // --- ATEEZ · GOLDEN_HOUR_PT.4 ---
    CardFactory::crearCartasGrupo("ATEEZ", "Hongjoong", "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4HONGJOONG.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Seonghwa",  "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4SEONGHUN.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Yunho",     "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4YUNHO.png",     COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Yeosang",   "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4YEOSANG.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "San",       "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4SAN.png",       COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Mingi",     "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4MINGI.png",     COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Wooyoung",  "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4WOOYOUNG.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("ATEEZ", "Jongho",    "GOLDEN_HOUR_PT.4", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/ATEEZ/ATEEZGH4JHONGO.png",    COPIAS, catalogo, stock);

    // --- STRAY_KIDS · SEASON_GREETINGS_26 ---
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Bang Chan", "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026BANGCHAN.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Lee Know",  "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026LEEKNOW.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Changbin",  "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026CHANGBIN.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Hyunjin",   "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026HYUNJIN.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Han",       "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026HAN.png",      COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Felix",     "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026FELIX.png",    COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "Seungmin",  "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026SEUNGMIN.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("STRAY_KIDS", "I.N",       "SEASON_GREETINGS_26", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/STRAYKIDS/SKZSG2026IN.png",       COPIAS, catalogo, stock);

    // --- LNGSHOT · SWISH ---
    CardFactory::crearCartasGrupo("LNGSHOT", "Ohyul",  "SWISH", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/LNGSHOT/LNGSHOTSWISHOHYUL.png",  COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("LNGSHOT", "Ryul",   "SWISH", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/LNGSHOT/LNGSHOTSWISHRYUL.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("LNGSHOT", "Woojin", "SWISH", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/LNGSHOT/LNGSHOTSWISHWOOJIN.png", COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("LNGSHOT", "Louis",  "SWISH", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/LNGSHOT/LNGSHOTSWISHLOUIS.png",  COPIAS, catalogo, stock);

    // --- CORTIS · COLOR_OUTSIDE_THE_LINES ---
    CardFactory::crearCartasGrupo("CORTIS", "Martin",   "COLOR_OUTSIDE_THE_LINES", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/CORTIS/CORTISCOTLMARTIN.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("CORTIS", "James",    "COLOR_OUTSIDE_THE_LINES", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/CORTIS/CORTISCOTLJAMES.png",    COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("CORTIS", "Juhoon",   "COLOR_OUTSIDE_THE_LINES", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/CORTIS/CORTISCOTLJUHOON.png",   COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("CORTIS", "Seonghyeon","COLOR_OUTSIDE_THE_LINES","https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/CORTIS/CORTISCOTLSEONGHYEON.png",COPIAS, catalogo, stock);
    CardFactory::crearCartasGrupo("CORTIS", "Keonho",   "COLOR_OUTSIDE_THE_LINES", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/GRUPOS/CORTIS/CORTISCOTLKEONHO.png",   COPIAS, catalogo, stock);

    // =========================================================================
    // 2. SOLOIST
    // =========================================================================

    // --- LISA · SAWADIKA ---
    CardFactory::crearCartasSolista("LISA",   "Lisa",   "SAWADIKA",    "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/SOLISTAS/YENA/LISASOLOISTSAWADIKA.png",      COPIAS, catalogo, stock);

    // --- JENNIE · RUBY ---
    CardFactory::crearCartasSolista("JENNIE", "Jennie", "RUBY",        "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/SOLISTAS/YENA/JENNIERUBYSOLOIST.png",      COPIAS, catalogo, stock);

    // --- YENA · CATCH_CATCH ---
    CardFactory::crearCartasSolista("YENA",   "Yena",   "CATCH_CATCH", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/SOLISTAS/YENA/YENASOLOISTCATCHCATCH.png",   COPIAS, catalogo, stock);

    CardFactory::crearCartasSolista("ARIANA GRANDE",   "Ariana Grande",   "SWEETENER", "https://raw.githubusercontent.com/Seergiovv/JENNIESGALERY/main/SOLISTAS/YENA/SOLOISTSWEETENERARIANA.png",   COPIAS, catalogo, stock);
    database.SQLEjecution("COMMIT;");
    std::cout << "[OK] Carga masiva completada. Total de cartas en catálogo: " << catalogo.obtenerCantidadCartas() << "\n";
*/

    // ==========================================
    // BOT DE DISCORD Y EVENTOS
    // ==========================================
    dpp::cluster bot(token);
    CommandManager commands(bot);

    bot.on_log(dpp::utility::cout_logger());

    bot.on_button_click([&inventario, &jugadores, &database, &stock, &collections](const dpp::button_click_t& event) {
            if (event.custom_id.rfind("inv_", 0) == 0) {
                Inventory::handleButton(event, inventario);
            } else if (event.custom_id.rfind("cd_", 0) == 0) {
                Cooldown::handleButton(event, jugadores);
            } else if (event.custom_id.rfind("bazaar_", 0) == 0) {
                Bazaar::handleButton(event, jugadores);
            } else if (Badges::handleButton(event, database, jugadores, inventario)) {
                return;
            } else if (TriviaDrop::handleButton(event, database, jugadores, stock)) {
                return;
            } else if (Collections::handleButton(event, collections, inventario)) {
                return;
            } else if (Fame::handleButton(event, jugadores)) {
                return;
            }
        });

    bot.on_select_click([&jugadores, &inventario, &rankingDB, &collections, &displayDB](const dpp::select_click_t& event) {
        if (event.custom_id.rfind("stats_menu_", 0) == 0) {
            Stats::handleSelectMenu(event, jugadores, inventario);
        } else if (event.custom_id.rfind("help_menu_", 0) == 0) {
            Help::handleSelectMenu(event);
        } else if (event.custom_id.rfind("lb_menu_", 0) == 0) {
            Leaderboards::handleSelectMenu(event, rankingDB);
        } else if  (Collections::handleSelectMenu(event, collections, inventario)) {
        } else if (Display::handleSelectMenu(event, displayDB, collections)) return;
    });

        bot.on_form_submit([&rankingDB](const dpp::form_submit_t& event) {
        if (event.custom_id.rfind("lb_modal_", 0) == 0) {
            Leaderboards::handleModalSubmit(event, rankingDB);
        }
    });


    bot.on_ready([
        &bot,
        &commands,
        &jugadores,
        &stock,
        &inventario,
        &collections,
        &catalogo,
        &database,
        &rankingDB,
        &displayDB
    ](const dpp::ready_t& event) {
        std::cout << "BOT CONECTADO A DISCORD\n";

        if (dpp::run_once<struct register_commands>()) {
            commands.registrarTodo(bot, commands, database, jugadores, stock, inventario, catalogo, collections, rankingDB, displayDB);
        }
    });

    // ==========================================
    // INICIAR Y CERRAR
    // ==========================================
    try {
        bot.start(dpp::st_wait);
    } catch (const std::exception& e) {
        std::cerr << "Excepción capturada en el bot: " << e.what() << std::endl;
    }

    database.cerrarDatabase();

    return 0;
}