#ifndef PROYECTJ_INVENTARIODB_H
#define PROYECTJ_INVENTARIODB_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include "Database.h"
#include "../CCODE/Carta.h"

struct FiltrosInventario {
    std::string grupo = "";
    std::string persona = "";
    std::string era = "";
    std::string category = "";
    int pagina = 1;
    int limitePorPagina = 10;
};

struct RankingItem {
    std::string nombre;
    int cantidad = 0;
};

struct StatsCartasJugador {
    int totalCartas = 0;
    int totalUnique = 0;
    int totalSecret = 0;
    std::vector<RankingItem> topGrupos;
    std::vector<RankingItem> topSolistas;
    std::vector<RankingItem> topEras;
    std::vector<RankingItem> topIdols;
};

class InventarioDB {
private:
    Database& database;

public:
    explicit InventarioDB(Database& db);

    bool columnaExiste(const std::string& tabla, const std::string& columna);
    void crearTabla();

    bool añadirCarta(const std::string& usuarioId, const Carta& carta);
    bool eliminarCarta(const std::string& usuarioId, const std::string& codigo);
    bool transferirCarta(const std::string& usuarioOrigen, const std::string& usuarioDestino, const std::string& codigo);

    // Métodos de consulta y paginación
    std::vector<Carta> obtenerInventario(const std::string& usuarioId);
    std::vector<Carta> obtenerInventarioFiltrado(const std::string& usuarioId, const FiltrosInventario& filtros);
    int obtenerCantidadCartas(const std::string& usuarioId, const FiltrosInventario& filtros = {});

    // Estadísticas detalladas de colección para /stats (v0.0.5)
    StatsCartasJugador obtenerStatsCartas(const std::string& usuarioId, int limiteTop = 5);
};

#endif // PROYECTJ_INVENTARIODB_H