#include "CatalogoDB.h"
#include <iostream>
#include <string>

CatalogoDB::CatalogoDB(Database& db) : database(db) {}

namespace {

std::string leerTexto(sqlite3_stmt* stmt, int columna) {
    const auto* texto = sqlite3_column_text(stmt, columna);
    return texto != nullptr ? reinterpret_cast<const char*>(texto) : "";
}

void cargarCartaDesdeFila(sqlite3_stmt* stmt, Carta& carta) {
    carta.setCodigo(leerTexto(stmt, 0));
    carta.setIsKpop(sqlite3_column_int(stmt, 1) == 1);
    carta.setIsGrupo(sqlite3_column_int(stmt, 2) == 1);
    carta.setCategory(leerTexto(stmt, 3));
    carta.setEntidadPrincipal(leerTexto(stmt, 4));
    carta.setArtista(leerTexto(stmt, 5));
    carta.setEra(leerTexto(stmt, 6));
    carta.setIndice(leerTexto(stmt, 7));
    carta.setImagen(leerTexto(stmt, 8));
    carta.setIsUnique(sqlite3_column_int(stmt, 9) == 1);
    carta.setIsSecret(sqlite3_column_int(stmt, 10) == 1);
}

bool vincularTexto(sqlite3_stmt* stmt, int posicion, const std::string& valor) {
    if (valor.empty() || valor == "NULL") {
        return sqlite3_bind_null(stmt, posicion) == SQLITE_OK;
    }
    return sqlite3_bind_text(stmt, posicion, valor.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

bool columnaExiste(sqlite3* db, const std::string& tabla, const std::string& col) {
    std::string pragma = "PRAGMA table_info(" + tabla + ");";
    sqlite3_stmt* stmt = nullptr;
    bool existe = false;
    if (sqlite3_prepare_v2(db, pragma.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* nombre = sqlite3_column_text(stmt, 1);
            if (nombre && col == reinterpret_cast<const char*>(nombre)) {
                existe = true;
                break;
            }
        }
        sqlite3_finalize(stmt);
    }
    return existe;
}

bool ejecutarSQLDirecto(sqlite3* db, const std::string& sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "[SQLite CatalogoDB] Error ejecutando (" << sql << "): "
                  << (errMsg ? errMsg : sqlite3_errmsg(db)) << "\n";
        if (errMsg) sqlite3_free(errMsg);
        return false;
    }
    return true;
}

} // namespace

bool CatalogoDB::crearTabla() {
    sqlite3* db = database.getDB();
    if (!db) {
        std::cerr << "ERROR: La base de datos no está abierta.\n";
        return false;
    }

    const std::string crear =
        "CREATE TABLE IF NOT EXISTS catalogo ("
        "codigo TEXT PRIMARY KEY NOT NULL,"
        "is_kpop INTEGER NOT NULL DEFAULT 1,"
        "is_grupo INTEGER NOT NULL DEFAULT 0,"
        "category TEXT NOT NULL DEFAULT 'GROUP',"
        "grupo TEXT DEFAULT NULL,"
        "nombre_persona TEXT NOT NULL,"
        "era TEXT NOT NULL,"
        "indice TEXT NOT NULL DEFAULT '',"
        "imagen TEXT NOT NULL DEFAULT '',"
        "is_unique INTEGER NOT NULL DEFAULT 0,"
        "is_secret INTEGER NOT NULL DEFAULT 0"
        ");";

    if (!ejecutarSQLDirecto(db, crear)) return false;

    // Migración automática de columnas faltantes en tablas antiguas
    auto asegurarColumna = [&](const std::string& col, const std::string& def) {
        if (!columnaExiste(db, "catalogo", col)) {
            std::cout << "[MIGRACIÓN] Añadiendo columna '" << col << "' a catalogo...\n";
            ejecutarSQLDirecto(db, "ALTER TABLE catalogo ADD COLUMN " + col + " " + def + ";");
        }
    };

    asegurarColumna("category",  "TEXT NOT NULL DEFAULT 'GROUP'");
    asegurarColumna("is_unique", "INTEGER NOT NULL DEFAULT 0");
    asegurarColumna("is_secret", "INTEGER NOT NULL DEFAULT 0");

    // Verificación final: si por algún bloqueo de SQLite sigue sin tener is_unique, recreamos la tabla vacía
    if (!columnaExiste(db, "catalogo", "is_unique") || !columnaExiste(db, "catalogo", "is_secret")) {
        std::cout << "[MIGRACIÓN] Recreando tabla catalogo con el esquema v0.0.5...\n";
        ejecutarSQLDirecto(db, "DROP TABLE IF EXISTS catalogo;");
        if (!ejecutarSQLDirecto(db, crear)) return false;
    }

    ejecutarSQLDirecto(
        db,
        "CREATE INDEX IF NOT EXISTS idx_catalogo_busqueda ON catalogo(category, grupo, nombre_persona, era);"
    );

    std::cout << "Tabla catalogo v0.0.5 preparada correctamente.\n";
    return true;
}

bool CatalogoDB::guardarCarta(const Carta& carta) {
    sqlite3* db = database.getDB();
    if (!db) return false;

    if (carta.getCodigo().empty() || carta.getArtista().empty() || carta.getEra().empty()) {
        std::cerr << "ERROR: Faltan datos obligatorios de la carta para guardar en catalogo.\n";
        return false;
    }

    std::string entidad = carta.getEntidadPrincipal();
    if (entidad.empty() && carta.getCategoriaEnum() == CategoriaCarta::SOLOIST) {
        entidad = carta.getArtista();
    }

    const char* sql =
        "INSERT INTO catalogo (codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "ERROR preparando INSERT catalogo: " << sqlite3_errmsg(db) << '\n';
        return false;
    }

