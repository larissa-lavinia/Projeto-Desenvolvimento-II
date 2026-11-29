#include "estatisticas.h"

#include "../nucleo/estruturas.hpp"


namespace Est{

EstatNota* Requisicao(const std::string& dado, const Participant* participantes, size_t total, uint8_t valorAlvo){
    
    EstatNota* Valor = new EstatNota;

    if (dado == "sexo") {
        *Valor = CalSexo(participantes, total, valorAlvo);
    }
    else if (dado == "escola") {
        *Valor = CalEscola(participantes, total, valorAlvo);
    }
    else if (dado == "treineiro") {
        *Valor = CalTreineiro(participantes, total, valorAlvo);
    }
    else if (dado == "ensino_medio") {
        *Valor = CalEnsinoMedio(participantes, total, valorAlvo);
    }
    else if (dado == "raca/cor") {
        *Valor = CalCorRaca(participantes, total, valorAlvo);
    }
    else if (dado == "nacionalidade") {
        *Valor = CalNacionalidade(participantes, total, valorAlvo);
    }
    else if (dado == "idade") {
        *Valor = CalFaixaEtaria(participantes, total, valorAlvo);
    }
    else if (dado == "renda") {
        *Valor = CalRenda(participantes, total, valorAlvo);
    }
    else {
        delete Valor;
        return nullptr;
    }

    return Valor;
}


double somarAcertos(const Participant& participante) {
    return ScoreData::GetExam(participante.score, Area::Mat) + ScoreData::GetExam(participante.score, Area::C_Ex) + ScoreData::GetExam(participante.score, Area::C_Hu) + ScoreData::GetExam(participante.score, Area::Lin);
}

EstatNota CalSexo(const Participant* participantes, size_t total, uint8_t valorAlvo){

    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetSex(participantes[i].personal.participante) == valorAlvo){

            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;

        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalEscola(const Participant* participantes, size_t total, uint8_t valorAlvo){
    
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;
    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetSchoolType(participantes[i].personal.participante) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalTreineiro(const Participant* participantes, size_t total, uint8_t valorAlvo){
    
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetTrainee(participantes[i].personal.participante) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0) {
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalEnsinoMedio(const Participant* participantes, size_t total, uint8_t valorAlvo){
   
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetSchoolSituation(participantes[i].personal.participante) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalCorRaca(const Participant* participantes, size_t total, uint8_t valorAlvo){
    
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetRace(participantes[i].personal.participante) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalNacionalidade(const Participant* participantes, size_t total, uint8_t valorAlvo){
 
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetNationality(participantes[i].personal.participante) == valorAlvo) {
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalFaixaEtaria(const Participant* participantes, size_t total, uint8_t valorAlvo){
 
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetAge(participantes[i].personal.participante) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

EstatNota CalRenda(const Participant* participantes, size_t total, uint8_t valorAlvo){
    
    EstatNota resultado{0, 0};

    if (participantes == nullptr || total == 0) return resultado;

    double somaTotal = 0;

    for (size_t i = 0; i < total; ++i){
        if (PersonalData::GetWealth(participantes[i].personal.socioeconomico) == valorAlvo){
            somaTotal += somarAcertos(participantes[i]);
            resultado.quantidade++;
        }
    }

    if (resultado.quantidade > 0){
        resultado.media = somaTotal / resultado.quantidade;
    }
    return resultado;
}

}