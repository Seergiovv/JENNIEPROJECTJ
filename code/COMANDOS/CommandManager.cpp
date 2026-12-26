#include "CommandManager.h"
#include "Allcommands.h"
#include <iostream>
#include <vector>

CommandManager::CommandManager(dpp::cluster& botRef) : bot(botRef) {}

void CommandManager::registerHandler(const std::string& commandName, CommandHandler handler) {
    handlers[commandName] = std::move(handler);
}

void CommandManager::start() {
    bot.on_slashcommand([this](const dpp::slashcommand_t& event) {
        std::string cmdName = event.command.get_command_name();
        auto it = handlers.find(cmdName);
        if (it != handlers.end()) {
            it->second(event);
        }
    });
}

void CommandManager::registrarTodo(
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
) {
    dpp::snowflake GUILD_ID(1554248280995659926);
    bot.guild_bulk_command_create({}, GUILD_ID, [](const dpp::confirmation_callback_t& callback) {
        if (callback.is_error()) {
            std::cout << "Error al limpiar comandos de guild: " << callback.get_error().message << "\n";
        } else {
            std::cout << "Comandos antiguos de guild borrados con éxito.\n";
        }
    });

    commands.registerHandler("start", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Start::execute(event, database, jugadores);
    });

    commands.registerHandler("drop", [&database, &jugadores, &stock, &inventario](const dpp::slashcommand_t& event) {
        Drop::execute(event, database, jugadores, stock, inventario);
    });

    commands.registerHandler("refresh", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Refresh::execute(event, database, jugadores);
    });

    commands.registerHandler("daily", [&database, &jugadores, &stock, &inventario](const dpp::slashcommand_t& event) {
        Daily::execute(event, database, jugadores, stock, inventario);
    });

    commands.registerHandler("pack", [&database, &jugadores, &stock, &inventario](const dpp::slashcommand_t& event) {
        Pack::execute(event, database, jugadores, stock, inventario);
    });

    commands.registerHandler("inventory", [&bot, &inventario](const dpp::slashcommand_t& event) {
        Inventory::execute(event, bot, inventario);
    });

    commands.registerHandler("cooldown", [&bot, &jugadores, &stock, &inventario](const dpp::slashcommand_t& event) {
        Cooldown::execute(event, bot, jugadores, stock, inventario);
    });

    commands.registerHandler("card", [&bot, &database, &catalogo](const dpp::slashcommand_t& event) {
        Card::execute(event, bot, catalogo, database);
    });

    commands.registerHandler("profile", [&database, &jugadores, &inventario, &displayDB](const dpp::slashcommand_t& event) {
        Profile::execute(event, database, jugadores, inventario, displayDB);
    });

    commands.registerHandler("performance", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Performance::execute(event, database, jugadores);
    });

    commands.registerHandler("train", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Train::execute(event, database, jugadores);
    });

    commands.registerHandler("comeback", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Comeback::execute(event, database, jugadores);
    });

    commands.registerHandler("box", [&bot, &database, &jugadores, &stock, &inventario](const dpp::slashcommand_t& event) {
        Box::execute(event, bot, database, jugadores, stock, inventario);
    });

    commands.registerHandler("bazaar", [&bot, &database, &jugadores](const dpp::slashcommand_t& event) {
        Bazaar::execute(event, bot, database, jugadores);
    });

    commands.registerHandler("adds", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Adds::execute(event, database, jugadores);
    });

    commands.registerHandler("badges", [&database, &jugadores, &inventario](const dpp::slashcommand_t& event) {
        Badges::execute(event, database, jugadores, inventario);
    });

    commands.registerHandler("triviadrop", [&database, &jugadores](const dpp::slashcommand_t& event) {
        TriviaDrop::execute(event, database, jugadores);
    });

    commands.registerHandler("chest", [&database, &jugadores](const dpp::slashcommand_t& event) {
        Chest::execute(event, database, jugadores);
    });

    commands.registerHandler("collections", [&collections, &inventario](const dpp::slashcommand_t& event) {
    Collections::execute(event, collections, inventario);
});

    commands.registerHandler("stats", [&jugadores, &inventario](const dpp::slashcommand_t& event) {
        Stats::execute(event, jugadores, inventario);
    });

    commands.registerHandler("help", [](const dpp::slashcommand_t& event) {
        Help::execute(event);
    });

    commands.registerHandler("leaderboards", [&ranking](const dpp::slashcommand_t& event) {
        Leaderboards::execute(event, ranking);
    });

    commands.registerHandler("display", [&jugadores, &displayDB, &collections](const dpp::slashcommand_t& event) {
    Display::execute(event, jugadores, displayDB, collections);
});
    commands.registerHandler("fame", [&jugadores](const dpp::slashcommand_t& event) {
        Fame::execute(event, jugadores);
    });


    commands.start();

    std::vector<dpp::slashcommand> slash_commands;

    slash_commands.push_back(dpp::slashcommand("start", "Iniciar juego", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("drop", "Obtener cartas", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("daily", "Claim your daily reward", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("pack", "Abrir sobre", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("cooldown", "Consulta tus tiempos de espera", bot.me.id));

    dpp::slashcommand refreshCommand("refresh", "[DEV] Resetea los cooldowns", bot.me.id);
    refreshCommand.add_option(
        dpp::command_option(dpp::co_string, "comando", "Qué cooldown deseas reiniciar", true)
            .add_choice(dpp::command_option_choice("Daily", std::string("daily")))
            .add_choice(dpp::command_option_choice("Drop", std::string("drop")))
            .add_choice(dpp::command_option_choice("Pack", std::string("pack")))
            .add_choice(dpp::command_option_choice("TriviaD", std::string("triviadrop")))
            .add_choice(dpp::command_option_choice("Todos", std::string("all")))
    );
    refreshCommand.add_option(
        dpp::command_option(dpp::co_user, "usuario", "Usuario objetivo (Tú por defecto)", false)
    );
    slash_commands.push_back(refreshCommand);

    dpp::slashcommand inventoryCmd("inventory", "Muestra tu inventario de cartas con filtros opcionales", bot.me.id);
    inventoryCmd.add_option(dpp::command_option(dpp::co_user, "usuario", "Usuario cuyo inventario deseas consultar", false));
    inventoryCmd.add_option(dpp::command_option(dpp::co_string, "grupo", "Filtrar por nombre de grupo", false));
    inventoryCmd.add_option(dpp::command_option(dpp::co_string, "nombre", "Filtrar por nombre de Idol o Artista", false));
    inventoryCmd.add_option(dpp::command_option(dpp::co_string, "era", "Filtrar por Era o Álbum", false));
    inventoryCmd.add_option(dpp::command_option(dpp::co_string, "categoria", "Filtrar por Categoría", false));
    slash_commands.push_back(inventoryCmd);

    dpp::slashcommand cardCmd("card", "Consulta los detalles de una carta por su código", bot.me.id);
    cardCmd.add_option(
        dpp::command_option(dpp::co_string, "codigo", "Código de la carta que quieres consultar", true)
    );
    slash_commands.push_back(cardCmd);

    slash_commands.push_back(dpp::slashcommand("performance", "Realiza una actuación en directo (Cooldown: 5h)", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("profile", "Muestra tu perfil y estadísticas", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("train", "Entrena para conseguir JCoins (Cooldown: 20m)", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("comeback", "Lanza tu nuevo comeback musical (Cooldown: 12h)", bot.me.id));
    slash_commands.push_back(Box::registrarComando(bot.me.id));
    slash_commands.push_back(Bazaar::registrarComando(bot.me.id));
    slash_commands.push_back(TriviaDrop::registrarComando(bot.me.id));
    slash_commands.push_back(Chest::registrarComando(bot.me.id));
    slash_commands.push_back(dpp::slashcommand("trade", "Intercambiar", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("stockadmin", "Administración de stock", bot.me.id));
    slash_commands.push_back(dpp::slashcommand("collectionadmin", "Administración de colecciones", bot.me.id));
    slash_commands.push_back(Adds::registrarComando(bot.me.id));
    slash_commands.push_back(Badges::registrarComando(bot.me.id));
    slash_commands.push_back(Collections::registrarComando(bot.me.id));
    slash_commands.push_back(Stats::registrarComando(bot.me.id));
    slash_commands.push_back(Help::registrarComando(bot.me.id));
    slash_commands.push_back(Display::registrarComando(bot.me.id));
    slash_commands.push_back(Fame::registrarComando(bot.me.id));

    dpp::slashcommand lbCmd = Leaderboards::getSlashCommand();
    lbCmd.application_id = bot.me.id;
    slash_commands.push_back(lbCmd);

    bot.global_bulk_command_create(slash_commands, [](const dpp::confirmation_callback_t& callback) {
        if (callback.is_error()) {
            std::cerr << "Error al registrar en lote global: " << callback.get_error().message << "\n";
        } else {
            std::cout << "TODOS LOS COMANDOS GLOBALES REGISTRADOS CORRECTAMENTE EN LOTE\n";
        }
    });
}