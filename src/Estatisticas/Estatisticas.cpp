#include "estatisticas.h"

namespace {
    double somarNotasParticipante(const Score& score) {
        double somaAreas =
            (score.Mat.p1 + score.Mat.p2 + score.Mat.p3) +
            (score.Cienc_Ex.p1 + score.Cienc_Ex.p2 + score.Cienc_Ex.p3) +
            (score.Cienc_Hu.p1 + score.Cienc_Hu.p2 + score.Cienc_Hu.p3) +
            (score.Lin.p1 + score.Lin.p2 + score.Lin.p3);

        return somaAreas / 4.0;
    }
}

EstatisticaNota calcularMediaPorRenda(const Participant* participantes, size_t total, uint8_t rendaAlvo) {
    EstatisticaNota resultado{0.0, 0};

    if (participantes == nullptr || total == 0) {
        return resultado;
    }

    double somaTotal = 0.0;

    for (size_t i = 0; i < total; ++i) {
        uint8_t rendaAtual = Data::GetIncome(participantes[i].personal.local_socioeconomico);

        if (rendaAtual == rendaAlvo) {
            somaTotal += somarNotasParticipante(participantes[i].score);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0) {
        resultado.media = somaTotal / resultado.quantidade;
    }

    return resultado;
}