#include "Fame.h"
#include "../embeds/UIHelpers.h"
#include "../embeds/ProgressBar.h"
#include "../CCODE/Fan.h"
#include "../CCODE/LevelRewards.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

namespace {

    constexpr int NIVELES_POR_BLOQUE = 5;
    constexpr int BLOQUE_MAXIMO = 4; // 0: Niveles 1-5, 1: 6-10, 2: 11-15, 3: 16-20, 4: 21-25

    std::vector<std::string> dividirCustomId(const std::string& customId) {
        std::vector<std::string> partes;
        std::stringstream ss(customId);
        std::string item;
        while (std::getline(ss, item, ':')) {
            partes.push_back(item);
        }
        return partes;
    }


    dpp::message construirPanelFame(
        const std::string& duenoId,
        const std::string& username,
        JugadorDB& jugadores,
        int bloque,
        const std::string& avisoExtra = ""
    ) {
        bloque = std::clamp(bloque, 0, BLOQUE_MAXIMO);
        const int nivelInicio = bloque * NIVELES_POR_BLOQUE + 1;
        const int nivelFin = nivelInicio + NIVELES_POR_BLOQUE - 1;

        const Fan fan = jugadores.obtenerObjetoFan(duenoId);
        const int nivelActual = fan.getNivel();

        dpp::component contenedor = UIHelpers::crearContenedorBase();

        contenedor.add_component_v2(
            UIHelpers::crearTexto("📱 ***FAME & SOCIAL PANEL*** · `@" + username + "`")
        );
        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        std::string cabecera =
            "**Estatus:** **" + fan.getEtiquetaFama() + "** · **Nivel `" + std::to_string(nivelActual) + "`**\n" +
            "**Fans:** `" + std::to_string(fan.getFans()) + "` · **Al Nivel " + std::to_string(nivelActual + 1) + ":** `" +
            std::to_string(fan.fansDentroDeNivel()) + "/" + std::to_string(fan.fansRequeridosTramoActual()) + "`\n" +
            "-# Tramo: **Niveles " + std::to_string(nivelInicio) + "–" + std::to_string(nivelFin) + "**";

        if (!avisoExtra.empty()) {
            cabecera += "\n\n" + avisoExtra;
        }

        contenedor.add_component_v2(UIHelpers::crearTexto(cabecera));

        // Barra gráfica de progreso de fama
        contenedor.add_component_v2(
            ProgressBar::crearGaleriaFame(fan.fansDentroDeNivel(), fan.fansRequeridosTramoActual())
        );

        contenedor.add_component_v2(UIHelpers::crearSeparador(true));

        // Fila de botones para reclamar de 1 en 1 los niveles de este tramo
        dpp::component filaReclamos;
        filaReclamos.set_type(dpp::cot_action_row);

        for (int lvl = nivelInicio; lvl <= nivelFin; ++lvl) {
            const RecompensaNivel rec = LevelRewards::obtenerRecompensaNivel(lvl);
            const bool desbloqueado = (nivelActual >= lvl);
            const bool reclamado = jugadores.haReclamadoNivel(duenoId, lvl);

            std::string iconoEstado = reclamado ? "<:TICK_20261123185752:1574487321452216451>" : (desbloqueado ? "<:TICK_20261123185752:1574487321452216451>" : "🔒");
            std::string textoNivel =
                iconoEstado + " **Nivel " + std::to_string(lvl) + "** — *" + rec.titulo + "*\n" +
                "> **Recompensa:** `" + rec.formatearResumen() + "`\n" +
                "> **Estado:** " + (reclamado
                    ? "`Reclamado`"
                    : (desbloqueado ? "**Disponible para reclamar**" : "`Bloqueado (Req. Nivel " + std::to_string(lvl) + ")`"));

            contenedor.add_component_v2(UIHelpers::crearTexto(textoNivel));
            // Separador de Components V2 para cada nivel
            contenedor.add_component_v2(UIHelpers::crearSeparador());

            dpp::component btnNivel;
            btnNivel.set_type(dpp::cot_button)
                    .set_label("Nv." + std::to_string(lvl))
                    .set_id("fame:claim:" + duenoId + ":" + std::to_string(bloque) + ":" + std::to_string(lvl));

            if (reclamado) {
                btnNivel.set_style(dpp::cos_secondary).set_disabled(true);
            } else if (desbloqueado) {
                btnNivel.set_style(dpp::cos_success).set_disabled(false);
            } else {
                btnNivel.set_style(dpp::cos_secondary).set_disabled(true);
            }

            filaReclamos.add_component(btnNivel);
        }

        contenedor.add_component_v2(filaReclamos);

        // Fila de navegación de 5 en 5 niveles
        dpp::component filaNav;
        filaNav.set_type(dpp::cot_action_row);

        const int prevInicio = std::max(1, (bloque - 1) * NIVELES_POR_BLOQUE + 1);
        const int prevFin = prevInicio + NIVELES_POR_BLOQUE - 1;
        filaNav.add_component(
            dpp::component()
                .set_type(dpp::cot_button)
                .set_style(dpp::cos_secondary)
                .set_label("◀ " + std::to_string(prevInicio) + "-" + std::to_string(prevFin))
                .set_id("fame:page:" + duenoId + ":" + std::to_string(bloque - 1))
                .set_disabled(bloque <= 0)
        );

        const int nextInicio = (bloque + 1) * NIVELES_POR_BLOQUE + 1;
        const int nextFin = nextInicio + NIVELES_POR_BLOQUE - 1;
        filaNav.add_component(
            dpp::component()
                .set_type(dpp::cot_button)
                .set_style(dpp::cos_secondary)
                .set_label(std::to_string(nextInicio) + "-" + std::to_string(nextFin) + " ▶")
                .set_id("fame:page:" + duenoId + ":" + std::to_string(bloque + 1))
                .set_disabled(bloque >= BLOQUE_MAXIMO)
        );

        contenedor.add_component_v2(filaNav);

        contenedor.add_component_v2(
            UIHelpers::crearTexto("-# <:JENNIELOGO2VERSION:1568627767334142023> JENNIE ✦ THE RAISER · v.0.0.5")
        );

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);
        return msg;
    }

} // namespace

