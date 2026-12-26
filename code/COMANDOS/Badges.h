#ifndef PROYECTJ_BADGES_H
#define PROYECTJ_BADGES_H

#pragma once

#include <dpp/dpp.h>
#include <string>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"
#include "../DATABASE(CODE)/LogrosDB.h"

class Badges {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadores,
        InventarioDB& inventarioDB
    );

    static bool handleButton(
        const dpp::button_click_t& event,
        Database& database,
        JugadorDB& jugadores,
        InventarioDB& inventarioDB
    );
};

#endif // PROYECTJ_BADGES_H