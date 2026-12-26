#include "UIHelpers.h"

namespace UIHelpers {

    dpp::component crearTexto(const std::string& contenido) {
        dpp::component comp;
        comp.set_type(dpp::cot_text_display)
            .set_content(contenido);
        return comp;
    }

    dpp::component crearSeparador(bool grande) {
        dpp::component comp;
        comp.set_type(dpp::cot_separator)
            .set_divider(true)
            .set_spacing(grande ? dpp::sep_large : dpp::sep_small);
        return comp;
    }

    dpp::component crearContenedorBase() {
        dpp::component contenedor;
        contenedor.set_type(dpp::cot_container)
                  .set_accent(COLOR_PROJECTJ);
        return contenedor;
    }

    dpp::message crearMensajeError(const std::string& titulo, const std::string& mensaje) {
        dpp::component contenedor = crearContenedorBase();
        contenedor.add_component_v2(crearTexto("✦ ***" + titulo + "***"))
                  .add_component_v2(crearSeparador(true))
                  .add_component_v2(crearTexto(mensaje));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2 | dpp::m_ephemeral)
           .add_component_v2(contenedor);

        return msg;
    }

    dpp::message crearMensajeExito(const std::string& titulo, const std::string& mensaje) {
        dpp::component contenedor = crearContenedorBase();
        contenedor.add_component_v2(crearTexto("✦ ***" + titulo + "***"))
                  .add_component_v2(crearSeparador(true))
                  .add_component_v2(crearTexto(mensaje));

        dpp::message msg;
        msg.set_flags(dpp::m_using_components_v2)
           .add_component_v2(contenedor);

        return msg;
    }

} // namespace UIHelpers