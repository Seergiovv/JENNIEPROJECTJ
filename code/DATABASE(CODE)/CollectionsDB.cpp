#include "CollectionsDB.h"
#include <sqlite3.h>
#include <algorithm>
#include <cctype>
#include <iostream>

namespace {
    std::string textoCol(sqlite3_stmt* stmt, int col) {
        const unsigned char* val = sqlite3_column_text(stmt, col);
        return val ? reinterpret_cast<const char*>(val) : "";
    }

    // Normaliza tildes (Rosé -> rose), espacios y mayúsculas para comparar nombres de idol
    std::string normalizarIdol(const std::string& texto) {
        std::string out;
        for (size_t i = 0; i < texto.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(texto[i]);
            if (c == 0xC3 && i + 1 < texto.size()) {
                unsigned char n = static_cast<unsigned char>(texto[i + 1]);
                if (n == 0xA9 || n == 0x89 || n == 0xA8 || n == 0x88) { out += 'e'; ++i; continue; }
                if (n == 0xA1 || n == 0x81) { out += 'a'; ++i; continue; }
                if (n == 0xAD || n == 0x8D) { out += 'i'; ++i; continue; }
                if (n == 0xB3 || n == 0x93) { out += 'o'; ++i; continue; }
                if (n == 0xBA || n == 0x9A) { out += 'u'; ++i; continue; }
            }
            if (std::isspace(c) || c == '_' || c == '-') continue;
            out += static_cast<char>(std::tolower(c));
        }
        return out;
    }
} // namespace

CollectionsDB::CollectionsDB(Database& db) : database(db) {
    crearTablas();
}

bool CollectionsDB::crearTablas() {
    sqlite3* db = database.getDB();
    if (!db) return false;

    const char* sqlGrupos =
        "CREATE TABLE IF NOT EXISTS collection_grupos ("
        "collection_id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "TIPO TEXT, "
        "GRUPO TEXT, "
        "SEPARATOR1 TEXT, "
        "SEPARATOR2 TEXT, "
        "ERA TEXT, "
        "groupal TEXT"
        ");";

    const char* sqlIdols =
        "CREATE TABLE IF NOT EXISTS collection_grupos_idols ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "collection_id INTEGER, "
        "idol TEXT, "
        "FOREIGN KEY(collection_id) REFERENCES collection_grupos(collection_id)"
        ");";

    char* err = nullptr;
    if (sqlite3_exec(db, sqlGrupos, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[CollectionsDB] Error tabla grupos: " << err << '\n';
        sqlite3_free(err);
        return false;
    }
    if (sqlite3_exec(db, sqlIdols, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[CollectionsDB] Error tabla idols: " << err << '\n';
        sqlite3_free(err);
        return false;
    }

    sqlite3_exec(db, "CREATE INDEX IF NOT EXISTS idx_cg_tipo_grupo ON collection_grupos(TIPO, GRUPO);", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "CREATE INDEX IF NOT EXISTS idx_cgi_col_id ON collection_grupos_idols(collection_id);", nullptr, nullptr, nullptr);
    return true;
}

bool CollectionsDB::verificarCatalogo() {
    sqlite3* db = database.getDB();
    if (!db) return false;

    const char* sql = "SELECT COUNT(*) FROM collection_grupos;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    int total = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        total = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    std::cout << "✅ CollectionsDB listo (" << total << " eras registradas manualmente).\n";
    return true;
}

std::vector<std::string> CollectionsDB::obtenerEntidadesPorTipo(const std::string& tipo) {
    std::vector<std::string> lista;
    sqlite3* db = database.getDB();
    if (!db) return lista;

    const char* sql =
        "SELECT DISTINCT TRIM(REPLACE(REPLACE(COALESCE(GRUPO, ''), char(10), ''), char(13), '')) "
        "FROM collection_grupos "
        "WHERE LOWER(TRIM(REPLACE(REPLACE(COALESCE(TIPO, ''), char(10), ''), char(13), ''))) = LOWER(TRIM(?)) "
        "ORDER BY 1 COLLATE NOCASE ASC;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, tipo.c_str(), -1, SQLITE_TRANSIENT);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            std::string nombre = textoCol(stmt, 0);
            if (!nombre.empty()) lista.push_back(std::move(nombre));
        }
        sqlite3_finalize(stmt);
    }
    return lista;
}

