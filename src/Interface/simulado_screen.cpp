#include "Interface/simulado_screen.hpp"

#include "imgui.h"
#include "Simulado/executar_simulado.hpp"
#include "Simulado/gerar_simulado.hpp"
#include "Simulado/salvar_resultados.hpp"
#include "Simulado/historico_binario.hpp"

#include <vector>
#include <memory>
#include <cstdio>

namespace {
    const char* ARQUIVO_QUESTOES = "src/Simulado/questoes.txt";

    struct EstadoSimulado {
        Questao* banco = nullptr;
        int totalBanco = 0;
        int quantidade = 0;
        int questaoAtual = 0;
        bool iniciado = false;
        bool finalizado = false;
        int respostaAtual = -1;
        std::vector<Questao> prova;
        std::vector<int> respostas;
        std::unique_ptr<bool[]> acertos;
        ResultadoSimulado resultado{};
        bool erroLeitura = false;
        bool resultadoSalvo = true;
    };

    EstadoSimulado estado;

    void CarregarBanco() {
        if (estado.banco != nullptr || estado.erroLeitura) return;
        estado.banco = carregarQuestoes(ARQUIVO_QUESTOES, estado.totalBanco, false);
        estado.erroLeitura = estado.banco == nullptr || estado.totalBanco == 0;
    }

    void IniciarSimulado() {
        Questao* sorteadas = criarSimulado(estado.banco, estado.totalBanco, estado.quantidade);
        if (sorteadas == nullptr) return;

        estado.prova.assign(sorteadas, sorteadas + estado.quantidade);
        delete[] sorteadas;
        estado.respostas.assign(estado.quantidade, -1);
        estado.acertos.reset(new bool[estado.quantidade]());
        estado.questaoAtual = 0;
        estado.respostaAtual = -1;
        estado.iniciado = true;
        estado.finalizado = false;
    }

    void FinalizarSimulado() {
        estado.resultado = avaliarSimulado(estado.prova.data(), estado.respostas.data(),
            static_cast<int>(estado.prova.size()), estado.acertos.get());

        const bool gabaritoSalvo = salvarGabarito("gabarito.txt", estado.prova.data(), estado.respostas.data(),
            estado.acertos.get(), static_cast<int>(estado.prova.size()),
            estado.resultado.resultadoTRI, estado.resultado.notaPonderada);
        const bool historicoSalvo = salvarHistorico("historico.txt", estado.resultado.resultadoTRI,
            estado.resultado.notaPonderada);
        const bool historicoBinarioSalvo = salvarHistoricoBinario("historico.dat",
            estado.resultado.resultadoTRI, estado.resultado.notaPonderada);
        estado.resultadoSalvo = gabaritoSalvo && historicoSalvo && historicoBinarioSalvo;
        estado.finalizado = true;
    }

    void DesenharConfiguracao() {
        ImGui::Text("Responda às questões sorteadas do banco de questões.");
        ImGui::Spacing();

        if (estado.erroLeitura) {
            ImGui::TextWrapped("Não foi possível carregar %s. Verifique se o programa está sendo executado a partir da pasta do projeto.", ARQUIVO_QUESTOES);
            if (ImGui::Button("Tentar novamente")) {
                estado.erroLeitura = false;
                CarregarBanco();
            }
            return;
        }

        ImGui::Text("Questões disponíveis: %d", estado.totalBanco);
        if (estado.quantidade < 1) estado.quantidade = estado.totalBanco < 5 ? estado.totalBanco : 5;
        ImGui::SliderInt("Quantidade de questões", &estado.quantidade, 1, estado.totalBanco);
        ImGui::Spacing();
        if (ImGui::Button("Começar simulado", ImVec2(190.0f, 42.0f))) {
            IniciarSimulado();
        }
    }

