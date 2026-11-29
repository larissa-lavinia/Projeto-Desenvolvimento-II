#include "Interface/estatisticas_screen.hpp"

#include "imgui.h" 
#include "nucleo/estruturas.hpp"

//desenho e formatação
#include <algorithm> // std::min, std::max, std::clamp
#include <cfloat> // FLT_MAX (usado para medir texto)
#include <cstdio> // snprintf (formatar números em texto)
#include <cstring> // strlen

//tirar depois, dependendo de como vão entregar os dados reais
#include <vector> // lista de participantes

//bibliotecas usadas pra gerar os dados fictícios (uso temporario)
#include <random> // std::mt19937 (gerar participantes ficticios)
#include <cstdint> // uint8_t, uint16_t


// ============================================================================
//  Tela de estatisticas do ENEM 
//
//    participantesFicticios() -> lista de Participant ficticios (structs do nucleo)
//    calcularEstatisticas()   -> calcula as medias usando ScoreData::GetExam / GetEssay
//
//  como os dados vao ficar em arquivos separados por estado (cada estado tem os
//  participantes dele), a tela pede os participantes UF por UF:
//
//    participantesDaUf(ano, uf) -> unica funcao que acessa os dados (por enquanto amostra ficticia)
//    calcularEstatisticas()   -> percorre so as UFs que passam no filtro e calcula as medias
//    DrawEstatisticasScreen()      -> desenha os filtros e o resultado
//
//  ainda ficticio: participantes, inscritos/presentes/ausentes (tabela kUfs)
//  e nota por area (Score guarda so acertos e redacao).
// ============================================================================

namespace {

    // --- cores ---
    const ImU32 kColTitle   = IM_COL32(240, 245, 250, 255);
    const ImU32 kColText    = IM_COL32(164, 179, 198, 255);
    const ImU32 kColDim     = IM_COL32(112, 132, 155, 255);
    const ImU32 kColAccent  = IM_COL32(91, 224, 190, 255);
    const ImU32 kColWarn    = IM_COL32(240, 160, 110, 255);
    const ImU32 kColPanel   = IM_COL32(255, 255, 255, 10);
    const ImU32 kColBorder  = IM_COL32(255, 255, 255, 28);
    const ImU32 kColTrack   = IM_COL32(255, 255, 255, 18);
    const ImU32 kColAccentDim = IM_COL32(91, 224, 190, 70);   // barra de area nao destacada
    const ImU32 kColHighlight = IM_COL32(91, 224, 190, 22);   // fundo da area destacada
    const ImU32 kColHighBord  = IM_COL32(91, 224, 190, 90);   // borda da area destacada

    // Distancia do topo da janela ate o inicio do conteudo 
    constexpr float kTopOffset = 100.0f;
    constexpr float kMargin = 64.0f;

    constexpr float kPainelAltura = 300.0f;  // altura minima dos paineis de baixo
    constexpr float kMargemInferior = 56.0f;   // espaco livre entre os paineis e o fim da janela

    constexpr int kQuestoes = 45;    // questoes por area
    constexpr int kAmostra = 20000;  // quantidade de participantes ficticios (somando todas as UFs)

    // --- areas da prova ---
    // Ordem de exibicao na tela -> area correspondente no enum Area do nucleo.
    // baseAcerto e notaBase sao so para gerar os dados ficticios.
    
    struct AreaProva {
        const char* nome;
        Area area;
        float baseAcerto;   // chance media de acertar cada questao
        float notaBase;     // nota media ficticia da area
    };

    const AreaProva kAreasProva[4] = {
        { "Linguagens",           Lin,  0.56f, 520.3f },
        { "Ciências Humanas",     C_Hu, 0.60f, 541.8f },
        { "Ciências da Natureza", C_Ex, 0.44f, 498.7f },
        { "Matemática",           Mat,  0.32f, 538.2f },
    };

    // --- UFs (ficticio) ---
    // regiao = indice em kRegioes: 1 Norte, 2 Nordeste, 3 Centro-Oeste, 4 Sudeste, 5 Sul.
    // inscritos/presentes em milhares. Valores inventados so pro prototipo.
    struct Uf {
        const char* sigla;
        int regiao;
        int inscritosMil;
        int presentesMil;
    };