dpp::slashcommand Fame::registrarComando(dpp::snowflake clientId) {
    return dpp::slashcommand("fame", "Consulta tu fama, niveles de 5 en 5 y reclama recompensas de 1 en 1", clientId);
}

void Fame::execute(const dpp::slashcommand_t& event, JugadorDB& jugadores) {
    const dpp::user& usuario = event.command.get_issuing_user();
    const std::string discordId = usuario.id.str();

    if (!jugadores.existeJugador(discordId)) {
        event.reply(
            UIHelpers::crearMensajeError(
                "FAME",
                "<:CROSS:1575145281408864296> Aún no tienes una cuenta registrada. Usa **/start** para empezar a jugar."
            )
        );
        return;
    }

    const Fan fan = jugadores.obtenerObjetoFan(discordId);
    const int bloqueInicial = std::clamp(fan.getNivel() / NIVELES_POR_BLOQUE, 0, BLOQUE_MAXIMO);

    event.reply(construirPanelFame(discordId, usuario.username, jugadores, bloqueInicial));
}

bool Fame::handleButton(const dpp::button_click_t& event, JugadorDB& jugadores) {
    if (event.custom_id.rfind("fame:", 0) != 0) return false;

    const auto partes = dividirCustomId(event.custom_id);
    if (partes.size() < 4) return true;

    const std::string& accion = partes[1];
    const std::string& duenoId = partes[2];
    const dpp::user& clicker = event.command.get_issuing_user();

    if (clicker.id.str() != duenoId) {
        event.reply(
            dpp::message("<:CROSS:1575145281408864296> Este panel de fama pertenece a otro usuario. Usa `/fame` para abrir el tuyo.")
                .set_flags(dpp::m_ephemeral)
        );
        return true;
    }

    if (accion == "page") {
        int bloqueDestino = std::stoi(partes[3]);
        event.reply(dpp::ir_update_message, construirPanelFame(duenoId, clicker.username, jugadores, bloqueDestino));
        return true;
    }

    if (accion == "claim" && partes.size() >= 5) {
        int bloqueActual = std::stoi(partes[3]);
        int nivelObjetivo = std::stoi(partes[4]);

        const Fan fan = jugadores.obtenerObjetoFan(duenoId);
        std::string aviso;

        if (fan.getNivel() < nivelObjetivo) {
            aviso = "<:CROSS:1575145281408864296> Aún no has alcanzado el **Nivel " + std::to_string(nivelObjetivo) + "**.";
        } else if (jugadores.haReclamadoNivel(duenoId, nivelObjetivo)) {
            aviso = "<:CROSS:1575145281408864296> Ya reclamaste la recompensa del **Nivel " + std::to_string(nivelObjetivo) + "**.";
        } else if (jugadores.marcarNivelReclamado(duenoId, nivelObjetivo)) {
            const RecompensaNivel rec = LevelRewards::obtenerRecompensaNivel(nivelObjetivo);
            if (rec.jcoins > 0)         jugadores.añadirDinero(duenoId, rec.jcoins);
            if (rec.rubies > 0)         jugadores.añadirRubies(duenoId, rec.rubies);
            if (rec.miniBoxes > 0)      jugadores.modificarMiniBoxes(duenoId, rec.miniBoxes);
            if (rec.specialBoxes > 0)   jugadores.modificarSpecialBoxes(duenoId, rec.specialBoxes);
            if (rec.empoweredBoxes > 0) jugadores.modificarEmpoweredBoxes(duenoId, rec.empoweredBoxes);
            if (rec.chest > 0)          jugadores.modificarChest(duenoId, rec.chest);

            aviso = "<:TICK_20261123185752:1574487321452216451> Has reclamado la recompensa del **Nivel " + std::to_string(nivelObjetivo) +
                    "**: `" + rec.formatearResumen() + "`";
        }

        event.reply(dpp::ir_update_message, construirPanelFame(duenoId, clicker.username, jugadores, bloqueActual, aviso));
        return true;
    }

    return true;
}