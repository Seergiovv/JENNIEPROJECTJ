#ifndef PROYECTJ_COLLECTIONS_H
#define PROYECTJ_COLLECTIONS_H

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/CollectionsDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"

class Collections {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake clientId);

    static void execute(
        const dpp::slashcommand_t& event,
        CollectionsDB& collections,
        InventarioDB& inventario
    );

    static bool handleButton(
        const dpp::button_click_t& event,
        CollectionsDB& collections,
        InventarioDB& inventario
    );

    static bool handleSelectMenu(
        const dpp::select_click_t& event,
        CollectionsDB& collections,
        InventarioDB& inventario
    );
};

#endif // PROYECTJ_COLLECTIONS_H