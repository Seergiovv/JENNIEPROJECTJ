#ifndef PROYECTJ_DAILY_H
#define PROYECTJ_DAILY_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Daily {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );

    static long long obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadorDB);
};

#endif // PROYECTJ_DAILY_H