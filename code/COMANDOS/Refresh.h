#ifndef PROYECTJ_REFRESH_H
#define PROYECTJ_REFRESH_H
#pragma once
#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/Database.h"

class Refresh {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB
    );
};

#endif //PROYECTJ_REFRESH_H