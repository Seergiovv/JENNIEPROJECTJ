#ifndef PROYECTJ_CARDFACTORY_H
#define PROYECTJ_CARDFACTORY_H

#include "Carta.h"
#include "../DATABASE(CODE)/CatalogoDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include <string>
#include <vector>

class CardFactory {
public:
    CardFactory() = default;

    // Genera y registra cartas de la categoría GROUP (ej. Group: BLACKPINK, Idol: Jennie)
    static std::vector<Carta> crearCartasGrupo(
        const std::string& grupo,
        const std::string& idol,
        const std::string& era,
        const std::string& imagen,
        int ncopias,
        CatalogoDB& catalogo,
        StockDB& stock,
        bool isUnique = false,
        bool isSecret = false
    );

    // Genera y registra cartas de la categoría SOLOIST (ej. Soloist: JENNIE, Artist: Jennie)
    static std::vector<Carta> crearCartasSolista(
        const std::string& selloSolista,
        const std::string& artista,
        const std::string& era,
        const std::string& imagen,
        int ncopias,
        CatalogoDB& catalogo,
        StockDB& stock,
        bool isUnique = false,
        bool isSecret = false
    );

private:
    static bool procesarYGuardar(
        std::vector<Carta>& cartas,
        CatalogoDB& catalogo,
        StockDB& stock
    );
};

#endif // PROYECTJ_CARDFACTORY_H