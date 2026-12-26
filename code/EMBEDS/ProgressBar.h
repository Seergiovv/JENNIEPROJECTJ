#ifndef PROYECTJ_PROGRESSBAR_H
#define PROYECTJ_PROGRESSBAR_H

#pragma once

#include <dpp/dpp.h>
#include <string>

class ProgressBar {
public:
    static std::string obtenerNombreArchivoFame(int actual, int necesario);
    static std::string obtenerUrlFame(int actual, int necesario);
    static dpp::component crearGaleriaFame(int actual, int necesario);

    static std::string obtenerNombreArchivoCollection(int actual, int necesario);
    static std::string obtenerUrlCollection(int actual, int necesario);
    static dpp::component crearGaleriaCollection(int actual, int necesario);
};

#endif // PROYECTJ_PROGRESSBAR_H