std::vector<EraProgreso> CollectionsDB::obtenerProgresoEntidad(
    const std::string& usuarioId,
    const std::string& entidad
) {
    std::vector<EraProgreso> resultado;
    sqlite3* db = database.getDB();
    if (!db) return resultado;

    const char* sqlEras =
        "SELECT "
        "  collection_id, "
        "  TRIM(REPLACE(REPLACE(COALESCE(TIPO, ''), char(10), ''), char(13), '')), "
        "  TRIM(REPLACE(REPLACE(COALESCE(GRUPO, ''), char(10), ''), char(13), '')), "
        "  TRIM(REPLACE(REPLACE(COALESCE(ERA, ''), char(10), ''), char(13), '')), "
        "  TRIM(REPLACE(REPLACE(COALESCE(groupal, ''), char(10), ''), char(13), '')) "
        "FROM collection_grupos "
        "WHERE LOWER(TRIM(REPLACE(REPLACE(COALESCE(GRUPO, ''), char(10), ''), char(13), ''))) = LOWER(TRIM(?)) "
        "ORDER BY collection_id ASC;";

    sqlite3_stmt* stmtEras = nullptr;
    if (sqlite3_prepare_v2(db, sqlEras, -1, &stmtEras, nullptr) != SQLITE_OK) {
        std::cerr << "[CollectionsDB] Error SQL eras: " << sqlite3_errmsg(db) << '\n';
        return resultado;
    }

    sqlite3_bind_text(stmtEras, 1, entidad.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmtEras) == SQLITE_ROW) {
        EraProgreso era;
        era.collectionId = sqlite3_column_int(stmtEras, 0);
        era.tipo         = textoCol(stmtEras, 1);
        era.grupo        = textoCol(stmtEras, 2);
        era.era          = textoCol(stmtEras, 3);
        era.specialImage = textoCol(stmtEras, 4);
        resultado.push_back(std::move(era));
    }
    sqlite3_finalize(stmtEras);

    std::cout << "[DEBUG Collections] Entidad='" << entidad
              << "' -> Eras encontradas=" << resultado.size() << '\n';

    const char* sqlIdols =
        "SELECT TRIM(REPLACE(REPLACE(COALESCE(idol, ''), char(10), ''), char(13), '')) "
        "FROM collection_grupos_idols WHERE collection_id = ? ORDER BY id ASC;";

    const char* sqlCartasUsuario =
        "SELECT DISTINCT TRIM(REPLACE(REPLACE(COALESCE(c.nombre_persona, ''), char(10), ''), char(13), '')) "
        "FROM inventario i "
        "INNER JOIN catalogo c ON c.codigo = i.codigo "
        "WHERE i.usuario_id = ? AND c.collection_id = ?;";

    for (auto& era : resultado) {
        std::vector<std::string> poseidosNorm;

        sqlite3_stmt* stmtUser = nullptr;
        if (sqlite3_prepare_v2(db, sqlCartasUsuario, -1, &stmtUser, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmtUser, 1, usuarioId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmtUser, 2, era.collectionId);
            while (sqlite3_step(stmtUser) == SQLITE_ROW) {
                poseidosNorm.push_back(normalizarIdol(textoCol(stmtUser, 0)));
            }
            sqlite3_finalize(stmtUser);
        }

        sqlite3_stmt* stmtIdol = nullptr;
        if (sqlite3_prepare_v2(db, sqlIdols, -1, &stmtIdol, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmtIdol, 1, era.collectionId);
            while (sqlite3_step(stmtIdol) == SQLITE_ROW) {
                std::string nombre = textoCol(stmtIdol, 0);
                if (nombre.empty()) continue;
                std::string norm = normalizarIdol(nombre);

                IdolProgreso ip;
                ip.nombre = (norm == "rose") ? "Rosé" : nombre;
                ip.obtenido = std::find(poseidosNorm.begin(), poseidosNorm.end(), norm) != poseidosNorm.end();
                era.idols.push_back(std::move(ip));
            }
            sqlite3_finalize(stmtIdol);
        }

        std::cout << "[DEBUG Collections] Era='" << era.era << "' (id=" << era.collectionId
                  << ") -> idols_configurados=" << era.idols.size()
                  << ", cartas_usuario_con_ese_id=" << poseidosNorm.size() << '\n';
    }

    return resultado;
}

std::vector<EraProgreso> CollectionsDB::obtenerErasCompletadas(const std::string& usuarioId) {
    std::vector<EraProgreso> completadas;
    for (const std::string& tipo : { "grupo", "solista", "evento" }) {
        for (const std::string& entidad : obtenerEntidadesPorTipo(tipo)) {
            for (auto& era : obtenerProgresoEntidad(usuarioId, entidad)) {
                if (era.completada()) {
                    completadas.push_back(std::move(era));
                }
            }
        }
    }
    return completadas;
}

ResumenColeccionesUsuario CollectionsDB::obtenerResumenUsuario(const std::string& usuarioId) {
    ResumenColeccionesUsuario res;
    for (const std::string& tipo : { "grupo", "solista", "evento" }) {
        for (const std::string& entidad : obtenerEntidadesPorTipo(tipo)) {
            for (const auto& era : obtenerProgresoEntidad(usuarioId, entidad)) {
                res.totalEras++;
                if (era.completada()) res.erasCompletadas++;
                res.totalIdols += era.totalIdols();
                res.idolsConseguidos += era.conseguidos();
            }
        }
    }
    return res;
}