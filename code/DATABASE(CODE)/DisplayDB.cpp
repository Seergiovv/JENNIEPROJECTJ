#include "DisplayDB.h"
#include <algorithm>
#include <cctype>
#include <iostream>

namespace {

std::string normalizarCodigo(std::string codigo) {
    while (!codigo.empty() && std::isspace(static_cast<unsigned char>(codigo.front()))) codigo.erase(codigo.begin());
    while (!codigo.empty() && std::isspace(static_cast<unsigned char>(codigo.back()))) codigo.pop_back();
    for (char& c : codigo) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return codigo;
}

std::string leerTexto(sqlite3_stmt* stmt, int col) {
    const unsigned char* txt = sqlite3_column_text(stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : "";
}

} // namespace

DisplayDB::DisplayDB(Database& db) : database(db) {}

void DisplayDB::crearTabla() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS display_perfil ("
        "discord_id TEXT PRIMARY KEY NOT NULL,"
        "slot_1 TEXT NOT NULL DEFAULT '',"
        "slot_2 TEXT NOT NULL DEFAULT '',"
        "slot_3 TEXT NOT NULL DEFAULT '',"
        "special_foto_url TEXT NOT NULL DEFAULT '',"
        "FOREIGN KEY (discord_id) REFERENCES jugadores(discord_id) ON DELETE CASCADE"
        ");";

    if (!database.SQLEjecution(sql)) {
        std::cerr << "[ERROR] No se pudo crear la tabla display_perfil.\n";
    }
}

bool DisplayDB::establecerCartaSlot(const std::string& discordId, int slot, const std::string& codigoRaw) {
    sqlite3* db = database.getDB();
    if (!db || discordId.empty() || slot < 1 || slot > 3) return false;

    const std::string codigo = normalizarCodigo(codigoRaw);
    if (codigo.empty()) return false;

    const char* sqlCheck =
        "SELECT 1 FROM inventario WHERE usuario_id = ? AND UPPER(codigo) = ? LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sqlCheck, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, codigo.c_str(), -1, SQLITE_TRANSIENT);
    const bool laTiene = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);

    if (!laTiene) return false;

    DisplayUsuario actual = obtenerDisplay(discordId);
    if (slot != 1 && normalizarCodigo(actual.slot1) == codigo) limpiarSlot(discordId, 1);
    if (slot != 2 && normalizarCodigo(actual.slot2) == codigo) limpiarSlot(discordId, 2);
    if (slot != 3 && normalizarCodigo(actual.slot3) == codigo) limpiarSlot(discordId, 3);

    const std::string colSlot = "slot_" + std::to_string(slot);
    const std::string sqlUpsert =
        "INSERT INTO display_perfil (discord_id, " + colSlot + ") VALUES (?, ?) "
        "ON CONFLICT(discord_id) DO UPDATE SET " + colSlot + " = excluded." + colSlot + ";";

    if (sqlite3_prepare_v2(db, sqlUpsert.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, codigo.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DisplayDB::limpiarSlot(const std::string& discordId, int slot) {
    sqlite3* db = database.getDB();
    if (!db || discordId.empty() || slot < 0 || slot > 4) return false;

    std::string sql;
    if (slot == 0) {
        sql = "UPDATE display_perfil SET slot_1 = '', slot_2 = '', slot_3 = '', special_foto_url = '' WHERE discord_id = ?;";
    } else if (slot == 4) {
        sql = "UPDATE display_perfil SET special_foto_url = '' WHERE discord_id = ?;";
    } else {
        sql = "UPDATE display_perfil SET slot_" + std::to_string(slot) + " = '' WHERE discord_id = ?;";
    }

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool DisplayDB::establecerSpecialFoto(const std::string& discordId, const std::string& urlFoto) {
    sqlite3* db = database.getDB();
    if (!db || discordId.empty()) return false;

    const char* sql =
        "INSERT INTO display_perfil (discord_id, special_foto_url) VALUES (?, ?) "
        "ON CONFLICT(discord_id) DO UPDATE SET special_foto_url = excluded.special_foto_url;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;
    sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, urlFoto.c_str(), -1, SQLITE_TRANSIENT);

    const bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

DisplayUsuario DisplayDB::obtenerDisplay(const std::string& discordId) {
    DisplayUsuario disp;
    sqlite3* db = database.getDB();
    if (!db || discordId.empty()) return disp;

    const char* sql =
        "SELECT slot_1, slot_2, slot_3, special_foto_url "
        "FROM display_perfil WHERE discord_id = ? LIMIT 1;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            disp.slot1 = leerTexto(stmt, 0);
            disp.slot2 = leerTexto(stmt, 1);
            disp.slot3 = leerTexto(stmt, 2);
            disp.specialFotoUrl = leerTexto(stmt, 3);
        }
        sqlite3_finalize(stmt);
    }
    return disp;
}

std::vector<Carta> DisplayDB::obtenerCartasDisplay(const std::string& discordId) {
    std::vector<Carta> resultado;
    sqlite3* db = database.getDB();
    if (!db || discordId.empty()) return resultado;

    DisplayUsuario disp = obtenerDisplay(discordId);
    const std::vector<std::string> slots = { disp.slot1, disp.slot2, disp.slot3 };

    const char* sql =
        "SELECT c.codigo, c.is_kpop, c.is_grupo, c.category, c.grupo, c.nombre_persona, "
        "c.era, c.indice, c.imagen, c.is_unique, c.is_secret "
        "FROM inventario i "
        "INNER JOIN catalogo c ON UPPER(c.codigo) = UPPER(i.codigo) "
        "WHERE i.usuario_id = ? AND UPPER(i.codigo) = UPPER(?) LIMIT 1;";

    for (int i = 0; i < 3; ++i) {
        if (slots[i].empty()) continue;

        sqlite3_stmt* stmt = nullptr;
        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, discordId.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, slots[i].c_str(), -1, SQLITE_TRANSIENT);

            if (sqlite3_step(stmt) == SQLITE_ROW) {
                Carta c;
                c.setCodigo(leerTexto(stmt, 0));
                c.setIsKpop(sqlite3_column_int(stmt, 1) == 1);
                c.setIsGrupo(sqlite3_column_int(stmt, 2) == 1);
                c.setCategory(leerTexto(stmt, 3));
                c.setEntidadPrincipal(leerTexto(stmt, 4));
                c.setArtista(leerTexto(stmt, 5));
                c.setEra(leerTexto(stmt, 6));
                c.setIndice(leerTexto(stmt, 7));
                c.setImagen(leerTexto(stmt, 8));
                c.setIsUnique(sqlite3_column_int(stmt, 9) == 1);
                c.setIsSecret(sqlite3_column_int(stmt, 10) == 1);
                resultado.push_back(std::move(c));
            } else {
                limpiarSlot(discordId, i + 1);
            }
            sqlite3_finalize(stmt);
        }
    }

    return resultado;
}