    const Uf kUfs[] = {
        { "AC", 1,  25,  18 },
        { "AL", 2,  80,  57 },
        { "AP", 1,  25,  18 },
        { "AM", 1,  90,  64 },
        { "BA", 2, 330, 240 },
        { "CE", 2, 250, 188 },
        { "DF", 3,  70,  55 },
        { "ES", 4,  80,  61 },
        { "GO", 3, 145, 108 },
        { "MA", 2, 160, 112 },
        { "MT", 3,  70,  52 },
        { "MS", 3,  55,  42 },
        { "MG", 4, 390, 300 },
        { "PA", 1, 215, 153 },
        { "PB", 2, 100,  74 },
        { "PR", 5, 195, 150 },
        { "PE", 2, 220, 162 },
        { "PI", 2,  95,  69 },
        { "RJ", 4, 280, 215 },
        { "RN", 2,  85,  63 },
        { "RS", 5, 160, 125 },
        { "RO", 1,  40,  29 },
        { "RR", 1,  15,  11 },
        { "SC", 5,  85,  68 },
        { "SP", 4, 700, 560 },
        { "SE", 2,  55,  40 },
        { "TO", 1,  40,  30 },
    };
    constexpr int kQtdUfs = IM_ARRAYSIZE(kUfs);

    // Ajuste de desempenho por regiao (so para os filtros mostrarem diferenca nos dados ficticios).
    const float kAjusteRegiao[6] = { 0.0f, -0.05f, -0.03f, 0.01f, 0.03f, 0.04f };

    // --- dados ---
    //guarda os números de uma área (Linguagens, Humanas etc.).
    struct AreaStat {
        const char* nome;
        float acertosMedios;   // media de acertos
        int totalQuestoes;     // 0 = area sem acertos
        float notaMedia;       // nota media da area
    };

    //guarda tudo que a tela mostra. Quando totalQuestoes é 0, como na Redação, o gráfico de acertos pula essa área.
    struct EnemStats {
        int ano;
        int inscritos;
        int presentes;
        int ausentes;
        AreaStat areas[5];
    };

    //participantes de cada UF (o indice e o mesmo de kUfs).
    using ParticipantesPorUf = std::vector<std::vector<Participant>>;

    //filtro escolhido na tela.
    struct Filtro {
        int ano;      // 24, 25... (mesmo formato do files_manager)
        int regiao;   // 0 = todas, 1..5 = regiao
        int uf;       // -1 = todos, senao indice em kUfs
    };

    //diz se uma UF entra no filtro (estado escolhido > regiao escolhida > tudo).
    bool ufPassa(const Filtro& f, int ufIdx) {
        if (f.uf >= 0) return ufIdx == f.uf;
        if (f.regiao > 0) return kUfs[ufIdx].regiao == f.regiao;
        return true;
    }

    //gera bits aleatorios (bits), cada um ligado com probabilidade (prob).
    uint16_t bitsAleatorios(std::mt19937& rng, int bits, float prob) {
        std::uniform_real_distribution<float> uni(0.0f, 1.0f);
        uint16_t v = 0;
        for (int b = 0; b < bits; ++b) {
            if (uni(rng) < prob) v |= static_cast<uint16_t>(1u << b);
        }
        return v;
    }

