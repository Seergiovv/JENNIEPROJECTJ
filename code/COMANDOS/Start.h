#ifndef PROYECTJ_START_H
#define PROYECTJ_START_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"

class Start {
public:
    static void registerCommand(dpp::cluster& bot);

    // Añadimos Database& database aquí para que coincida con el .cpp
    static void execute(const dpp::slashcommand_t& event, Database& database, JugadorDB& jugadores);
};

#endif // PROYECTJ_START_H