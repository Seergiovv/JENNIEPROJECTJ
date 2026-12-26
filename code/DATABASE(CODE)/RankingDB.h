//
// Created by sergi on 21/11/2026.
//

#ifndef PROYECTJ_RANKINGDB_H
#define PROYECTJ_RANKINGDB_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include "Database.h"

enum class TipoLeaderboard {
    MONEDAS,
    RUBIES,
    FANS
};

struct EntradaRanking {
    int posicion = 0;
    std::string discordId;
    std::string nombre;
    long long valor = 0;
};

struct FiltroRankingCartas {
    std::string grupo;
    std::string era;
    std::string idol;
    std::string indice;
};

struct ResultadoRanking {
    std::vector<EntradaRanking> top;
    int posicionUsuario = 0;     // 0 si no tiene registros/no aparece
    long long valorUsuario = 0;
};

class RankingDB {
private:
    Database& database;

public:
    explicit RankingDB(Database& db);

    // Crea índices compuestos para que los leaderboards y rankings sean instantáneos
    void crearIndices();

    // --- LEADERBOARD GLOBAL (Monedas, Rubíes, Fans) ---
    ResultadoRanking obtenerLeaderboardGlobal(
        TipoLeaderboard tipo,
        const std::string& discordIdConsultante,
        int limite = 10
    );

    // --- RANKING DE CARTAS (Con filtros opcionales por grupo, era, idol e índice) ---
    ResultadoRanking obtenerRankingCartas(
        const FiltroRankingCartas& filtros,
        const std::string& discordIdConsultante,
        int limite = 10
    );
};

#endif //PROYECTJ_RANKINGDB_H