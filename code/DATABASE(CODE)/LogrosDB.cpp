#include "LogrosDB.h"
#include <iostream>
#include <sqlite3.h>

LogrosDB::LogrosDB(Database& db) : database(db) {}

bool LogrosDB::crearTablas() {
    sqlite3* db = database.getDB();
    if (!db) return false;

    const char* sqlLogros =
        "CREATE TABLE IF NOT EXISTS catalogo_logros ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "nombre TEXT NOT NULL,"
        "descripcion TEXT NOT NULL,"
        "tipo_meta TEXT NOT NULL,"
        "meta_valor INTEGER NOT NULL,"
        "recompensa_jcoins INTEGER NOT NULL DEFAULT 0,"
        "recompensa_rubies INTEGER NOT NULL DEFAULT 0"
        ");";

    const char* sqlProgreso =
        "CREATE TABLE IF NOT EXISTS jugadores_logros ("
        "discord_id TEXT NOT NULL,"
        "logro_id INTEGER NOT NULL,"
        "reclamado INTEGER NOT NULL DEFAULT 1,"
        "PRIMARY KEY (discord_id, logro_id),"
        "FOREIGN KEY (logro_id) REFERENCES catalogo_logros(id) ON DELETE CASCADE"
        ");";

    if (!database.SQLEjecution(sqlLogros) || !database.SQLEjecution(sqlProgreso)) {
        return false;
    }

    return inicializarLogrosBase();
}

bool LogrosDB::inicializarLogrosBase() {
    const char* sql =
        "INSERT OR IGNORE INTO catalogo_logros (id, nombre, descripcion, tipo_meta, meta_valor, recompensa_jcoins, recompensa_rubies) VALUES "
        "(1, 'JENNIE EXPERIENCE', 'Inicia tu aventura en el bot.', 'start', 1, 1000, 1),"
        "(2, 'Coleccionista en Ruta', 'Reúne 50 cartas en tu inventario.', 'cartas_total', 50, 2500, 3),"
        "(3, 'Maestro de Colección', 'Reúne 150 cartas en tu inventario.', 'cartas_total', 150, 5000, 5);";

    return database.SQLEjecution(sql);
}

std::vector<InfoLogro> LogrosDB::obtenerTodosLosLogros() {
    std::vector<InfoLogro> lista;
    sqlite3* db = database.getDB();
    if (!db) return lista;

    const char* sql =
        "SELECT id, nombre, descripcion, tipo_meta, meta_valor, recompensa_jcoins, recompensa_rubies "
        "FROM catalogo_logros ORDER BY id ASC;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return lista;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        InfoLogro l;
        l.id = sqlite3_column_int(stmt, 0);

        const unsigned char* nom = sqlite3_column_text(stmt, 1);
        const unsigned char* desc = sqlite3_column_text(stmt, 2);
        const unsigned char* tipo = sqlite3_column_text(stmt, 3);

        l.nombre = nom ? reinterpret_cast<const char*>(nom) : "Logro";
        l.descripcion = desc ? reinterpret_cast<const char*>(desc) : "";
        l.tipoMeta = tipo ? reinterpret_cast<const char*>(tipo) : "start";
        l.metaValor = sqlite3_column_int(stmt, 4);
        l.recompensaJcoins = sqlite3_column_int(stmt, 5);
        l.recompensaRubies = sqlite3_column_int(stmt, 6);

        lista.push_back(std::move(l));
    }

    sqlite3_finalize(stmt);
    return lista;
}

int LogrosDB::obtenerProgresoLogro(
    const std::string& discordId,
    const InfoLogro& logro,
    JugadorDB& jugadorDB,
    InventarioDB& inventarioDB
) {
    if (logro.tipoMeta == "start") {
        return jugadorDB.existeJugador(discordId) ? 1 : 0;
    }
    if (logro.tipoMeta == "cartas_total") {
        return inventarioDB.obtenerCantidadCartas(discordId);
    }
    if (logro.tipoMeta == "jcoins") {
        return jugadorDB.obtenerDinero(discordId);
    }
    if (logro.tipoMeta == "rubies") {
        return jugadorDB.obtenerRubies(discordId);
    }
    return 0;
}

int LogrosDB::obtenerCantidadLogrosReclamados(const std::string& discordId) {
    sqlite3* db = database.getDB();
    if (!db || discordId.empty()) return 0;

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT COUNT(*) FROM jugadores_logros WHERE discord_id = ? AND reclamado = 1;";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return 0;

    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    int total = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        total = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return total;
}

bool LogrosDB::estaReclamado(const std::string& discordId, int logroId) {
    sqlite3* db = database.getDB();
    if (!db || discordId.empty()) return false;

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT 1 FROM jugadores_logros WHERE discord_id = ? AND logro_id = ? LIMIT 1;";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, logroId);

    bool reclamado = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return reclamado;
}

bool LogrosDB::reclamarLogro(const std::string& discordId, int logroId, JugadorDB& jugadorDB) {
    if (estaReclamado(discordId, logroId)) return false;

    sqlite3* db = database.getDB();
    if (!db) return false;

    sqlite3_stmt* stmt = nullptr;
    const char* sqlSelect = "SELECT recompensa_jcoins, recompensa_rubies FROM catalogo_logros WHERE id = ? LIMIT 1;";
    if (sqlite3_prepare_v2(db, sqlSelect, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, logroId);

    int jcoins = 0;
    int rubies = 0;
    bool existe = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        existe = true;
        jcoins = sqlite3_column_int(stmt, 0);
        rubies = sqlite3_column_int(stmt, 1);
    }
    sqlite3_finalize(stmt);

    if (!existe) return false;

    const char* sqlInsert = "INSERT OR IGNORE INTO jugadores_logros (discord_id, logro_id, reclamado) VALUES (?, ?, 1);";
    if (sqlite3_prepare_v2(db, sqlInsert, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, logroId);

    bool insertOk = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) > 0);
    sqlite3_finalize(stmt);

    if (!insertOk) return false;

    if (jcoins > 0) jugadorDB.añadirDinero(discordId, jcoins);
    if (rubies > 0) jugadorDB.añadirRubies(discordId, rubies);

    return true;
}