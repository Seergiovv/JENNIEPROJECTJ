#include "JugadorDB.h"
#include <ctime>
#include <iostream>

namespace {

    bool prepararConsulta(
        sqlite3* db,
        const char* sql,
        sqlite3_stmt** stmt,
        const char* operacion
    ) {
        if (db == nullptr) {
            std::cerr << "[ERROR] " << operacion << ": la base de datos no está abierta.\n";
            return false;
        }

        const int resultado = sqlite3_prepare_v2(db, sql, -1, stmt, nullptr);
        if (resultado != SQLITE_OK) {
            std::cerr << "[ERROR] Preparando " << operacion << ": " << sqlite3_errmsg(db) << '\n';
            return false;
        }

        return true;
    }

    bool vincularDiscordId(
        sqlite3_stmt* stmt,
        int posicion,
        const std::string& discordId
    ) {
        return sqlite3_bind_text(stmt, posicion, discordId.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK;
    }

} // namespace

JugadorDB::JugadorDB(Database& db) : database(db) {}

void JugadorDB::crearTabla() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS jugadores ("
        "discord_id TEXT PRIMARY KEY NOT NULL,"
        "nombre TEXT NOT NULL,"
        "monedas INTEGER NOT NULL DEFAULT 5000,"
        "rubies INTEGER NOT NULL DEFAULT 0,"
        "fecha_creacion INTEGER NOT NULL DEFAULT 0,"
        "ultimo_drop INTEGER NOT NULL DEFAULT 0,"
        "ultimo_daily INTEGER NOT NULL DEFAULT 0,"
        "ultimo_pack INTEGER NOT NULL DEFAULT 0,"
        "ultimo_train INTEGER NOT NULL DEFAULT 0,"
        "ultimo_performance INTEGER NOT NULL DEFAULT 0,"
        "ultimo_comeback INTEGER NOT NULL DEFAULT 0,"
        "cooldown_daily INTEGER NOT NULL DEFAULT 86400,"
        "cooldown_pack INTEGER NOT NULL DEFAULT 28800,"
        "badges_mask INTEGER NOT NULL DEFAULT 0,"
        "mision_diaria_id INTEGER NOT NULL DEFAULT 0,"
        "mision_completada INTEGER NOT NULL DEFAULT 0,"
        "mini_boxes INTEGER NOT NULL DEFAULT 0,"
        "special_boxes INTEGER NOT NULL DEFAULT 0,"
        "empowered_boxes INTEGER NOT NULL DEFAULT 0,"
        "chest INTEGER NOT NULL DEFAULT 0,"
        "ultimo_trivdrop INTEGER NOT NULL DEFAULT 0,"
        "cooldown_trivdrop INTEGER NOT NULL DEFAULT 3600,"
        "fans INTEGER NOT NULL DEFAULT 0,"
        "trades_realizados INTEGER NOT NULL DEFAULT 0,"
        "logros_desbloqueados INTEGER NOT NULL DEFAULT 0,"
        "nivel INTEGER NOT NULL DEFAULT 0"
        ");";

    if (!database.SQLEjecution(sql)) {
        std::cerr << "No se pudo crear la tabla jugadores.\n";
    }

    // MIGRACIONES EXISTENTES Y NUEVAS (v0.0.5)
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN mini_boxes INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN special_boxes INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN empowered_boxes INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN ultimo_train INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN ultimo_performance INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN ultimo_comeback INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN chest INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN ultimo_trivdrop INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN cooldown_trivdrop INTEGER NOT NULL DEFAULT 3600;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN fans INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN trades_realizados INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN logros_desbloqueados INTEGER NOT NULL DEFAULT 0;");
    database.SQLEjecution("ALTER TABLE jugadores ADD COLUMN nivel INTEGER NOT NULL DEFAULT 0;");

    // Índice para leaderboards rápidos por Fans
    database.SQLEjecution("CREATE INDEX IF NOT EXISTS idx_jugadores_fans ON jugadores(fans DESC);");

    // Tabla de recompensas de nivel reclamadas por jugador
    crearTablaRecompensasNivel();
}

bool JugadorDB::existeJugador(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT 1 FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "comprobación del jugador")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    const int resultado = sqlite3_step(stmt);
    const bool existe = (resultado == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return existe;
}

bool JugadorDB::crearJugador(const std::string& discordId, const std::string& nombre) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "INSERT INTO jugadores (discord_id, nombre, monedas, rubies, fecha_creacion) "
        "VALUES (?, ?, 5000, 0, ?);";

    if (!prepararConsulta(db, sql, &stmt, "creación del jugador")) return false;

    const sqlite3_int64 ahora = static_cast<sqlite3_int64>(std::time(nullptr));

