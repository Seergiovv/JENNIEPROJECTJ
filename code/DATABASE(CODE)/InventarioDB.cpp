#include "InventarioDB.h"
#include <iostream>
#include <string>
#include <vector>
#include <sstream>

namespace {

    bool ejecutar(sqlite3* db, const char* sql) {
        if (db == nullptr) return false;
        char* error = nullptr;
        const int resultado = sqlite3_exec(db, sql, nullptr, nullptr, &error);
        if (resultado != SQLITE_OK) {
            std::cerr << "Error SQLite en InventarioDB: " << (error ? error : sqlite3_errmsg(db)) << '\n';
            sqlite3_free(error);
            return false;
        }
        return true;
    }

    bool tablaExiste(sqlite3* db, const std::string& tabla) {
        if (db == nullptr) return false;
        const char* sql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ? LIMIT 1;";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

        sqlite3_bind_text(stmt, 1, tabla.c_str(), -1, SQLITE_TRANSIENT);
        const bool existe = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        return existe;
    }

    bool columnaExisteInterna(sqlite3* db, const std::string& tabla, const std::string& columna) {
        if (!tablaExiste(db, tabla)) return false;
        const std::string sql = "PRAGMA table_info(\"" + tabla + "\");";
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return false;

        bool existe = false;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* nombre = sqlite3_column_text(stmt, 1);
            if (nombre && columna == reinterpret_cast<const char*>(nombre)) {
                existe = true;
                break;
            }
        }
        sqlite3_finalize(stmt);
        return existe;
    }

    std::string textoColumna(sqlite3_stmt* stmt, int columna) {
        const unsigned char* valor = sqlite3_column_text(stmt, columna);
        return valor ? reinterpret_cast<const char*>(valor) : "";
    }

    Carta cargarCarta(sqlite3_stmt* stmt) {
        Carta carta;
        carta.setCodigo(textoColumna(stmt, 0));
        carta.setIsKpop(sqlite3_column_int(stmt, 1) == 1);
        carta.setIsGrupo(sqlite3_column_int(stmt, 2) == 1);
        carta.setCategory(textoColumna(stmt, 3));
        carta.setEntidadPrincipal(textoColumna(stmt, 4));
        carta.setArtista(textoColumna(stmt, 5));
        carta.setEra(textoColumna(stmt, 6));
        carta.setIndice(textoColumna(stmt, 7));
        carta.setImagen(textoColumna(stmt, 8));
        carta.setIsUnique(sqlite3_column_int(stmt, 9) == 1);
        carta.setIsSecret(sqlite3_column_int(stmt, 10) == 1);
        return carta;
    }

    std::vector<RankingItem> ejecutarRankingQuery(
        sqlite3* db,
        const char* sql,
        const std::string& usuarioId,
        int limite
    ) {
        std::vector<RankingItem> lista;
        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return lista;

        sqlite3_bind_text(stmt, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, limite);

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            RankingItem item;
            item.nombre = textoColumna(stmt, 0);
            item.cantidad = sqlite3_column_int(stmt, 1);
            if (!item.nombre.empty() && item.nombre != "NULL") {
                lista.push_back(std::move(item));
            }
        }
        sqlite3_finalize(stmt);
        return lista;
    }

} // namespace

InventarioDB::InventarioDB(Database& db) : database(db) {}

bool InventarioDB::columnaExiste(const std::string& tabla, const std::string& columna) {
    return columnaExisteInterna(database.getDB(), tabla, columna);
}

void InventarioDB::crearTabla() {
    sqlite3* db = database.getDB();
    if (db == nullptr) {
        std::cerr << "Error: la base de datos no está abierta.\n";
        return;
    }

    if (!tablaExiste(db, "catalogo")) {
        std::cerr << "Error: crea CatalogoDB antes de InventarioDB.\n";
        return;
    }

    const char* sqlTabla =
        "CREATE TABLE IF NOT EXISTS inventario ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "usuario_id TEXT NOT NULL,"
        "codigo TEXT NOT NULL UNIQUE,"
        "fecha_obtenido TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY (usuario_id) REFERENCES jugadores(discord_id) ON DELETE CASCADE,"
        "FOREIGN KEY (codigo) REFERENCES catalogo(codigo) ON DELETE RESTRICT"
        ");";

    if (!ejecutar(db, sqlTabla)) return;

    ejecutar(db, "CREATE INDEX IF NOT EXISTS idx_inventario_usuario ON inventario(usuario_id);");
    std::cout << "Tabla inventario preparada correctamente.\n";
}

