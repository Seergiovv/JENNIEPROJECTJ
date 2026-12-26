//
// Created by sergi on 02/11/2026.
//

#ifndef PROYECTJ_ADDS_H
#define PROYECTJ_ADDS_H


#pragma once
#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"

class Adds {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB
    );
};


#endif //PROYECTJ_ADDS_H