#ifndef PROYECTJ_COOLDOWN_H
#define PROYECTJ_COOLDOWN_H
#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Cooldown {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        dpp::cluster& bot,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );

    static void handleButton(
        const dpp::button_click_t& event,
        JugadorDB& jugadorDB
    );
};

#endif // PROYECTJ_COOLDOWN_H