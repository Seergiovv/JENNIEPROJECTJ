//
// Created by sergi on 01/11/2026.
//

#ifndef PROYECTJ_TRAIN_H
#define PROYECTJ_TRAIN_H
#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"

class Train {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB
    );
};

#endif //PROYECTJ_TRAIN_H