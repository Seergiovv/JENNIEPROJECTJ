#ifndef PROYECTJ_COMMANDRUNNER_H
#define PROYECTJ_COMMANDRUNNER_H

#include <dpp/dpp.h>
#include <iostream>
#include <functional>
#include "../EXCEPTION/BotException.h"
#include "../embeds/UIHelpers.h"

class CommandRunner {
public:
    // Ejecuta la función del comando y captura CUALQUIER excepción
    static void ejecutarSeguro(
        const dpp::slashcommand_t& event,
        const std::string& nombreComando,
        std::function<void()> logicaComando
    ) {
        // 1. Iniciar respuesta diferida de inmediato (evita timeout de 3 segundos)
        event.thinking(false, [event, nombreComando, logicaComando](const dpp::confirmation_callback_t& cb) {
            try {
                // 2. Ejecutar el código real del comando
                logicaComando();
            }
            // A. Captura excepciones personalizadas de PROJECTJ
            catch (const BotException& e) {
                std::cerr << "🚨 [EXCEPCIÓN BOT] Comando: " << nombreComando 
                          << " | " << e.what() << std::endl;

                std::string detalleError = 
                    "⚠️ **Error en módulo:** `" + e.getModulo() + "`\n"
                    "📝 **Detalle:** " + e.getMensaje();

                event.edit_response(
                    UIHelpers::crearMensajeError("ERROR: " + nombreComando, detalleError)
                );
            }
            // B. Captura excepciones estándar de C++ (std::runtime_error, std::out_of_range, etc.)
            catch (const std::exception& e) {
                std::cerr << "🚨 [EXCEPCIÓN C++] Comando: " << nombreComando 
                          << " | " << e.what() << std::endl;

                std::string detalleError = 
                    "⚠️ **Excepción C++ no controlada:**\n"
                    "```cpp\n" + std::string(e.what()) + "\n```";

                event.edit_response(
                    UIHelpers::crearMensajeError("ERROR INTERNO EN " + nombreComando, detalleError)
                );
            }
            // C. Captura cualquier otro fallo no derivado de std::exception
            catch (...) {
                std::cerr << "🚨 [EXCEPCIÓN DESCONOCIDA] en " << nombreComando << std::endl;

                event.edit_response(
                    UIHelpers::crearMensajeError(
                        "ERROR DESCONOCIDO", 
                        "❌ Ocurrió un fallo fatal de memoria o tipo no identificado."
                    )
                );
            }
        });
    }
};

#endif // PROYECTJ_COMMANDRUNNER_H