    bool ok = vincularDiscordId(stmt, 1, discordId) &&
              sqlite3_bind_text(stmt, 2, nombre.c_str(), -1, SQLITE_TRANSIENT) == SQLITE_OK &&
              sqlite3_bind_int64(stmt, 3, ahora) == SQLITE_OK;

    if (!ok) {
        sqlite3_finalize(stmt);
        return false;
    }

    const int resultado = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return resultado == SQLITE_DONE;
}

// ==========================================
// GESTIÓN DE MONEDAS Y RUBÍES
// ==========================================

int JugadorDB::obtenerDinero(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT monedas FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura de monedas")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int monedas = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        monedas = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return monedas;
}

bool JugadorDB::añadirDinero(const std::string& discordId, int cantidad) {
    if (cantidad < 0) return false;

    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET monedas = monedas + ? WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "añadir monedas")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

bool JugadorDB::restarDinero(const std::string& discordId, int cantidad) {
    if (cantidad <= 0) return false;

    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET monedas = monedas - ? WHERE discord_id = ? AND monedas >= ?;";

    if (!prepararConsulta(db, sql, &stmt, "restar monedas")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK ||
        !vincularDiscordId(stmt, 2, discordId) ||
        sqlite3_bind_int(stmt, 3, cantidad) != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

int JugadorDB::obtenerRubies(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT rubies FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura de rubies")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int rubies = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        rubies = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return rubies;
}

bool JugadorDB::añadirRubies(const std::string& discordId, int cantidad) {
    if (cantidad < 0) return false;

    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET rubies = rubies + ? WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "añadir rubies")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

bool JugadorDB::restarRubies(const std::string& discordId, int cantidad) {
    if (cantidad <= 0) return false;

    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET rubies = rubies - ? WHERE discord_id = ? AND rubies >= ?;";

    if (!prepararConsulta(db, sql, &stmt, "restar rubies")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK ||
        !vincularDiscordId(stmt, 2, discordId) ||
        sqlite3_bind_int(stmt, 3, cantidad) != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// ==========================================
// ESTADÍSTICAS Y TIEMPO (v0.0.5)
// ==========================================

long long JugadorDB::obtenerFechaCreacion(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT fecha_creacion FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura fecha creacion")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    long long ts = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        ts = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return ts;
}

StatsJugador JugadorDB::obtenerStatsJugador(const std::string& discordId) {
    StatsJugador stats;
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    stats.etiquetaFama = Fan::obtenerEtiquetaFama(stats.nivel);

    const char* sql =
        "SELECT fecha_creacion, fans, trades_realizados, logros_desbloqueados, "
        "(SELECT COUNT(*) + 1 FROM jugadores j2 WHERE j2.fans > j1.fans) AS rank_fans "
        "FROM jugadores j1 WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura stats jugador")) return stats;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return stats;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        stats.fechaCreacion = sqlite3_column_int64(stmt, 0);
        stats.fans = sqlite3_column_int(stmt, 1);
        stats.tradesRealizados = sqlite3_column_int(stmt, 2);
        stats.logrosDesbloqueados = sqlite3_column_int(stmt, 3);
        stats.rankingGlobal = sqlite3_column_int(stmt, 4);
    }

    sqlite3_finalize(stmt);
    return stats;
}

int JugadorDB::obtenerFans(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT fans FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura fans")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    int val = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return val;
}

bool JugadorDB::añadirFans(const std::string& discordId, int cantidad) {
    if (cantidad <= 0) return false;
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET fans = fans + ? WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "añadir fans")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

int JugadorDB::obtenerTradesRealizados(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT trades_realizados FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura trades")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    int val = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return val;
}

bool JugadorDB::incrementarTrades(const std::string& discordId, int cantidad) {
    if (cantidad <= 0) return false;
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET trades_realizados = trades_realizados + ? WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "incrementar trades")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

int JugadorDB::obtenerLogrosDesbloqueados(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT logros_desbloqueados FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura logros")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    int val = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return val;
}

bool JugadorDB::actualizarLogrosDesbloqueados(const std::string& discordId, int total) {
    if (total < 0) return false;
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET logros_desbloqueados = ? WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "actualizar logros")) return false;
    if (sqlite3_bind_int(stmt, 1, total) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// ==========================================
// COOLDOWNS
// ==========================================

long long JugadorDB::obtenerUltimoDaily(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_daily FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo daily")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    long long ts = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        ts = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return ts;
}

long long JugadorDB::obtenerCooldownDaily(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT cooldown_daily FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura cooldown daily")) return 86400;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 86400;
    }

    long long cooldown = 86400;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cooldown = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cooldown;
}

