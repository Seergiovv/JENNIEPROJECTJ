#ifndef PROYECTJ_STOCK_ADMIN_H
#define PROYECTJ_STOCK_ADMIN_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/CatalogoDB.h"
#include "../DATABASE(CODE)/StockDB.h"

class StockAdmin {
public:
    static void registerCommand(
        dpp::cluster& bot,
        Database& database,
        CatalogoDB& catalogo,
        StockDB& stock
    );
};

#endif // PROYECTJ_STOCK_ADMIN_H