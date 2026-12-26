//
// Created by sergi on 01/11/2026.
//

#ifndef PROYECTJ_PERFORMANCE_H
#define PROYECTJ_PERFORMANCE_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"

class Performance {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB
    );
};


#endif //PROYECTJ_PERFORMANCE_H