bool InventarioDB::añadirCarta(const std::string& usuarioId, const Carta& carta) {
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioId.empty() || carta.getCodigo().empty()) return false;

    const char* sql =
        "INSERT INTO inventario (usuario_id, codigo) "
        "SELECT ?, c.codigo FROM catalogo c WHERE c.codigo = ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, carta.getCodigo().c_str(), -1, SQLITE_TRANSIENT);

    const int resultado = sqlite3_step(stmt);
    const bool correcto = (resultado == SQLITE_DONE && sqlite3_changes(db) == 1);

    sqlite3_finalize(stmt);
    return correcto;
}

std::vector<Carta> InventarioDB::obtenerInventario(const std::string& usuarioId) {
    return obtenerInventarioFiltrado(usuarioId, {});
}

std::vector<Carta> InventarioDB::obtenerInventarioFiltrado(const std::string& usuarioId, const FiltrosInventario& filtros) {
    std::vector<Carta> cartas;
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioId.empty()) return cartas;

    std::stringstream sql;
    sql << "SELECT c.codigo, c.is_kpop, c.is_grupo, c.category, c.grupo, c.nombre_persona, c.era, c.indice, c.imagen, c.is_unique, c.is_secret "
        << "FROM inventario i "
        << "INNER JOIN catalogo c ON c.codigo = i.codigo "
        << "WHERE i.usuario_id = ? ";

    if (!filtros.grupo.empty())    sql << "AND c.grupo = ? ";
    if (!filtros.persona.empty())  sql << "AND c.nombre_persona = ? ";
    if (!filtros.era.empty())      sql << "AND c.era = ? ";
    if (!filtros.category.empty()) sql << "AND UPPER(c.category) = UPPER(?) ";

    sql << "ORDER BY c.category, c.grupo, c.nombre_persona, c.era, c.indice ";

    if (filtros.limitePorPagina > 0) {
        sql << "LIMIT ? OFFSET ?;";
    }

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.str().c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Error preparando consulta de inventario: " << sqlite3_errmsg(db) << '\n';
        return cartas;
    }

    int idx = 1;
    sqlite3_bind_text(stmt, idx++, usuarioId.c_str(), -1, SQLITE_TRANSIENT);

    if (!filtros.grupo.empty())    sqlite3_bind_text(stmt, idx++, filtros.grupo.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.persona.empty())  sqlite3_bind_text(stmt, idx++, filtros.persona.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.era.empty())      sqlite3_bind_text(stmt, idx++, filtros.era.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.category.empty()) sqlite3_bind_text(stmt, idx++, filtros.category.c_str(), -1, SQLITE_TRANSIENT);

    if (filtros.limitePorPagina > 0) {
        int offset = (filtros.pagina - 1) * filtros.limitePorPagina;
        sqlite3_bind_int(stmt, idx++, filtros.limitePorPagina);
        sqlite3_bind_int(stmt, idx++, offset);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        cartas.push_back(cargarCarta(stmt));
    }

    sqlite3_finalize(stmt);
    return cartas;
}

bool InventarioDB::eliminarCarta(const std::string& usuarioId, const std::string& codigo) {
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioId.empty() || codigo.empty()) return false;

    const char* sql = "DELETE FROM inventario WHERE usuario_id = ? AND codigo = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, codigo.c_str(), -1, SQLITE_TRANSIENT);

    const bool correcto = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return correcto;
}

bool InventarioDB::transferirCarta(const std::string& usuarioOrigen, const std::string& usuarioDestino, const std::string& codigo) {
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioOrigen.empty() || usuarioDestino.empty() || codigo.empty() || usuarioOrigen == usuarioDestino) {
        return false;
    }

    ejecutar(db, "BEGIN IMMEDIATE;");

    const char* sql = "UPDATE inventario SET usuario_id = ? WHERE usuario_id = ? AND codigo = ?;";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        ejecutar(db, "ROLLBACK;");
        return false;
    }

    sqlite3_bind_text(stmt, 1, usuarioDestino.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, usuarioOrigen.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, codigo.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);

    if (ok) {
        ejecutar(db, "COMMIT;");
    } else {
        ejecutar(db, "ROLLBACK;");
    }

    return ok;
}

