#ifndef PROYECTJ_DROP_H
#define PROYECTJ_DROP_H

#include <dpp/dpp.h>
#include <functional>
#include <string>

#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Drop {
public:
    static long long obtenerCooldown(dpp::snowflake usuarioId, JugadorDB& jugadorDB);

    static void ejecutar(
        dpp::snowflake usuarioId,
        const std::string& usuarioNombre,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB,
        std::function<void(dpp::message)> responder
    );

    static void execute(
        const dpp::slashcommand_t& event,
        Database& database,
        JugadorDB& jugadorDB,
        StockDB& stockDB,
        InventarioDB& inventarioDB
    );
};

#endif // PROYECTJ_DROP_H