bool JugadorDB::intentarReclamarDaily(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "UPDATE jugadores "
        "SET ultimo_daily = CAST(strftime('%s','now') AS INTEGER) "
        "WHERE discord_id = ? "
        "AND COALESCE(ultimo_daily, 0) <= CAST(strftime('%s','now') AS INTEGER) - cooldown_daily;";

    if (!prepararConsulta(db, sql, &stmt, "reclamación daily")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

long long JugadorDB::obtenerUltimoDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_drop FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo drop")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    long long ts = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        ts = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_drop = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo drop")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

long long JugadorDB::obtenerUltimoPack(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_pack FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo pack")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    long long ts = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        ts = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoPack(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_pack = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo pack")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

long long JugadorDB::obtenerCooldownPack(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT cooldown_pack FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura cooldown pack")) return 28800;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 28800;
    }

    long long cooldown = 28800;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cooldown = sqlite3_column_int64(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cooldown;
}

bool JugadorDB::intentarReclamarPack(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "UPDATE jugadores "
        "SET ultimo_pack = CAST(strftime('%s','now') AS INTEGER) "
        "WHERE discord_id = ? "
        "AND COALESCE(ultimo_pack, 0) <= CAST(strftime('%s','now') AS INTEGER) - cooldown_pack;";

    if (!prepararConsulta(db, sql, &stmt, "reclamación pack")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// --- TRAIN ---
long long JugadorDB::obtenerUltimoTrain(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_train FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo train")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    long long ts = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int64(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoTrain(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_train = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo train")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return false; }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// --- PERFORMANCE ---
long long JugadorDB::obtenerUltimoPerformance(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_performance FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo performance")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    long long ts = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int64(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoPerformance(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_performance = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo performance")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return false; }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// --- COMEBACK ---
long long JugadorDB::obtenerUltimoComeback(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_comeback FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo comeback")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    long long ts = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int64(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoComeback(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_comeback = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo comeback")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return false; }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// ==========================================
// GESTIÓN DE BOXES (Mini, Special, Empowered)
// ==========================================

int JugadorDB::obtenerMiniBoxes(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT mini_boxes FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura mini_boxes")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cantidad;
}

int JugadorDB::obtenerSpecialBoxes(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT special_boxes FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura special_boxes")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cantidad;
}

int JugadorDB::obtenerEmpoweredBoxes(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT empowered_boxes FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura empowered_boxes")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cantidad;
}

bool JugadorDB::modificarMiniBoxes(const std::string& discordId, int cantidad) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET mini_boxes = MAX(0, mini_boxes + ?) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "modificar mini_boxes")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

bool JugadorDB::modificarSpecialBoxes(const std::string& discordId, int cantidad) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET special_boxes = MAX(0, special_boxes + ?) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "modificar special_boxes")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

bool JugadorDB::modificarEmpoweredBoxes(const std::string& discordId, int cantidad) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET empowered_boxes = MAX(0, empowered_boxes + ?) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "modificar empowered_boxes")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

int JugadorDB::obtenerChest(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT chest FROM jugadores WHERE discord_id = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "lectura chest")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return 0;
    }

    int cantidad = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        cantidad = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return cantidad;
}

bool JugadorDB::modificarChest(const std::string& discordId, int cantidad) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET chest = MAX(0, chest + ?) WHERE discord_id = ?;";

    if (!prepararConsulta(db, sql, &stmt, "modificar chest")) return false;
    if (sqlite3_bind_int(stmt, 1, cantidad) != SQLITE_OK || !vincularDiscordId(stmt, 2, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

// --- TRIVIA DROP ---
long long JugadorDB::obtenerUltimoTriviaDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT ultimo_trivdrop FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura ultimo triviadrop")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }
    long long ts = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int64(stmt, 0) : 0;
    sqlite3_finalize(stmt);
    return ts;
}

bool JugadorDB::actualizarUltimoTriviaDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET ultimo_trivdrop = CAST(strftime('%s','now') AS INTEGER) WHERE discord_id = ?;";
    if (!prepararConsulta(db, sql, &stmt, "actualización ultimo triviadrop")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return false; }
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

long long JugadorDB::obtenerCooldownTriviaDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT cooldown_trivdrop FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura cooldown triviadrop")) return 3600;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 3600; }
    long long cooldown = (sqlite3_step(stmt) == SQLITE_ROW) ? sqlite3_column_int64(stmt, 0) : 3600;
    sqlite3_finalize(stmt);
    return cooldown;
}

bool JugadorDB::intentarReclamarTriviaDrop(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;

    const char* sql =
        "UPDATE jugadores "
        "SET ultimo_trivdrop = CAST(strftime('%s','now') AS INTEGER) "
        "WHERE discord_id = ? "
        "AND COALESCE(ultimo_trivdrop, 0) <= CAST(strftime('%s','now') AS INTEGER) - cooldown_trivdrop;";

    if (!prepararConsulta(db, sql, &stmt, "reclamación triviadrop")) return false;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return false;
    }

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

