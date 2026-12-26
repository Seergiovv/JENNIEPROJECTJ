#include "ImageUtils.h"
#include <iostream>
#include <vector>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize.h"

static void escribirMemoriaCallback(void* contexto, void* datos, int tamano) {
    auto* vectorSalida = static_cast<std::vector<unsigned char>*>(contexto);
    auto* bytes = static_cast<unsigned char*>(datos);
    vectorSalida->insert(vectorSalida->end(), bytes, bytes + tamano);
}

std::vector<unsigned char> ImageUtils::generarColageCartas(
    const std::vector<std::vector<unsigned char>>& buffersImagenes,
    int columnas
) {
    std::vector<unsigned char> resultadoPng;
    if (buffersImagenes.empty() || columnas <= 0) return resultadoPng;

    std::vector<std::vector<unsigned char>> imagenesDecodificadas;
    std::vector<int> anchos;
    std::vector<int> altos;

    // Ajustamos la altura de cada carta según el total para controlar el tamaño final del collage
    const int ALTURA_OBJETIVO = (buffersImagenes.size() > 8) ? 300 : 400;

    // 1. Decodificar y redimensionar individualmente en RAM
    for (size_t i = 0; i < buffersImagenes.size(); ++i) {
        const auto& buf = buffersImagenes[i];
        int w = 0, h = 0, c = 0;

        unsigned char* datos = stbi_load_from_memory(buf.data(), static_cast<int>(buf.size()), &w, &h, &c, 4);
        if (!datos) continue;

        int target_h = h;
        int target_w = w;
        std::vector<unsigned char> pixelData;

        if (h > ALTURA_OBJETIVO) {
            target_h = ALTURA_OBJETIVO;
            target_w = (w * ALTURA_OBJETIVO) / h;
            pixelData.resize(target_w * target_h * 4);
            stbir_resize_uint8(datos, w, h, 0, pixelData.data(), target_w, target_h, 0, 4);
        } else {
            pixelData.assign(datos, datos + (w * h * 4));
        }

        stbi_image_free(datos);

        imagenesDecodificadas.push_back(std::move(pixelData));
        anchos.push_back(target_w);
        altos.push_back(target_h);
    }

    if (imagenesDecodificadas.empty()) return resultadoPng;

    // 2. Calcular dimensiones de la rejilla (Filas x Columnas)
    size_t totalCartas = imagenesDecodificadas.size();
    int numFilas = static_cast<int>((totalCartas + columnas - 1) / columnas);

    // Anchos por columna y altos por fila para alineación perfecta
    std::vector<int> anchosColumna(columnas, 0);
    std::vector<int> altosFila(numFilas, 0);

    for (size_t i = 0; i < totalCartas; ++i) {
        int col = static_cast<int>(i % columnas);
        int fila = static_cast<int>(i / columnas);

        if (anchos[i] > anchosColumna[col]) anchosColumna[col] = anchos[i];
        if (altos[i] > altosFila[fila]) altosFila[fila] = altos[i];
    }

    int anchoTotalLienzo = 0;
    for (int w : anchosColumna) anchoTotalLienzo += w;

    int altoTotalLienzo = 0;
    for (int h : altosFila) altoTotalLienzo += h;

    // Lienzo transparente
    std::vector<unsigned char> lienzo(anchoTotalLienzo * altoTotalLienzo * 4, 0);

    // 3. Pegar cada carta en su celda (Fila, Columna)
    for (size_t i = 0; i < totalCartas; ++i) {
        int col = static_cast<int>(i % columnas);
        int fila = static_cast<int>(i / columnas);

        int posX = 0;
        for (int c = 0; c < col; ++c) posX += anchosColumna[c];

        int posY = 0;
        for (int f = 0; f < fila; ++f) posY += altosFila[f];

        int w = anchos[i];
        int h = altos[i];
        int offsetY = (altosFila[fila] - h) / 2;
        int offsetX = (anchosColumna[col] - w) / 2;

        for (int y = 0; y < h; ++y) {
            unsigned char* destinoFila = &lienzo[(((posY + y + offsetY) * anchoTotalLienzo) + (posX + offsetX)) * 4];
            unsigned char* origenFila = &imagenesDecodificadas[i][y * w * 4];
            std::copy(origenFila, origenFila + (w * 4), destinoFila);
        }
    }

    // 4. Compresión PNG rápida
    stbi_write_png_compression_level = 1;
    stbi_write_png_to_func(escribirMemoriaCallback, &resultadoPng, anchoTotalLienzo, altoTotalLienzo, 4, lienzo.data(), anchoTotalLienzo * 4);

    return resultadoPng;
}