    //cria participantes ficticios usando os setters reais do nucleo (PersonalData e ScoreData),
    //ja separados por UF. A quantidade de cada UF e proporcional aos inscritos dela.
    ParticipantesPorUf participantesFicticios(int quantidade, int ano) {
        std::mt19937 rng(2000 + ano);  // semente fixa por ano: mesmos dados a cada execucao
        std::uniform_real_distribution<float> uni(0.0f, 1.0f);
        auto inteiro = [&](int lo, int hi) {
            return std::uniform_int_distribution<int>(lo, hi)(rng);
        };

        std::vector<double> pesos;
        for (const Uf& uf : kUfs) pesos.push_back(uf.inscritosMil);
        std::discrete_distribution<int> sorteioUf(pesos.begin(), pesos.end());

        ParticipantesPorUf lista(kQtdUfs);

        for (int i = 0; i < quantidade; ++i) {
            Participant p{};
            const int uf = sorteioUf(rng);
            const float ajuste = kAjusteRegiao[kUfs[uf].regiao] + (ano - 24) * 0.02f;  // regiao + pequeno ajuste por ano (so pra trocar o ano mostrar diferenca)

            // dados pessoais / socioeconomicos
            PersonalData::SetSex(p.personal.participante, uni(rng) < 0.55f);
            PersonalData::SetSchoolType(p.personal.participante, uni(rng) < 0.25f);
            PersonalData::SetTrainee(p.personal.participante, uni(rng) < 0.10f);
            PersonalData::SetSchoolSituation(p.personal.participante, static_cast<uint8_t>(inteiro(0, 2)));
            PersonalData::SetRace(p.personal.participante, static_cast<uint8_t>(inteiro(0, 5)));
            PersonalData::SetNationality(p.personal.participante, static_cast<uint8_t>(inteiro(0, 4)));
            PersonalData::SetAge(p.personal.participante, static_cast<uint8_t>(inteiro(0, 20)));
            PersonalData::SetFatherOcup(p.personal.socioeconomico, static_cast<uint8_t>(inteiro(0, 5)));
            PersonalData::SetMotherOcup(p.personal.socioeconomico, static_cast<uint8_t>(inteiro(0, 5)));
            PersonalData::SetWealth(p.personal.socioeconomico, static_cast<uint8_t>(inteiro(0, 16)));
            PersonalData::SetHouseQnt(p.personal.socioeconomico, static_cast<uint8_t>(inteiro(1, 8)));

            // notas: a "habilidade" do participante varia o desempenho em todas as areas, como sao dados fcticios iam ficar todos perto da media, eh uma forma de deixar mais "real"
            const float habilidade = (uni(rng) + uni(rng)) * 0.5f - 0.5f;  // -0.5 .. 0.5

            for (int a = 0; a < 4; ++a) {
                const float prob = std::clamp(kAreasProva[a].baseAcerto + habilidade * 0.5f + ajuste, 0.05f, 0.95f);
                const uint16_t p1 = bitsAleatorios(rng, 16, prob);  // questoes 01-16
                const uint16_t p2 = bitsAleatorios(rng, 16, prob);  // questoes 17-32
                const uint16_t p3 = bitsAleatorios(rng, 13, prob);  // questoes 33-45 (3 bits extras ficam 0)
                ScoreData::SetExam(p.score, kAreasProva[a].area, p1, p2, p3);
            }

            // Redacao: 0 a 1000, de 20 em 20.
            //  (Atribuicao direta ao campo: o setter do nucleo esta com o nome ScoreData::GetEssay(Score&, uint16_t).)
            int redacao = static_cast<int>(600.0f + habilidade * 400.0f + ajuste * 600.0f) + inteiro(-60, 60);
            redacao = std::clamp((redacao / 20) * 20, 0, 1000);
            p.score.essay = static_cast<uint16_t>(redacao);

            lista[uf].push_back(p);
        }
        return lista;
    }

    //FONTE DOS DADOS: devolve os participantes de uma UF (ufIdx = indice em kUfs) em um ano (24, 25...).
    //Hoje vem da amostra ficticia (uma por ano, gerada so na primeira vez que o ano e pedido).
    //TODO: trocar pela leitura do arquivo daquele ano e estado
    //quando o grupo do nucleo definir como acessar (funcao, Request/send ou arquivo direto).
    const std::vector<Participant>& participantesDaUf(int ano, int ufIdx) {
        if (ano == 25) {
            static const ParticipantesPorUf amostra25 = participantesFicticios(kAmostra, 25);
            return amostra25[ufIdx];
        }
        static const ParticipantesPorUf amostra24 = participantesFicticios(kAmostra, 24);
        return amostra24[ufIdx];
    }

