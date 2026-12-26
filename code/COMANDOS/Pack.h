#ifndef PROYECTJ_PACK_H
#define PROYECTJ_PACK_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Pack {
public:
    static long long obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadoresDB);

    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );
};


#endif // PROYECTJ_PACK_H