    void DesenharQuestao() {
        const Questao& q = estado.prova[estado.questaoAtual];
        const int total = static_cast<int>(estado.prova.size());
        ImGui::Text("Questão %d de %d", estado.questaoAtual + 1, total);
        ImGui::SameLine();
        ImGui::TextDisabled("Progresso: %d%%", (100 * (estado.questaoAtual + 1)) / total);
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::TextWrapped("%s", q.enunciado.c_str());
        ImGui::Spacing();

        for (int i = 0; i < 5; ++i) {
            char id[32];
            snprintf(id, sizeof(id), "##alternativa%d", i);
            ImGui::RadioButton(id, &estado.respostaAtual, i);
            ImGui::SameLine();
            ImGui::TextWrapped("%c) %s", 'A' + i, q.alternativas[i].texto.c_str());
        }

        ImGui::Spacing();
        if (estado.questaoAtual > 0) {
            if (ImGui::Button("Anterior", ImVec2(110.0f, 38.0f))) {
                estado.respostas[estado.questaoAtual] = estado.respostaAtual;
                --estado.questaoAtual;
                estado.respostaAtual = estado.respostas[estado.questaoAtual];
            }
            ImGui::SameLine();
        }

        const bool ultima = estado.questaoAtual + 1 == total;
        if (ImGui::Button(ultima ? "Finalizar simulado" : "Próxima questão", ImVec2(190.0f, 38.0f))) {
            estado.respostas[estado.questaoAtual] = estado.respostaAtual;
            if (ultima) {
                FinalizarSimulado();
            } else {
                ++estado.questaoAtual;
                estado.respostaAtual = estado.respostas[estado.questaoAtual];
            }
        }
        ImGui::SameLine();
        ImGui::TextDisabled("Questão em branco é considerada erro.");
    }

    void DesenharResultado() {
        const tri::ResultadoTRI& tri = estado.resultado.resultadoTRI;
        ImGui::Text("Simulado concluído!");
        ImGui::Separator();
        ImGui::Text("Acertos: %d de %d", tri.acertos, tri.total);
        ImGui::Text("Habilidade estimada: %.2f", tri.habilidade);
        ImGui::Text("Nota TRI: %.2f", tri.nota);
        ImGui::Text("Nota ponderada: %.2f", estado.resultado.notaPonderada);
        if (estado.resultadoSalvo) ImGui::TextDisabled("Resultado e histórico salvos em arquivos.");
        else ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "Não foi possível salvar todos os arquivos de resultado.");

        if (ImGui::CollapsingHeader("Conferir respostas")) {
            for (int i = 0; i < static_cast<int>(estado.prova.size()); ++i) {
                const int correta = alternativaCorreta(estado.prova[i]);
                const char* marcada = estado.respostas[i] < 0 ? "em branco" : "marcada";
                if (estado.respostas[i] < 0) {
                    ImGui::Text("Questão %d: %s | correta %c | %s", i + 1, marcada,
                        'A' + correta, estado.acertos[i] ? "acertou" : "errou");
                } else {
                    ImGui::Text("Questão %d: marcou %c | correta %c | %s", i + 1,
                        'A' + estado.respostas[i], 'A' + correta,
                        estado.acertos[i] ? "acertou" : "errou");
                }
            }
        }

        ImGui::Spacing();
        if (ImGui::Button("Fazer outro simulado", ImVec2(190.0f, 40.0f))) {
            estado.iniciado = false;
            estado.finalizado = false;
            estado.prova.clear();
            estado.respostas.clear();
            estado.acertos.reset();
        }
    }
}

void DrawSimuladoScreen() {
    CarregarBanco();

    const ImVec2 size = ImGui::GetWindowSize();
    ImGui::SetCursorPos(ImVec2(64.0f, 120.0f));
    ImGui::BeginChild("ConteudoSimulado", ImVec2(size.x - 128.0f, size.y - 160.0f), false);
    ImGui::Text("Simulado ENEM");
    ImGui::TextDisabled("Responda às questões e veja seu resultado ao final.");
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (estado.finalizado) DesenharResultado();
    else if (estado.iniciado) DesenharQuestao();
    else DesenharConfiguracao();

    ImGui::EndChild();
}
