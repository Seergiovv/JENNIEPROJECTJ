#ifndef PROYECTJ_FAME_H
#define PROYECTJ_FAME_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"

class Fame {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        JugadorDB& jugadores
    );

    static bool handleButton(
        const dpp::button_click_t& event,
        JugadorDB& jugadores
    );
};

#endif // PROYECTJ_FAME_H