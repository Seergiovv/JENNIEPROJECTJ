#ifndef PROYECTJ_CATALOGODB_H
#define PROYECTJ_CATALOGODB_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include "Database.h"
#include "../CCODE/Carta.h"

class CatalogoDB {
private:
    Database& database;

public:
    explicit CatalogoDB(Database& db);

    bool crearTabla();
    bool guardarCarta(const Carta& carta);
    bool obtenerCarta(const std::string& codigo, Carta& carta);
    bool existeCarta(const std::string& codigo);

    std::vector<Carta> obtenerTodasLasCartas();
    std::vector<Carta> obtenerCartasPorCategoria(CategoriaCarta categoria);
    std::vector<Carta> obtenerCartasPorGrupo(const std::string& grupo);
    std::vector<Carta> obtenerCartasPorPersona(const std::string& nombrePersona);
    int obtenerCantidadCartas();
};

#endif // PROYECTJ_CATALOGODB_H