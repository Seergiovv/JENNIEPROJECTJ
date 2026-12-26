#ifndef PROYECTJ_TRADE_H
#define PROYECTJ_TRADE_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/InventarioDB.h"

class Trade {
public:
    static void registerCommand(
        dpp::cluster& bot,
        InventarioDB& inventario
    );
    static void execute(
        const dpp::slashcommand_t& event,
        InventarioDB& inventario
    );
};


#endif