int InventarioDB::obtenerCantidadCartas(const std::string& usuarioId, const FiltrosInventario& filtros) {
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioId.empty()) return 0;

    std::stringstream sql;
    sql << "SELECT COUNT(*) FROM inventario i INNER JOIN catalogo c ON c.codigo = i.codigo WHERE i.usuario_id = ? ";

    if (!filtros.grupo.empty())    sql << "AND c.grupo = ? ";
    if (!filtros.persona.empty())  sql << "AND c.nombre_persona = ? ";
    if (!filtros.era.empty())      sql << "AND c.era = ? ";
    if (!filtros.category.empty()) sql << "AND UPPER(c.category) = UPPER(?) ";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.str().c_str(), -1, &stmt, nullptr) != SQLITE_OK) return 0;

    int idx = 1;
    sqlite3_bind_text(stmt, idx++, usuarioId.c_str(), -1, SQLITE_TRANSIENT);

    if (!filtros.grupo.empty())    sqlite3_bind_text(stmt, idx++, filtros.grupo.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.persona.empty())  sqlite3_bind_text(stmt, idx++, filtros.persona.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.era.empty())      sqlite3_bind_text(stmt, idx++, filtros.era.c_str(), -1, SQLITE_TRANSIENT);
    if (!filtros.category.empty()) sqlite3_bind_text(stmt, idx++, filtros.category.c_str(), -1, SQLITE_TRANSIENT);

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return cantidad;
}

StatsCartasJugador InventarioDB::obtenerStatsCartas(const std::string& usuarioId, int limiteTop) {
    StatsCartasJugador stats;
    sqlite3* db = database.getDB();
    if (db == nullptr || usuarioId.empty()) return stats;

    // 1. Conteo total, UNIQUE y SECRET
    const char* sqlConteos =
        "SELECT "
        "  COUNT(*), "
        "  COALESCE(SUM(CASE WHEN c.is_unique = 1 OR UPPER(TRIM(c.indice)) = 'UNIQUE' THEN 1 ELSE 0 END), 0), "
        "  COALESCE(SUM(CASE WHEN c.is_secret = 1 OR TRIM(c.indice) = '' OR UPPER(TRIM(c.indice)) = 'SECRET' THEN 1 ELSE 0 END), 0) "
        "FROM inventario i "
        "INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sqlConteos, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            stats.totalCartas = sqlite3_column_int(stmt, 0);
            stats.totalUnique = sqlite3_column_int(stmt, 1);
            stats.totalSecret = sqlite3_column_int(stmt, 2);
        }
        sqlite3_finalize(stmt);
    }

    // 2. Top Grupos más coleccionados (solo categoría GROUP)
    const char* sqlTopGrupos =
        "SELECT c.grupo, COUNT(*) AS cnt "
        "FROM inventario i INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ? AND UPPER(c.category) = 'GROUP' AND c.grupo != '' AND c.grupo != 'NULL' "
        "GROUP BY c.grupo ORDER BY cnt DESC LIMIT ?;";
    stats.topGrupos = ejecutarRankingQuery(db, sqlTopGrupos, usuarioId, limiteTop);

    // 3. Top Solistas más coleccionados (solo categoría SOLOIST)
    const char* sqlTopSolistas =
        "SELECT c.grupo, COUNT(*) AS cnt "
        "FROM inventario i INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ? AND UPPER(c.category) = 'SOLOIST' AND c.grupo != '' AND c.grupo != 'NULL' "
        "GROUP BY c.grupo ORDER BY cnt DESC LIMIT ?;";
    stats.topSolistas = ejecutarRankingQuery(db, sqlTopSolistas, usuarioId, limiteTop);

    // 4. Top Eras más coleccionadas
    const char* sqlTopEras =
        "SELECT c.era, COUNT(*) AS cnt "
        "FROM inventario i INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ? AND c.era != '' AND c.era != 'NULL' "
        "GROUP BY c.era ORDER BY cnt DESC LIMIT ?;";
    stats.topEras = ejecutarRankingQuery(db, sqlTopEras, usuarioId, limiteTop);

    // 5. Top Idols/Artistas más coleccionados (global)
    const char* sqlTopIdols =
        "SELECT c.nombre_persona, COUNT(*) AS cnt "
        "FROM inventario i INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ? AND c.nombre_persona != '' "
        "GROUP BY c.nombre_persona ORDER BY cnt DESC LIMIT ?;";
    stats.topIdols = ejecutarRankingQuery(db, sqlTopIdols, usuarioId, limiteTop);

    return stats;
}