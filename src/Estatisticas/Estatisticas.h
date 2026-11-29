#pragma once

#include <cstdint>
#include <string>
#include <cstddef>
#include "../nucleo/estruturas.hpp"

typedef struct EstatNota {
    double media;
    size_t quantidade;
};

namespace Est {

EstatNota* Requisicao(const std::string& dado, const Participant* participantes, size_t total, uint8_t valorAlvo);

double somarAcertos(const Participant& participante);

EstatNota CalSexo(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalEscola(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalTreineiro(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalEnsinoMedio(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalCorRaca(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalNacionalidade(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalFaixaEtaria(const Participant* participantes, size_t total, uint8_t valorAlvo);
EstatNota CalRenda(const Participant* participantes, size_t total, uint8_t valorAlvo);

}