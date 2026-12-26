//
// Created by sergi on 31/10/2026.
//

#ifndef PROYECTJ_IMAGEUTILS_H
#define PROYECTJ_IMAGEUTILS_H
#pragma once
#include <string>
#include <vector>


class ImageUtils {
public:
    // Toma una lista de búferes de imagen en crudo (bytes descargados) y los une horizontalmente en un PNG
    static std::vector<unsigned char> generarColageCartas(
        const std::vector<std::vector<unsigned char>>& buffersImagenes,
        int columnas = 4
    );
};
#endif //PROYECTJ_IMAGEUTILS_H