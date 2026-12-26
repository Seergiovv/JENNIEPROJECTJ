#include "RankingDB.h"
#include <algorithm>
#include <cctype>
#include <iostream>

namespace {

std::string normalizarFiltro(std::string texto) {
    while (!texto.empty() && std::isspace(static_cast<unsigned char>(texto.front()))) texto.erase(texto.begin());
    while (!texto.empty() && std::isspace(static_cast<unsigned char>(texto.back()))) texto.pop_back();

    for (char& c : texto) {
        if (c == ' ') c = '_';
        else c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return texto;
}

std::string leerTexto(sqlite3_stmt* stmt, int col) {
    const unsigned char* txt = sqlite3_column_text(stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : "";
}

} // namespace

RankingDB::RankingDB(Database& db) : database(db) {}

void RankingDB::crearIndices() {
    database.SQLEjecution("CREATE INDEX IF NOT EXISTS idx_jugadores_monedas ON jugadores(monedas DESC);");
    database.SQLEjecution("CREATE INDEX IF NOT EXISTS idx_jugadores_rubies ON jugadores(rubies DESC);");
    database.SQLEjecution("CREATE INDEX IF NOT EXISTS idx_jugadores_fans ON jugadores(fans DESC);");
    database.SQLEjecution("CREATE INDEX IF NOT EXISTS idx_inventario_usuario_codigo ON inventario(usuario_id, codigo);");
}

ResultadoRanking RankingDB::obtenerLeaderboardGlobal(
    TipoLeaderboard tipo,
    const std::string& discordIdConsultante,
    int limite
) {
    ResultadoRanking resultado;
    sqlite3* db = database.getDB();
    if (!db) return resultado;

    std::string columna;
    switch (tipo) {
        case TipoLeaderboard::MONEDAS: columna = "monedas"; break;
        case TipoLeaderboard::RUBIES:  columna = "rubies";  break;
        case TipoLeaderboard::FANS:    columna = "fans";    break;
    }

    const std::string sqlTop =
        "SELECT discord_id, nombre, " + columna + " "
        "FROM jugadores "
        "ORDER BY " + columna + " DESC, fecha_creacion ASC "
        "LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sqlTop.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, limite);
        int pos = 1;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            EntradaRanking entrada;
            entrada.posicion = pos++;
            entrada.discordId = leerTexto(stmt, 0);
            entrada.nombre = leerTexto(stmt, 1);
            entrada.valor = sqlite3_column_int64(stmt, 2);
            resultado.top.push_back(entrada);
        }
        sqlite3_finalize(stmt);
    }

    if (!discordIdConsultante.empty()) {
        const std::string sqlUser =
            "SELECT " + columna + ", "
            "(SELECT COUNT(*) + 1 FROM jugadores j2 WHERE j2." + columna + " > j1." + columna + ") "
            "FROM jugadores j1 WHERE discord_id = ? LIMIT 1;";

        if (sqlite3_prepare_v2(db, sqlUser.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, discordIdConsultante.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                resultado.valorUsuario = sqlite3_column_int64(stmt, 0);
                resultado.posicionUsuario = sqlite3_column_int(stmt, 1);
            }
            sqlite3_finalize(stmt);
        }
    }

    return resultado;
}

ResultadoRanking RankingDB::obtenerRankingCartas(
    const FiltroRankingCartas& filtros,
    const std::string& discordIdConsultante,
    int limite
) {
    ResultadoRanking resultado;
    sqlite3* db = database.getDB();
    if (!db) return resultado;

    const std::string grupoNorm  = normalizarFiltro(filtros.grupo);
    const std::string eraNorm    = normalizarFiltro(filtros.era);
    const std::string idolNorm   = normalizarFiltro(filtros.idol);
    const std::string indiceNorm = normalizarFiltro(filtros.indice);

    std::string whereClause = " WHERE 1=1";
    std::vector<std::string> params;

    if (!grupoNorm.empty()) {
        whereClause += " AND REPLACE(UPPER(COALESCE(c.grupo, '')), ' ', '_') = ?";
        params.push_back(grupoNorm);
    }
    if (!eraNorm.empty()) {
        whereClause += " AND REPLACE(UPPER(c.era), ' ', '_') = ?";
        params.push_back(eraNorm);
    }
    if (!idolNorm.empty()) {
        whereClause += " AND REPLACE(UPPER(c.nombre_persona), ' ', '_') = ?";
        params.push_back(idolNorm);
    }
    if (!indiceNorm.empty()) {
        whereClause += " AND UPPER(c.indice) = ?";
        params.push_back(indiceNorm);
    }

    // 1. Top N coleccionistas que cumplen los filtros
    const std::string sqlTop =
        "SELECT i.usuario_id, COALESCE(j.nombre, 'Desconocido'), COUNT(i.id) AS total "
        "FROM inventario i "
        "INNER JOIN catalogo c ON i.codigo = c.codigo "
        "LEFT JOIN jugadores j ON i.usuario_id = j.discord_id" +
        whereClause +
        " GROUP BY i.usuario_id "
        "ORDER BY total DESC, MIN(i.id) ASC "
        "LIMIT ?;";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sqlTop.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
        int idx = 1;
        for (const auto& p : params) {
            sqlite3_bind_text(stmt, idx++, p.c_str(), -1, SQLITE_TRANSIENT);
        }
        sqlite3_bind_int(stmt, idx, limite);

        int pos = 1;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            EntradaRanking entrada;
            entrada.posicion = pos++;
            entrada.discordId = leerTexto(stmt, 0);
            entrada.nombre = leerTexto(stmt, 1);
            entrada.valor = sqlite3_column_int64(stmt, 2);
            resultado.top.push_back(entrada);
        }
        sqlite3_finalize(stmt);
    }

    // 2. Conteo y posición del usuario que consulta bajo los mismos filtros
    if (!discordIdConsultante.empty()) {
        const std::string sqlUserCount =
            "SELECT COUNT(i.id) "
            "FROM inventario i "
            "INNER JOIN catalogo c ON i.codigo = c.codigo" +
            whereClause +
            " AND i.usuario_id = ?;";

        if (sqlite3_prepare_v2(db, sqlUserCount.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            int idx = 1;
            for (const auto& p : params) {
                sqlite3_bind_text(stmt, idx++, p.c_str(), -1, SQLITE_TRANSIENT);
            }
            sqlite3_bind_text(stmt, idx, discordIdConsultante.c_str(), -1, SQLITE_TRANSIENT);

            if (sqlite3_step(stmt) == SQLITE_ROW) {
                resultado.valorUsuario = sqlite3_column_int64(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }

        if (resultado.valorUsuario > 0) {
            const std::string sqlUserRank =
                "SELECT COUNT(*) + 1 FROM ("
                "  SELECT i.usuario_id, COUNT(i.id) AS total "
                "  FROM inventario i "
                "  INNER JOIN catalogo c ON i.codigo = c.codigo" +
                whereClause +
                "  GROUP BY i.usuario_id "
                "  HAVING total > ?"
                ");";

            if (sqlite3_prepare_v2(db, sqlUserRank.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
                int idx = 1;
                for (const auto& p : params) {
                    sqlite3_bind_text(stmt, idx++, p.c_str(), -1, SQLITE_TRANSIENT);
                }
                sqlite3_bind_int64(stmt, idx, resultado.valorUsuario);

                if (sqlite3_step(stmt) == SQLITE_ROW) {
                    resultado.posicionUsuario = sqlite3_column_int(stmt, 0);
                }
                sqlite3_finalize(stmt);
            }
        }
    }

    return resultado;
}