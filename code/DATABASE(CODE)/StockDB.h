#ifndef PROYECTJ_STOCKDB_H
#define PROYECTJ_STOCKDB_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include "Database.h"
#include "../CCODE/Carta.h"

class StockDB {
private:
    Database& database;

public:
    explicit StockDB(Database& db);

    bool crearTablaStock();
    bool guardarCarta(const Carta& carta);
    bool eliminarCarta(const std::string& codigo);
    bool obtenerCartaAleatoria(Carta& carta);
    
    //Método clave v0.0.4: Reclamación atómica en 1 solo paso (Drop/Sobres)
    bool reclamarCartaAleatoria(const std::string& usuarioId, Carta& cartaObtenida);
    bool reclamarCartasMultiples(const std::string& usuarioId, int cantidad, std::vector<Carta>& destino);
    int obtenerCantidadStock();
};

#endif // PROYECTJ_STOCKDB_H