//
// Created by sergi on 01/11/2026.
//

#ifndef PROYECTJ_BAZAR_H
#define PROYECTJ_BAZAR_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"

class Bazaar {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        dpp::cluster& bot,
        Database& database,
        JugadorDB& jugadorDB
    );

    static void handleButton(
        const dpp::button_click_t& event,
        JugadorDB& jugadorDB
    );
};


#endif //PROYECTJ_BAZAR_H