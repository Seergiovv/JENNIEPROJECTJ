#include "Database.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// ==========================================
// CARGAR .ENV (NO MODIFICADO)
// ==========================================
void cargarDotenv() {
    std::ifstream archivo(".env");
    if (!archivo.is_open()) {
        std::cout << "[AVISO] No se pudo abrir el archivo .env\n";
        return;
    }

    std::string linea;
    while (std::getline(archivo, linea)) {
        if (linea.empty() || linea[0] == '#')
            continue;

        size_t igual = linea.find('=');
        if (igual == std::string::npos)
            continue;

        std::string nombre = linea.substr(0, igual);
        std::string valor = linea.substr(igual + 1);

        // Limpieza de espacios al final e inicio
        while (!nombre.empty() && (nombre.back() == ' ' || nombre.back() == '\r'))
            nombre.pop_back();
        while (!valor.empty() && (valor.front() == ' ' || valor.front() == '\r'))
            valor.erase(valor.begin());

        // Quitar comillas dobles o simples
        if (valor.size() >= 2 &&
            ((valor.front() == '"' && valor.back() == '"') ||
             (valor.front() == '\'' && valor.back() == '\''))) {
            valor = valor.substr(1, valor.size() - 2);
        }

#ifdef _WIN32
        _putenv_s(nombre.c_str(), valor.c_str());
#else
        setenv(nombre.c_str(), valor.c_str(), 1);
#endif
    }
    archivo.close();
    std::cout << "[INFO] .env cargado correctamente.\n";
}

// ==========================================
// ABRIR BASE DE DATOS (WAL + CONCURRENCIA)
// ==========================================
bool Database::abrirDatabase() {
    if (db != nullptr) {
        std::cout << "[AVISO] La base de datos ya está abierta.\n";
        return true;
    }

    const char* ruta = std::getenv("DATABASE_PATH");
    if (ruta == nullptr || ruta[0] == '\0') {
        std::cout << "[ERROR] Variable de entorno DATABASE_PATH no encontrada.\n";
        return false;
    }

    std::cout << "=====================================\n";
    std::cout << "RUTA DE LA DATABASE: " << ruta << "\n";
    std::cout << "=====================================\n";

    int resultado = sqlite3_open_v2(
        ruta,
        &db,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_NOMUTEX,
        nullptr
    );

    if (resultado != SQLITE_OK) {
        std::cout << "[ERROR] Al abrir la DB: "
                  << (db != nullptr ? sqlite3_errmsg(db) : "Error desconocido")
                  << "\n";
        if (db != nullptr) {
            sqlite3_close(db);
            db = nullptr;
        }
        return false;
    }

    // Configuración de concurrencia y optimización
    sqlite3_busy_timeout(db, 5000);

    if (!SQLEjecution("PRAGMA foreign_keys = ON;")) {
        std::cout << "[ERROR] No se pudieron activar las claves foráneas.\n";
        sqlite3_close(db);
        db = nullptr;
        return false;
    }

    if (!SQLEjecution("PRAGMA journal_mode = WAL;")) {
        std::cout << "[AVISO] No se pudo cambiar el journal_mode a WAL.\n";
    }

    SQLEjecution("PRAGMA synchronous = NORMAL;");

    std::cout << "[OK] DB abierta y optimizada correctamente en: " << ruta << "\n";
    
    // Inicializar el esquema de tablas limpias al abrir
    return inicializarEsquema();
}

