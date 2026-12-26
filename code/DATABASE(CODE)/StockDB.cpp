#include "StockDB.h"
#include <iostream>
#include <string>
#include <random>
#include <chrono>

StockDB::StockDB(Database& db) : database(db) {}

namespace {

    // Generador aleatorio de 64 bits sembrado con entropía real + reloj de nanosegundos
    std::mt19937_64& obtenerGeneradorAleatorio() {
        static std::mt19937_64 rng([]() {
            std::random_device rd;
            auto ahora = static_cast<uint64_t>(
                std::chrono::high_resolution_clock::now().time_since_epoch().count()
            );
            std::seed_seq seq{
                rd(), rd(), rd(), rd(),
                static_cast<uint32_t>(ahora & 0xFFFFFFFFULL),
                static_cast<uint32_t>(ahora >> 32)
            };
            return std::mt19937_64(seq);
        }());
        return rng;
    }

    int generarOffsetAleatorio(int totalStock) {
        std::uniform_int_distribution<int> dist(0, totalStock - 1);
        return dist(obtenerGeneradorAleatorio());
    }

    bool tablaExiste(sqlite3* db, const std::string& tabla) {
        sqlite3_stmt* stmt = nullptr;
        const char* sql = "SELECT 1 FROM sqlite_master WHERE type = 'table' AND name = ? LIMIT 1;";
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

        sqlite3_bind_text(stmt, 1, tabla.c_str(), -1, SQLITE_TRANSIENT);
        const bool existe = (sqlite3_step(stmt) == SQLITE_ROW);
        sqlite3_finalize(stmt);
        return existe;
    }

    bool ejecutar(sqlite3* db, const char* sql) {
        char* error = nullptr;
        const int resultado = sqlite3_exec(db, sql, nullptr, nullptr, &error);
        if (resultado != SQLITE_OK) {
            std::cerr << "ERROR SQL en StockDB: " << (error ? error : sqlite3_errmsg(db)) << '\n';
            sqlite3_free(error);
            return false;
        }
        return true;
    }

    // 🛡️ LECTURA BLINDADA DE TEXTOS PARA EVITAR BAD_ALLOC
    std::string leerTextoSeguro(sqlite3_stmt* stmt, int columna) {
        const unsigned char* valor = sqlite3_column_text(stmt, columna);
        return valor ? std::string(reinterpret_cast<const char*>(valor)) : "";
    }

    // Carga la fila de SELECT catalogo a la entidad moderna Carta
    void cargarCarta(sqlite3_stmt* stmt, Carta& carta) {
        carta.setCodigo(leerTextoSeguro(stmt, 0));

        int isKpop = (sqlite3_column_type(stmt, 1) != SQLITE_NULL) ? sqlite3_column_int(stmt, 1) : 0;
        int isGrupo = (sqlite3_column_type(stmt, 2) != SQLITE_NULL) ? sqlite3_column_int(stmt, 2) : 0;

        carta.setIsKpop(isKpop == 1);
        carta.setIsGrupo(isGrupo == 1);

        carta.setCategory(leerTextoSeguro(stmt, 3));
        carta.setGrupo(leerTextoSeguro(stmt, 4));
        carta.setNombrePersona(leerTextoSeguro(stmt, 5));
        carta.setEra(leerTextoSeguro(stmt, 6));
        carta.setIndice(leerTextoSeguro(stmt, 7));
        carta.setImagen(leerTextoSeguro(stmt, 8));
    }

} // namespace

bool StockDB::crearTablaStock() {
    sqlite3* db = database.getDB();
    if (!db) {
        std::cerr << "ERROR: la base de datos no está abierta.\n";
        return false;
    }

    if (!tablaExiste(db, "catalogo")) {
        std::cerr << "ERROR: catalogo debe existir antes de crear stock.\n";
        return false;
    }

    const char* sql =
        "CREATE TABLE IF NOT EXISTS stock ("
        "codigo TEXT PRIMARY KEY NOT NULL,"
        "FOREIGN KEY (codigo) REFERENCES catalogo(codigo) ON DELETE CASCADE"
        ");";

    return ejecutar(db, sql);
}

bool StockDB::guardarCarta(const Carta& carta) {
    sqlite3* db = database.getDB();
    if (!db || carta.getCodigo().empty()) return false;

    // 1. Verificar existencia en catálogo
    sqlite3_stmt* comprobar = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT 1 FROM catalogo WHERE codigo = ? LIMIT 1;", -1, &comprobar, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(comprobar, 1, carta.getCodigo().c_str(), -1, SQLITE_TRANSIENT);
    const bool existeEnCatalogo = (sqlite3_step(comprobar) == SQLITE_ROW);
    sqlite3_finalize(comprobar);

    if (!existeEnCatalogo) return false;

    // 2. Verificar que no haya sido reclamada previamente en inventario
    sqlite3_stmt* inventario = nullptr;
    if (sqlite3_prepare_v2(db, "SELECT 1 FROM inventario WHERE codigo = ? LIMIT 1;", -1, &inventario, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(inventario, 1, carta.getCodigo().c_str(), -1, SQLITE_TRANSIENT);
    const bool yaEnInventario = (sqlite3_step(inventario) == SQLITE_ROW);
    sqlite3_finalize(inventario);

    if (yaEnInventario) return false;

    // 3. Insertar referencia en stock
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, "INSERT OR IGNORE INTO stock (codigo) VALUES (?);", -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmt, 1, carta.getCodigo().c_str(), -1, SQLITE_TRANSIENT);
    const bool correcto = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);

    return correcto;
}

