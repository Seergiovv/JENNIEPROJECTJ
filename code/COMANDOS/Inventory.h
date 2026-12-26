#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/InventarioDB.h"

#pragma once

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/InventarioDB.h"

class Inventory {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        dpp::cluster& bot,
        InventarioDB& inventarioDB
    );

    static void handleButton(
        const dpp::button_click_t& event,
        InventarioDB& inventarioDB
    );
};