//
// Created by sergi on 14/11/2026.
//

#ifndef PROYECTJ_HELP_H
#define PROYECTJ_HELP_H

#include <dpp/dpp.h>

class Help {
public:
    static dpp::slashcommand registrarComando(dpp::snowflake botId);

    static void execute(const dpp::slashcommand_t& event);

    static void handleSelectMenu(const dpp::select_click_t& event);
};

#endif //PROYECTJ_HELP_H