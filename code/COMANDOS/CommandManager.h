#ifndef PROYECTJ_COMMANDMANAGER_H
#define PROYECTJ_COMMANDMANAGER_H

#include <dpp/dpp.h>
#include <functional>
#include <string>
#include <unordered_map>

#include "../DATABASE(CODE)/Database.h"
#include "../DATABASE(CODE)/JugadorDB.h"
#include "../DATABASE(CODE)/StockDB.h"
#include "../DATABASE(CODE)/InventarioDB.h"
#include "../DATABASE(CODE)/CatalogoDB.h"
#include "../DATABASE(CODE)/CollectionsDB.h"
#include "../DATABASE(CODE)/RankingDB.h"
#include "../DATABASE(CODE)/DisplayDB.h"

class CommandManager {
public:
    using CommandHandler = std::function<void(const dpp::slashcommand_t&)>;

    explicit CommandManager(dpp::cluster& bot);

    void registerHandler(const std::string& commandName, CommandHandler handler);
    void start();

    void registrarTodo(
        dpp::cluster& bot,
        CommandManager& commands,
        Database& database,
        JugadorDB& jugadores,
        StockDB& stock,
        InventarioDB& inventario,
        CatalogoDB& catalogo,
        CollectionsDB& collections,
        RankingDB& ranking,
        DisplayDB& displayDB
    );
private:
    dpp::cluster& bot;
    std::unordered_map<std::string, CommandHandler> handlers;
};

#endif