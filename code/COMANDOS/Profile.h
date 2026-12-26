#ifndef PROYECTJ_PROFILE_H
#define PROYECTJ_PROFILE_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"
#include "../DATABASE(CODE)/DisplayDB.h"

class Profile {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB,
        InventarioDB& inventarioDB,
        DisplayDB& displayDB
    );
};

#endif // PROYECTJ_PROFILE_H