    //calcula tudo que a tela mostra para o filtro escolhido, percorrendo so as UFs que passam nele.
    //Acertos e redacao sao calculados de verdade (usando as funções do nucleo, etc) o resto ainda e ficticio:
    //inscritos/presentes vem da tabela kUfs (TODO: fonte real) e a nota por area acompanha a variacao dos acertos.
    EnemStats calcularEstatisticas(const Filtro& filtro) {
        EnemStats s{};
        s.ano = 2000 + filtro.ano;

        for (int a = 0; a < 4; ++a) {
            s.areas[a] = { kAreasProva[a].nome, 0.0f, kQuestoes, kAreasProva[a].notaBase };
        }
        s.areas[4] = { "Redação", 0.0f, 0, 0.0f };

        // reais: soma acertos e redacao usando as funcoes do nucleo
        double somaAcertos[4] = { 0, 0, 0, 0 };
        double somaRedacao = 0;
        int n = 0;

        for (int i = 0; i < kQtdUfs; ++i) {
            if (!ufPassa(filtro, i)) continue;

            // inscritos e presentes da UF (ficticio)
            s.inscritos += kUfs[i].inscritosMil * 1000;
            s.presentes += kUfs[i].presentesMil * 1000;

            // acertos e redacao dos participantes da UF
            for (const Participant& p : participantesDaUf(filtro.ano, i)) {
                for (int a = 0; a < 4; ++a) {
                    somaAcertos[a] += ScoreData::GetExam(p.score, kAreasProva[a].area);
                }
                somaRedacao += ScoreData::GetEssay(p.score);
                ++n;
            }
        }
        s.ausentes = s.inscritos - s.presentes;
        if (n == 0) return s;

        for (int a = 0; a < 4; ++a) {
            const float media = static_cast<float>(somaAcertos[a] / n);
            const float esperado = kAreasProva[a].baseAcerto * kQuestoes;
            s.areas[a].acertosMedios = media;
            s.areas[a].notaMedia = kAreasProva[a].notaBase + (media - esperado) * 9.0f;  // ficticia
        }
        s.areas[4].notaMedia = static_cast<float>(somaRedacao / n);  // media da redacao
        return s;
    }

    // --- opcoes dos filtros ---
    const char* kAnos[]     = { "2024", "2025" };
    const int   kAnosValor[] = { 24, 25 };   // mesmo formato do files_manager (ano com 2 digitos)
    const char* kRegioes[]  = { "Todas", "Norte", "Nordeste", "Centro-Oeste", "Sudeste", "Sul" };
    const char* kAreasFiltro[] = { "Todas", "Linguagens", "Ciências Humanas",
                                "Ciências da Natureza", "Matemática" };

    // Estado dos filtros.
    int g_anoSel    = 0;
    int g_regiaoSel = 0;
    int g_estadoSel = 0;   // posicao na lista de estados visiveis (0 = "Todos")
    int g_areaSel   = 0;   // 0 = "Todas", 1..4 = area (mesma ordem de kAreasProva)
    int g_regiaoAnterior = 0;

    //monta a lista do combo de estado: "Todos" + UFs da regiao escolhida.
    //nomes[i] e o texto do combo e ufIdx[i] e o indice em kUfs (-1 para "Todos"). Devolve a quantidade.
    int montarEstados(int regiao, const char** nomes, int* ufIdx) {
        int n = 0;
        nomes[n] = "Todos";
        ufIdx[n] = -1;
        ++n;
        for (int i = 0; i < kQtdUfs; ++i) {
            if (regiao != 0 && kUfs[i].regiao != regiao) continue;
            nomes[n] = kUfs[i].sigla;
            ufIdx[n] = i;
            ++n;
        }
        return n;
    }

    // --- utilitarios ---
    //transforma 3900000 em "3.900.000", com pontos de milhar.
    void FormatInt(int v, char* out, size_t cap) {
        char raw[32];
        std::snprintf(raw, sizeof(raw), "%d", v);
        const int len = static_cast<int>(std::strlen(raw));
        size_t pos = 0;
        for (int i = 0; i < len && pos + 2 < cap; ++i) {
            if (i > 0 && (len - i) % 3 == 0) out[pos++] = '.';
            out[pos++] = raw[i];
        }
        out[pos] = '\0';
    }

    //transforma 25.4 em "25,4", com vírgula.
    void FormatDecimal(float v, char* out, size_t cap) {
        std::snprintf(out, cap, "%.1f", v);
        for (char* c = out; *c; ++c) {
            if (*c == '.') *c = ',';
        }
    }

