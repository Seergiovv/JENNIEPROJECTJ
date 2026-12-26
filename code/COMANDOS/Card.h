#ifndef PROYECTJ_CARD_H
#define PROYECTJ_CARD_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/CatalogoDB.h"
#include "../DATABASE(CODE)/Database.h"

class Card {
public:
    static void execute(
        const dpp::slashcommand_t& event,
        dpp::cluster& bot,
        CatalogoDB& catalogo,
        Database& database
    );
};

#endif // PROYECTJ_CARD_H