bool StockDB::obtenerCartaAleatoria(Carta& carta) {
    sqlite3* db = database.getDB();
    if (!db) return false;

    int totalStock = obtenerCantidadStock();
    if (totalStock <= 0) return false;

    int randomOffset = generarOffsetAleatorio(totalStock);

    const char* sql =
        "SELECT c.codigo, c.is_kpop, c.is_grupo, c.category, c.grupo, c.nombre_persona, c.era, c.indice, c.imagen "
        "FROM stock s INNER JOIN catalogo c ON c.codigo = s.codigo "
        "LIMIT 1 OFFSET ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, randomOffset);
    const int resultado = sqlite3_step(stmt);

    if (resultado == SQLITE_ROW) {
        cargarCarta(stmt, carta);
    }

    sqlite3_finalize(stmt);
    return resultado == SQLITE_ROW;
}

// ==========================================================
// RECLAMACIÓN DE CARTA (DESDE STOCK HACIA INVENTARIO)
// NOTA: La transacción BEGIN / COMMIT la gestiona el comando (Daily/Drop/Pack)
// ==========================================================
bool StockDB::reclamarCartaAleatoria(const std::string& usuarioId, Carta& cartaObtenida) {
    sqlite3* db = database.getDB();
    if (!db || usuarioId.empty()) return false;

    // 1. Obtener una carta aleatoria del stock
    if (!obtenerCartaAleatoria(cartaObtenida)) {
        return false;
    }

    std::string codigoCarta = cartaObtenida.getCodigo();

    // 2. Eliminar SOLO UNA COPIA de la carta en el stock usando ROWID
    const char* sqlDel = "DELETE FROM stock WHERE rowid = (SELECT rowid FROM stock WHERE codigo = ? LIMIT 1);";
    sqlite3_stmt* stmtDel = nullptr;
    if (sqlite3_prepare_v2(db, sqlDel, -1, &stmtDel, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmtDel, 1, codigoCarta.c_str(), -1, SQLITE_TRANSIENT);

    bool borradoOk = (sqlite3_step(stmtDel) == SQLITE_DONE && sqlite3_changes(db) > 0);
    sqlite3_finalize(stmtDel);

    if (!borradoOk) {
        return false;
    }

    // 3. Insertar la carta en el inventario del usuario
    const char* sqlIns = "INSERT INTO inventario (usuario_id, codigo) VALUES (?, ?);";
    sqlite3_stmt* stmtIns = nullptr;
    if (sqlite3_prepare_v2(db, sqlIns, -1, &stmtIns, nullptr) != SQLITE_OK) {
        return false;
    }
    sqlite3_bind_text(stmtIns, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmtIns, 2, codigoCarta.c_str(), -1, SQLITE_TRANSIENT);

    bool insertOk = (sqlite3_step(stmtIns) == SQLITE_DONE && sqlite3_changes(db) > 0);
    sqlite3_finalize(stmtIns);

    return insertOk;
}

int StockDB::obtenerCantidadStock() {
    sqlite3* db = database.getDB();
    if (!db) return 0;

    const char* sql = "SELECT COUNT(*) FROM stock;";
    sqlite3_stmt* stmt = nullptr;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return 0;
    }

    int total = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        total = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return total;
}

bool StockDB::reclamarCartasMultiples(const std::string& usuarioId, int cantidad, std::vector<Carta>& destino) {
    sqlite3* db = database.getDB();
    if (!db || usuarioId.empty() || cantidad <= 0) return false;

    for (int i = 0; i < cantidad; ++i) {
        Carta cartaObtenida;
        if (!obtenerCartaAleatoria(cartaObtenida)) {
            return false; // Si el stock se queda sin cartas
        }

        std::string codigoCarta = cartaObtenida.getCodigo();

        // Eliminar del stock
        const char* sqlDel = "DELETE FROM stock WHERE rowid = (SELECT rowid FROM stock WHERE codigo = ? LIMIT 1);";
        sqlite3_stmt* stmtDel = nullptr;
        if (sqlite3_prepare_v2(db, sqlDel, -1, &stmtDel, nullptr) != SQLITE_OK) return false;
        sqlite3_bind_text(stmtDel, 1, codigoCarta.c_str(), -1, SQLITE_TRANSIENT);
        bool borradoOk = (sqlite3_step(stmtDel) == SQLITE_DONE && sqlite3_changes(db) > 0);
        sqlite3_finalize(stmtDel);

        if (!borradoOk) return false;

        // Insertar en inventario (con IGNORE para evitar que salte error si ya la tenía)
        const char* sqlIns = "INSERT OR IGNORE INTO inventario (usuario_id, codigo) VALUES (?, ?);";
        sqlite3_stmt* stmtIns = nullptr;
        if (sqlite3_prepare_v2(db, sqlIns, -1, &stmtIns, nullptr) != SQLITE_OK) return false;
        sqlite3_bind_text(stmtIns, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmtIns, 2, codigoCarta.c_str(), -1, SQLITE_TRANSIENT);
        bool insertOk = (sqlite3_step(stmtIns) == SQLITE_DONE);
        sqlite3_finalize(stmtIns);

        if (!insertOk) return false;

        destino.push_back(std::move(cartaObtenida));
    }
    return true;
}