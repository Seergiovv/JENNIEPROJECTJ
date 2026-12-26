//
// Created by sergi on 01/11/2026.
//

#ifndef PROYECTJ_BOX_H
#define PROYECTJ_BOX_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"
#include "../CCODE/Caja.h"

class Box {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);
    static void execute(
        const dpp::slashcommand_t& event,
        dpp::cluster& bot,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );

    static void handleButton(
        const dpp::button_click_t& event,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );
};


#endif //PROYECTJ_BOX_H