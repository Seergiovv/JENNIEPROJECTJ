#ifndef PROYECTJ_COLLECTIONADMIN_H
#define PROYECTJ_COLLECTIONADMIN_H

#include <dpp/dpp.h>
#include "../DATABASE(CODE)/CollectionsDB.h"

class CollectionAdmin {
public:
    static void registerCommand(
        dpp::cluster& bot,
        CollectionsDB& collections
    );
};

#endif