// ==========================================
// INICIALIZAR ESQUEMA DESDE CERO (v0.0.4)
// ==========================================
bool Database::inicializarEsquema() {
    if (db == nullptr) return false;

    // 1. Tabla JUGADORES (Perfil, Economía, Timestamps de registro y Cooldowns)
    const char* sqlJugadores = 
        "CREATE TABLE IF NOT EXISTS jugadores ("
        "discord_id TEXT PRIMARY KEY NOT NULL,"
        "nombre TEXT NOT NULL,"
        "monedas INTEGER NOT NULL DEFAULT 5000,"
        "rubies INTEGER NOT NULL DEFAULT 0,"
        "fecha_creacion INTEGER NOT NULL DEFAULT 0,"
        "ultimo_drop INTEGER NOT NULL DEFAULT 0,"
        "ultimo_daily INTEGER NOT NULL DEFAULT 0,"
        "ultimo_pack INTEGER NOT NULL DEFAULT 0,"
        "cooldown_daily INTEGER NOT NULL DEFAULT 86400,"
        "cooldown_pack INTEGER NOT NULL DEFAULT 28800,"
        "badges_mask INTEGER NOT NULL DEFAULT 0,"
        "mision_diaria_id INTEGER NOT NULL DEFAULT 0,"
        "mision_completada INTEGER NOT NULL DEFAULT 0"
        ");";

    // 2. Tabla CATALOGO (Maestra universal de cartas)
    const char* sqlCatalogo =
        "CREATE TABLE IF NOT EXISTS catalogo ("
        "codigo TEXT PRIMARY KEY NOT NULL,"
        "is_kpop INTEGER NOT NULL DEFAULT 1,"
        "is_grupo INTEGER NOT NULL DEFAULT 0,"
        "category TEXT NOT NULL,"
        "grupo TEXT DEFAULT NULL,"
        "nombre_persona TEXT NOT NULL,"
        "era TEXT NOT NULL,"
        "indice TEXT NOT NULL,"
        "imagen TEXT NOT NULL DEFAULT ''"
        ");";

    // 3. Tabla STOCK (Pool de referencias a catálogo disponible para Drops)
    const char* sqlStock =
        "CREATE TABLE IF NOT EXISTS stock ("
        "codigo TEXT PRIMARY KEY NOT NULL,"
        "FOREIGN KEY (codigo) REFERENCES catalogo(codigo) ON DELETE CASCADE"
        ");";

    // 4. Tabla INVENTARIO GLOBAL (Cartas reclamadas por los usuarios)
    const char* sqlInventario =
        "CREATE TABLE IF NOT EXISTS inventario ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "usuario_id TEXT NOT NULL,"
        "codigo TEXT NOT NULL UNIQUE,"
        "fecha_obtenido TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
        "FOREIGN KEY (usuario_id) REFERENCES jugadores(discord_id) ON DELETE CASCADE,"
        "FOREIGN KEY (codigo) REFERENCES catalogo(codigo) ON DELETE RESTRICT"
        ");";

    // Índices de alto rendimiento
    const char* sqlIndices =
        "CREATE INDEX IF NOT EXISTS idx_inventario_usuario ON inventario(usuario_id);"
        "CREATE INDEX IF NOT EXISTS idx_catalogo_busqueda ON catalogo(is_kpop, is_grupo, grupo, nombre_persona, era);";

    if (!SQLEjecution(sqlJugadores) ||
        !SQLEjecution(sqlCatalogo) ||
        !SQLEjecution(sqlStock) ||
        !SQLEjecution(sqlInventario) ||
        !SQLEjecution(sqlIndices)) {
        std::cout << "[ERROR] No se pudo inicializar el esquema completo de la DB.\n";
        return false;
    }

    std::cout << "[OK] Esquema v0.0.4 verificado e inicializado correctamente.\n";
    return true;
}

// ==========================================
// CERRAR BASE DE DATOS
// ==========================================
void Database::cerrarDatabase() {
    if (db == nullptr) return;

    int resultado = sqlite3_close(db);
    if (resultado == SQLITE_OK) {
        db = nullptr;
        std::cout << "[INFO] Base de datos cerrada correctamente.\n";
    } else {
        std::cout << "[ERROR] Al cerrar la DB: " << sqlite3_errmsg(db) << "\n";
    }
}

// ==========================================
// EJECUTAR CONSULTAS SQL
// ==========================================
bool Database::SQLEjecution(const char* sql) {
    if (db == nullptr || sql == nullptr || sql[0] == '\0') return false;

    char* mensajeError = nullptr;
    int resultado = sqlite3_exec(db, sql, nullptr, nullptr, &mensajeError);

    if (resultado != SQLITE_OK) {
        std::cout << "[ERROR SQL] Código: " << resultado << "\n";
        if (mensajeError != nullptr) {
            std::cout << "Mensaje: " << mensajeError << "\n";
            sqlite3_free(mensajeError);
        } else {
            std::cout << "Mensaje: " << sqlite3_errmsg(db) << "\n";
        }
        return false;
    }

    return true;
}

