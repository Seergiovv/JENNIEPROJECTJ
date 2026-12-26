#ifndef PROYECTJ_TRIVIADROP_H
#define PROYECTJ_TRIVIADROP_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"

class TriviaDrop {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadores
    );

    static bool handleButton(
        const dpp::button_click_t& event,
        Database& database,
        JugadorDB& jugadores,
        StockDB& stockDB
    );
};

#endif // PROYECTJ_TRIVIADROP_H