    //escreve um texto numa posição, com tamanho e cor.
    void DrawText(ImDrawList* dl, float x, float y, float size, ImU32 col, const char* text) {
        dl->AddText(ImGui::GetFont(), size, ImVec2(x, y), col, text);
    }

    //escreve alinhado à direita. mede a largura do texto com CalcTextSizeA e recua essa largura.
    void DrawTextRight(ImDrawList* dl, float rightX, float y, float size, ImU32 col, const char* text) {
        const ImVec2 sz = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text);
        dl->AddText(ImGui::GetFont(), size, ImVec2(rightX - sz.x, y), col, text);
    }

    //desenha um retângulo arredondado com fundo e borda.
    void DrawPanel(ImDrawList* dl, ImVec2 min, ImVec2 max) {
        dl->AddRectFilled(min, max, kColPanel, 10.0f);
        dl->AddRect(min, max, kColBorder, 10.0f);
    }

    // --- filtros ---
    //Desenha o rótulo pequeno ("REGIÃO") e, logo abaixo, o combo do ImGui. SetCursorScreenPos posiciona o combo, SetNextItemWidth define a largura e ImGui::Combo desenha a caixa de seleção e atualiza o índice escolhido.

    void DrawFilter(ImDrawList* dl, const char* label, const char* id,
                    int* selected, const char* const* items, int count,
                    float x, float y, float width) {
        DrawText(dl, x, y, 13.0f, kColDim, label);
        ImGui::SetCursorScreenPos(ImVec2(x, y + 20.0f));
        ImGui::SetNextItemWidth(width);
        ImGui::Combo(id, selected, items, count);
    }

    // --- cartoes ---
    //Desenha um cartão: painel, rótulo pequeno, número grande e subtítulo. Se share for maior ou igual a 0, desenha também uma barrinha no rodapé. A barra de fundo é cinza e a de cima é preenchida na proporção de share. Para "Inscritos" passei -1, então não tem barra.

    void DrawStatCard(ImDrawList* dl, ImVec2 min, ImVec2 max, const char* label,
                    const char* bigValue, const char* subtitle,
                    float share /* 0..1, <0 = sem barra */, ImU32 barColor) {
        DrawPanel(dl, min, max);
        DrawText(dl, min.x + 20.0f, min.y + 16.0f, 13.0f, kColDim, label);
        DrawText(dl, min.x + 20.0f, min.y + 36.0f, 28.0f, kColTitle, bigValue);
        DrawText(dl, min.x + 20.0f, min.y + 72.0f, 14.0f, kColText, subtitle);

        if (share >= 0.0f) {
            const float bx0 = min.x + 20.0f;
            const float bx1 = max.x - 20.0f;
            const float by  = max.y - 18.0f;
            dl->AddRectFilled(ImVec2(bx0, by), ImVec2(bx1, by + 5.0f), kColTrack, 3.0f);
            dl->AddRectFilled(ImVec2(bx0, by), ImVec2(bx0 + (bx1 - bx0) * share, by + 5.0f),
                            barColor, 3.0f);
        }
    }

    // --- grafico de acertos ---
    /*
    desenha o painel esquerdo. pra cada área com questões:

    escreve o nome à esquerda e o valor ("25,4 / 45") à direita;
    desenha uma barra de fundo cinza;
    desenha por cima a barra verde com largura proporcional a acertosMedios / totalQuestoes. O std::clamp garante que ela fique entre 0 e 100%.

    destaque: indice da area escolhida no filtro (-1 = nenhuma). A area destacada ganha um fundo
    com borda e as outras ficam mais apagadas.

    y += rowH desce a posição para a próxima linha.
    */

    void DrawAcertosPanel(ImDrawList* dl, ImVec2 min, ImVec2 max, const EnemStats& s, int destaque) {
        DrawPanel(dl, min, max);
        const float x0 = min.x + 24.0f;
        const float x1 = max.x - 24.0f;

        DrawText(dl, x0, min.y + 18.0f, 18.0f, kColTitle, "Acertos médios por área");
        DrawText(dl, x0, min.y + 44.0f, 13.0f, kColDim, "Média de acertos sobre o total de questões da prova");

        float y = min.y + 86.0f;
        const float rowH = 52.0f;
        for (int i = 0; i < 5; ++i) {
            const AreaStat& a = s.areas[i];
            if (a.totalQuestoes <= 0) continue;  // Redacao nao tem acertos

            const bool ativa = (destaque < 0 || destaque == i);
            const ImU32 corNome  = ativa ? kColText  : kColDim;
            const ImU32 corValor = ativa ? kColTitle : kColDim;
            const ImU32 corBarra = ativa ? kColAccent : kColAccentDim;

            if (destaque == i) {
                dl->AddRectFilled(ImVec2(x0 - 12.0f, y - 8.0f), ImVec2(x1 + 12.0f, y + 46.0f), kColHighlight, 8.0f);
                dl->AddRect(ImVec2(x0 - 12.0f, y - 8.0f), ImVec2(x1 + 12.0f, y + 46.0f), kColHighBord, 8.0f);
            }

            char valor[48], media[16];
            FormatDecimal(a.acertosMedios, media, sizeof(media));
            std::snprintf(valor, sizeof(valor), "%s / %d", media, a.totalQuestoes);

            DrawText(dl, x0, y, 15.0f, corNome, a.nome);
            DrawTextRight(dl, x1, y, 15.0f, corValor, valor);

            const float by = y + 26.0f;
            const float fill = std::clamp(a.acertosMedios / static_cast<float>(a.totalQuestoes), 0.0f, 1.0f);
            dl->AddRectFilled(ImVec2(x0, by), ImVec2(x1, by + 12.0f), kColTrack, 6.0f);
            dl->AddRectFilled(ImVec2(x0, by), ImVec2(x0 + (x1 - x0) * fill, by + 12.0f), corBarra, 6.0f);

            y += rowH;
        }
    }

    // --- notas por area ---
    //Desenha o painel direito: uma linha por área, com o nome à esquerda, a nota à direita e uma linha separadora embaixo. É só informativo, sem barras.

    void DrawNotasPanel(ImDrawList* dl, ImVec2 min, ImVec2 max, const EnemStats& s) {
        DrawPanel(dl, min, max);
        const float x0 = min.x + 24.0f;
        const float x1 = max.x - 24.0f;

        DrawText(dl, x0, min.y + 18.0f, 18.0f, kColTitle, "Nota média por área");
        DrawText(dl, x0, min.y + 44.0f, 13.0f, kColDim, "Apenas informativo");

        float y = min.y + 86.0f;
        const float rowH = 42.0f;
        for (const AreaStat& a : s.areas) {
            char nota[16];
            FormatDecimal(a.notaMedia, nota, sizeof(nota));

            DrawText(dl, x0, y, 15.0f, kColText, a.nome);
            DrawTextRight(dl, x1, y - 2.0f, 18.0f, kColTitle, nota);
            dl->AddLine(ImVec2(x0, y + 26.0f), ImVec2(x1, y + 26.0f), kColBorder, 1.0f);

            y += rowH;
        }
    }

} 