    bool correcto =
        sqlite3_bind_text(stmt, 1, carta.getCodigo().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_int(stmt, 2, carta.getIsKpop() ? 1 : 0) == SQLITE_OK &&
        sqlite3_bind_int(stmt, 3, carta.getIsGrupo() ? 1 : 0) == SQLITE_OK &&
        sqlite3_bind_text(stmt, 4, carta.getCategory().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        vincularTexto(stmt, 5, entidad) &&
        sqlite3_bind_text(stmt, 6, carta.getArtista().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_text(stmt, 7, carta.getEra().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_text(stmt, 8, carta.getIndice().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_text(stmt, 9, carta.getImagen().c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
        sqlite3_bind_int(stmt, 10, carta.getIsUnique() ? 1 : 0) == SQLITE_OK &&
        sqlite3_bind_int(stmt, 11, carta.getIsSecret() ? 1 : 0) == SQLITE_OK;

    if (correcto) {
        correcto = (sqlite3_step(stmt) == SQLITE_DONE);
    }

    if (!correcto) {
        std::cerr << "ERROR guardando carta en catalogo: " << sqlite3_errmsg(db) << '\n';
    }

    sqlite3_finalize(stmt);
    return correcto;
}

bool CatalogoDB::obtenerCarta(const std::string& codigo, Carta& carta) {
    sqlite3* db = database.getDB();
    if (!db || codigo.empty()) return false;

    const char* sql =
        "SELECT codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret "
        "FROM catalogo WHERE codigo = ? LIMIT 1;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, codigo.c_str(), -1, SQLITE_TRANSIENT);
    const int resultado = sqlite3_step(stmt);

    if (resultado == SQLITE_ROW) {
        cargarCartaDesdeFila(stmt, carta);
    }

    sqlite3_finalize(stmt);
    return resultado == SQLITE_ROW;
}

bool CatalogoDB::existeCarta(const std::string& codigo) {
    sqlite3* db = database.getDB();
    if (!db || codigo.empty()) return false;

    const char* sql = "SELECT 1 FROM catalogo WHERE codigo = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, codigo.c_str(), -1, SQLITE_TRANSIENT);
    const int resultado = sqlite3_step(stmt);

    sqlite3_finalize(stmt);
    return resultado == SQLITE_ROW;
}

std::vector<Carta> CatalogoDB::obtenerTodasLasCartas() {
    std::vector<Carta> cartas;
    sqlite3* db = database.getDB();
    if (!db) return cartas;

    const char* sql =
        "SELECT codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret "
        "FROM catalogo ORDER BY category, grupo, nombre_persona, era, indice;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return cartas;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Carta carta;
        cargarCartaDesdeFila(stmt, carta);
        cartas.push_back(carta);
    }

    sqlite3_finalize(stmt);
    return cartas;
}

std::vector<Carta> CatalogoDB::obtenerCartasPorCategoria(CategoriaCarta categoria) {
    std::vector<Carta> cartas;
    sqlite3* db = database.getDB();
    if (!db) return cartas;

    std::string catStr = Carta::categoriaAString(categoria);
    const char* sql =
        "SELECT codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret "
        "FROM catalogo WHERE UPPER(category) = ? ORDER BY grupo, nombre_persona, era, indice;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return cartas;

    sqlite3_bind_text(stmt, 1, catStr.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Carta carta;
        cargarCartaDesdeFila(stmt, carta);
        cartas.push_back(carta);
    }

    sqlite3_finalize(stmt);
    return cartas;
}

std::vector<Carta> CatalogoDB::obtenerCartasPorGrupo(const std::string& grupo) {
    std::vector<Carta> cartas;
    sqlite3* db = database.getDB();
    if (!db || grupo.empty()) return cartas;

    const char* sql =
        "SELECT codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret "
        "FROM catalogo WHERE grupo = ? ORDER BY nombre_persona, era, indice;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return cartas;

    sqlite3_bind_text(stmt, 1, grupo.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Carta carta;
        cargarCartaDesdeFila(stmt, carta);
        cartas.push_back(carta);
    }

    sqlite3_finalize(stmt);
    return cartas;
}

std::vector<Carta> CatalogoDB::obtenerCartasPorPersona(const std::string& nombrePersona) {
    std::vector<Carta> cartas;
    sqlite3* db = database.getDB();
    if (!db || nombrePersona.empty()) return cartas;

    const char* sql =
        "SELECT codigo, is_kpop, is_grupo, category, grupo, nombre_persona, era, indice, imagen, is_unique, is_secret "
        "FROM catalogo WHERE nombre_persona = ? ORDER BY era, indice;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return cartas;

    sqlite3_bind_text(stmt, 1, nombrePersona.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Carta carta;
        cargarCartaDesdeFila(stmt, carta);
        cartas.push_back(carta);
    }

    sqlite3_finalize(stmt);
    return cartas;
}

int CatalogoDB::obtenerCantidadCartas() {
    sqlite3* db = database.getDB();
    if (!db) return 0;

    const char* sql = "SELECT COUNT(*) FROM catalogo;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return 0;

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return cantidad;
}