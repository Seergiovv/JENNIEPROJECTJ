#ifndef PROYECTJ_LEADERBOARDS_COMMAND_H
#define PROYECTJ_LEADERBOARDS_COMMAND_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/RankingDB.h"

class Leaderboards {
public:
    static dpp::slashcommand getSlashCommand();
    static void execute(const dpp::slashcommand_t& event, RankingDB& rankingDB);

    // Manejadores de interacción (Menú desplegable + Modal de filtros)
    static void handleSelectMenu(const dpp::select_click_t& event, RankingDB& rankingDB);
    static void handleModalSubmit(const dpp::form_submit_t& event, RankingDB& rankingDB);
};

#endif // PROYECTJ_LEADERBOARDS_COMMAND_H