// ==========================================
// SELECT GENÉRICO (DEBUG)
// ==========================================
void Database::SQLSelect(const char* sql) {
    if (db == nullptr || sql == nullptr || sql[0] == '\0') return;

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cout << "[ERROR SELECT] " << sqlite3_errmsg(db) << "\n";
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        const auto* nombre = sqlite3_column_text(stmt, 1);
        std::cout << id << " | " << (nombre ? reinterpret_cast<const char*>(nombre) : "NULL") << "\n";
    }

    sqlite3_finalize(stmt);
}

// ==========================================
// OBTENER PUNTERO DB
// ==========================================
sqlite3* Database::getDB() {
    return db;
}

// ==========================================
// COMPROBAR ESTADO Y DIAGNÓSTICO
// ==========================================
void Database::comprobarDatos() {
    if (db == nullptr) {
        std::cout << "[ERROR] DB no abierta.\n";
        return;
    }

    const std::vector<std::string> tablas = {"jugadores", "catalogo", "inventario", "stock"};

    std::cout << "\n====================================================\n";
    std::cout << "              ESTADO DE LA BASE DE DATOS            \n";
    std::cout << "====================================================\n";

    for (const auto& tabla : tablas) {
        std::string sqlCol = "PRAGMA table_info(" + tabla + ");";
        sqlite3_stmt* stmt = nullptr;
        int numColumnas = 0;

        if (sqlite3_prepare_v2(db, sqlCol.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) numColumnas++;
            sqlite3_finalize(stmt);
        }

        std::string sqlCount = "SELECT COUNT(*) FROM " + tabla + ";";
        int numRegistros = 0;
        if (sqlite3_prepare_v2(db, sqlCount.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                numRegistros = sqlite3_column_int(stmt, 0);
            }
            sqlite3_finalize(stmt);
        }

        std::cout << " Tabla: " << tabla 
                  << " | Columnas: " << numColumnas 
                  << " | Registros: " << numRegistros 
                  << " -> [OK]\n";
    }
    std::cout << "====================================================\n\n";
}

// ==========================================
// ACTUALIZAR Y MIGRAR ESTRUCTURA
// ==========================================
void Database::actualizarBaseDatos() {
    if (db == nullptr) return;

    auto existeColumna = [this](const std::string& tabla, const std::string& columna) -> bool {
        sqlite3_stmt* stmt = nullptr;
        std::string sql = "PRAGMA table_info(" + tabla + ");";
        bool encontrada = false;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            while (sqlite3_step(stmt) == SQLITE_ROW) {
                const auto* txt = sqlite3_column_text(stmt, 1);
                if (txt && std::string(reinterpret_cast<const char*>(txt)) == columna) {
                    encontrada = true;
                    break;
                }
            }
            sqlite3_finalize(stmt);
        }
        return encontrada;
    };

    struct Migracion {
        std::string tabla;
        std::string columna;
        std::string sql;
    };

    const std::vector<Migracion> migraciones = {
        {"jugadores", "fecha_creacion",   "ALTER TABLE jugadores ADD COLUMN fecha_creacion INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "ultimo_drop",      "ALTER TABLE jugadores ADD COLUMN ultimo_drop INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "ultimo_daily",     "ALTER TABLE jugadores ADD COLUMN ultimo_daily INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "ultimo_pack",      "ALTER TABLE jugadores ADD COLUMN ultimo_pack INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "rubies",           "ALTER TABLE jugadores ADD COLUMN rubies INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "badges_mask",      "ALTER TABLE jugadores ADD COLUMN badges_mask INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "mision_diaria_id", "ALTER TABLE jugadores ADD COLUMN mision_diaria_id INTEGER NOT NULL DEFAULT 0;"},
        {"jugadores", "mision_completada","ALTER TABLE jugadores ADD COLUMN mision_completada INTEGER NOT NULL DEFAULT 0;"}
    };

    std::cout << "[MIGRACIONES] Verificando esquema de la base de datos...\n";
    for (const auto& m : migraciones) {
        if (!existeColumna(m.tabla, m.columna)) {
            std::cout << "[MIGRACIÓN] Añadiendo columna '" << m.columna << "' a '" << m.tabla << "'...\n";
            SQLEjecution(m.sql.c_str());
        }
    }
    std::cout << "[MIGRACIONES] Proceso de verificación finalizado.\n";
}