// ============================================================================

void DrawEstatisticasScreen() {
    ImDrawList* dl = ImGui::GetWindowDrawList(); //desenhar na janela
    const ImVec2 origin = ImGui::GetWindowPos(); // canto superior esquerdo da janela
    const ImVec2 size = ImGui::GetWindowSize(); // tamanho da janela

    const float left     = origin.x + kMargin;
    const float contentW = size.x - 2.0f * kMargin;
    float y = origin.y + kTopOffset;

    // --- Cabecalho ---
    DrawText(dl, left, y, 30.0f, kColTitle, "Estatísticas do ENEM");
    DrawText(dl, left, y + 40.0f, 15.0f, kColText,
             "Presença, participação e desempenho por edição.");
    DrawTextRight(dl, left + contentW, y + 14.0f, 13.0f, kColWarn, "OBS: DADOS FICTÍCIOS (PROTÓTIPO)");
    y += 76.0f;

    // --- Filtros ---
    const float gap = 16.0f;
    const float filterW = std::min(220.0f, (contentW - 3.0f * gap) / 4.0f);
    float fx = left;
    DrawFilter(dl, "ANO / EDIÇÃO",     "##f_ano",    &g_anoSel,    kAnos,
               IM_ARRAYSIZE(kAnos),    fx, y, filterW); fx += filterW + gap;
    DrawFilter(dl, "REGIÃO",           "##f_regiao", &g_regiaoSel, kRegioes,
               IM_ARRAYSIZE(kRegioes), fx, y, filterW); fx += filterW + gap;

    // ao trocar a regiao, o estado volta para "Todos"
    if (g_regiaoSel != g_regiaoAnterior) {
        g_estadoSel = 0;
        g_regiaoAnterior = g_regiaoSel;
    }

    // lista de estados do combo: "Todos" + UFs da regiao escolhida
    const char* estadosNomes[kQtdUfs + 1];
    int estadosUf[kQtdUfs + 1];
    const int qtdEstados = montarEstados(g_regiaoSel, estadosNomes, estadosUf);
    if (g_estadoSel >= qtdEstados) g_estadoSel = 0;

    DrawFilter(dl, "ESTADO",           "##f_estado", &g_estadoSel, estadosNomes,
               qtdEstados,             fx, y, filterW); fx += filterW + gap;
    DrawFilter(dl, "ÁREA (ACERTOS)",   "##f_area",   &g_areaSel,   kAreasFiltro,
               IM_ARRAYSIZE(kAreasFiltro), fx, y, filterW);
    y += 20.0f + ImGui::GetFrameHeight() + 20.0f;

    // --- Estatisticas do filtro atual (so recalcula quando o filtro muda) ---
    static Filtro filtroCalculado = { -1, -1, -2 };  // valor impossivel: forca o primeiro calculo
    static EnemStats stats;
    const Filtro filtro = { kAnosValor[g_anoSel], g_regiaoSel, estadosUf[g_estadoSel] };
    if (filtro.ano != filtroCalculado.ano || filtro.regiao != filtroCalculado.regiao || filtro.uf != filtroCalculado.uf) {
        stats = calcularEstatisticas(filtro);
        filtroCalculado = filtro;
    }

    // --- Cartoes: inscritos / presentes / ausentes ---
    const float cardH = 112.0f;
    const float cardW = (contentW - 2.0f * gap) / 3.0f;

    char inscritos[32], presentes[32], ausentes[32];
    char pctPresentes[16], pctAusentes[16];
    FormatInt(stats.inscritos, inscritos, sizeof(inscritos));
    FormatInt(stats.presentes, presentes, sizeof(presentes));
    FormatInt(stats.ausentes,  ausentes,  sizeof(ausentes));

    const float shareP = stats.inscritos > 0 ? static_cast<float>(stats.presentes) / stats.inscritos : 0.0f;
    const float shareA = stats.inscritos > 0 ? static_cast<float>(stats.ausentes)  / stats.inscritos : 0.0f;
    FormatDecimal(shareP * 100.0f, pctPresentes, sizeof(pctPresentes));
    FormatDecimal(shareA * 100.0f, pctAusentes,  sizeof(pctAusentes));

    char subP[48], subA[48];
    std::snprintf(subP, sizeof(subP), "%s%% dos inscritos", pctPresentes);
    std::snprintf(subA, sizeof(subA), "%s%% dos inscritos", pctAusentes);

    DrawStatCard(dl, ImVec2(left, y), ImVec2(left + cardW, y + cardH),
                 "INSCRITOS", inscritos, "participantes na edição", -1.0f, kColAccent);
    DrawStatCard(dl, ImVec2(left + cardW + gap, y), ImVec2(left + 2.0f * cardW + gap, y + cardH),
                 "PRESENTES", presentes, subP, shareP, kColAccent);
    DrawStatCard(dl, ImVec2(left + 2.0f * (cardW + gap), y), ImVec2(left + contentW, y + cardH),
                 "AUSENTES", ausentes, subA, shareA, kColWarn);
    y += cardH + gap;

    // --- Paineis: grafico de acertos (esq.) + notas por area (dir.) ---
    const float bottom = std::max(y + kPainelAltura, origin.y + size.y - kMargemInferior);
    const float leftW  = contentW * 0.58f;

    DrawAcertosPanel(dl, ImVec2(left, y), ImVec2(left + leftW, bottom), stats, g_areaSel - 1);
    DrawNotasPanel(dl, ImVec2(left + leftW + gap, y), ImVec2(left + contentW, bottom), stats);
}
