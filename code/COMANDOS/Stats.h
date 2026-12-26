//
// Created by sergi on 14/11/2026.
//

#ifndef PROYECTJ_STATS_H
#define PROYECTJ_STATS_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Stats {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake botId);

    static void execute(
        const dpp::slashcommand_t& event,
        JugadorDB& jugadores,
        InventarioDB& inventario
    );

    static void handleSelectMenu(
        const dpp::select_click_t& event,
        JugadorDB& jugadores,
        InventarioDB& inventario
    );
};

#endif // PROYECTJ_STATS_H