int JugadorDB::obtenerNivel(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT fans, nivel FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura nivel")) return 0;
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return 0; }

    int nivel = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        int fans = sqlite3_column_int(stmt, 0);
        int nivelDb = sqlite3_column_int(stmt, 1);
        Fan f(fans, nivelDb);
        nivel = f.getNivel();
    }
    sqlite3_finalize(stmt);
    return nivel;
}

Fan JugadorDB::obtenerObjetoFan(const std::string& discordId) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT fans, nivel FROM jugadores WHERE discord_id = ? LIMIT 1;";
    if (!prepararConsulta(db, sql, &stmt, "lectura objeto fan")) return Fan(0, 0);
    if (!vincularDiscordId(stmt, 1, discordId)) { sqlite3_finalize(stmt); return Fan(0, 0); }

    Fan fanObj(0, 0);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        fanObj = Fan(sqlite3_column_int(stmt, 0), sqlite3_column_int(stmt, 1));
    }
    sqlite3_finalize(stmt);
    return fanObj;
}

ResultadoGananciaFans JugadorDB::ganarFans(const std::string& discordId, int cantidad) {
    ResultadoGananciaFans res;
    if (cantidad <= 0) {
        Fan actual = obtenerObjetoFan(discordId);
        res.fansTotales = actual.getFans();
        res.nivelAnterior = actual.getNivel();
        res.nivelActual = actual.getNivel();
        res.fansEnNivelActual = actual.fansDentroDeNivel();
        res.fansNecesariosSiguienteNivel = actual.fansRequeridosTramoActual();
        res.etiquetaFama = actual.getEtiquetaFama();
        return res;
    }

    Fan actual = obtenerObjetoFan(discordId);
    res = actual.sumarFans(cantidad);

    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE jugadores SET fans = ?, nivel = ? WHERE discord_id = ?;";
    if (prepararConsulta(db, sql, &stmt, "actualizar fans y nivel")) {
        if (sqlite3_bind_int(stmt, 1, res.fansTotales) == SQLITE_OK &&
            sqlite3_bind_int(stmt, 2, res.nivelActual) == SQLITE_OK &&
            vincularDiscordId(stmt, 3, discordId)) {
            sqlite3_step(stmt);
        }
        sqlite3_finalize(stmt);
    }

    return res;
}

void JugadorDB::crearTablaRecompensasNivel() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS recompensas_nivel_reclamadas ("
        "discord_id TEXT NOT NULL,"
        "nivel INTEGER NOT NULL,"
        "fecha_reclamo INTEGER NOT NULL DEFAULT 0,"
        "PRIMARY KEY (discord_id, nivel),"
        "FOREIGN KEY (discord_id) REFERENCES jugadores(discord_id) ON DELETE CASCADE"
        ");";

    if (!database.SQLEjecution(sql)) {
        std::cerr << "[ERROR] No se pudo crear la tabla recompensas_nivel_reclamadas.\n";
    }
}

bool JugadorDB::haReclamadoNivel(const std::string& discordId, int nivel) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT 1 FROM recompensas_nivel_reclamadas WHERE discord_id = ? AND nivel = ? LIMIT 1;";

    if (!prepararConsulta(db, sql, &stmt, "comprobar nivel reclamado")) return false;
    if (!vincularDiscordId(stmt, 1, discordId) || sqlite3_bind_int(stmt, 2, nivel) != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return false;
    }

    const bool reclamado = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return reclamado;
}

bool JugadorDB::marcarNivelReclamado(const std::string& discordId, int nivel) {
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "INSERT OR IGNORE INTO recompensas_nivel_reclamadas (discord_id, nivel, fecha_reclamo) "
        "VALUES (?, ?, CAST(strftime('%s','now') AS INTEGER));";

    if (!prepararConsulta(db, sql, &stmt, "marcar nivel reclamado")) return false;
    if (!vincularDiscordId(stmt, 1, discordId) || sqlite3_bind_int(stmt, 2, nivel) != SQLITE_OK) {
        sqlite3_finalize(stmt);
        return false;
    }

    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE && sqlite3_changes(db) == 1);
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<int> JugadorDB::obtenerNivelesReclamados(const std::string& discordId) {
    std::vector<int> niveles;
    sqlite3* db = database.getDB();
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT nivel FROM recompensas_nivel_reclamadas WHERE discord_id = ? ORDER BY nivel ASC;";

    if (!prepararConsulta(db, sql, &stmt, "lectura niveles reclamados")) return niveles;
    if (!vincularDiscordId(stmt, 1, discordId)) {
        sqlite3_finalize(stmt);
        return niveles;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        niveles.push_back(sqlite3_column_int(stmt, 0));
    }
    sqlite3_finalize(stmt);
    return niveles;
}