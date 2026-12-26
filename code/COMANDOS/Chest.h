//
// Created by sergi on 11/11/2026.
//

#ifndef PROYECTJ_CHEST_H
#define PROYECTJ_CHEST_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../CCODE/Cofre.h"

class Chest {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);
    static void execute(const dpp::slashcommand_t& event, Database& database, JugadorDB& jugadores);
};

#endif //PROYECTJ_CHEST_H