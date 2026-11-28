#pragma once

#include <cstdint>
#include <cstddef>
#include "estruturas.hpp"

struct EstatisticaNota {
    double media;
    size_t quantidade;
};

// Recebe os participantes, o tamanho do array e o valor de renda para filtrar,
// e retorna a média (ex.: soma das áreas) e quantos participantes entraram no cálculo.
EstatisticaNota calcularMediaPorRenda(const Participant* participantes, size_t total, uint8_t rendaAlvo);