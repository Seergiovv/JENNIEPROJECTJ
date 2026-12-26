#ifndef PROYECTJ_DISPLAY_COMMAND_H
#define PROYECTJ_DISPLAY_COMMAND_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/DisplayDB.h"
#include "../DATABASE(CODE)/CollectionsDB.h"

class Display {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake botId);

    static void execute(
    const dpp::slashcommand_t& event,
    JugadorDB& jugadores,
    DisplayDB& displayDB,
    CollectionsDB& collectionsDB
);

    static bool handleSelectMenu(
        const dpp::select_click_t& event,
        DisplayDB& displayDB,
        CollectionsDB& collectionsDB
    );
};

#endif // PROYECTJ_DISPLAY_COMMAND_H