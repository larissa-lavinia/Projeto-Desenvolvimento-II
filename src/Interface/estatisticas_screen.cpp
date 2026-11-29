#include "Interface/estatisticas_screen.hpp"

#include "imgui.h" 
#include "nucleo/estruturas.hpp"
#include "../Estatisticas/Estatisticas.h"
#include "../Arquivo/files_manager.hpp"

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <fstream>
#include <vector>

#include <iostream>

using namespace std;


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

	const ImU32 TITLE = IM_COL32(240, 245, 250, 255);
	const ImU32 TEXT = IM_COL32(164, 179, 198, 255);
	const ImU32 DIM = IM_COL32(112, 132, 155, 255);
	const ImU32 ACCENT = IM_COL32(91, 224, 190, 255);
	const ImU32 PANEL = IM_COL32(255, 255, 255, 10);
	const ImU32 BORDER = IM_COL32(255, 255, 255, 28);

	constexpr float MARGIN = 64.0f;

	const char* anos[] = { "2024", "2025" };
	const int anosValor[] = { 24, 25 };

	const char* regioes[] = {
		"Todas", "Norte", "Nordeste",
		"Centro-Oeste", "Sudeste", "Sul"
	};

	const char* tipos[] = {
		"Sexo", "Escola", "Treineiro", "Ensino médio",
		"Raça/cor", "Nacionalidade", "Idade", "Renda"
    };

	const char* tiposRequest[] = {
		"sexo", "escola", "treineiro", "ensino_medio",
		"raca/cor", "nacionalidade", "idade", "renda"
    };

	struct UF {
		const char* nome;
        int regiao;
        int inscritosMil;
        int presentesMil;
    };

	const UF ufs[] = {
		{"AC",1},{"AL",2},{"AP",1},{"AM",1},{"BA",2},
		{"CE",2},{"DF",3},{"ES",4},{"GO",3},{"MA",2},
		{"MT",3},{"MS",3},{"MG",4},{"PA",1},{"PB",2},
		{"PR",5},{"PE",2},{"PI",2},{"RJ",4},{"RN",2},
		{"RS",5},{"RO",1},{"RR",1},{"SC",5},{"SP",4},
		{"SE",2},{"TO",1}
    };
    constexpr int kQtdUfs = IM_ARRAYSIZE(kUfs);

	constexpr int qtdUF = sizeof(ufs) / sizeof(ufs[0]);

	int anoSel = 0;
	int regiaoSel = 0;
	int estadoSel = 0;
	int tipoSel = 0;
	int valorSel = 0;

	struct Resultado {
		int quantidade = 0;
		double media = 0;
    };

	void FormatInt(int v, char* out, size_t size) {
		char temp[32];
		std::snprintf(temp, sizeof(temp), "%d", v);

		int len = std::strlen(temp);
		int p = 0;

		for (int i = 0; i < len && p < static_cast<int>(size) - 1; ++i) {
			if (i > 0 && (len - i) % 3 == 0)
				out[p++] = '.';

			out[p++] = temp[i];
    }

		out[p] = '\0';
        }

	void FormatDouble(double v, char* out, size_t size) {
		std::snprintf(out, size, "%.1f", v);

		for (char* p = out; *p; ++p)
			if (*p == '.')
				*p = ',';
    }

	void Text(ImDrawList* dl, float x, float y,	float size, ImU32 color, const char* text) {
		dl->AddText(ImGui::GetFont(), size, { x, y }, color, text);
	}

	void TextRight(ImDrawList* dl, float x, float y, float size, ImU32 color, const char* text) {
		ImVec2 s = ImGui::GetFont()->CalcTextSizeA(
			size, FLT_MAX, 0, text
		);

		dl->AddText(
			ImGui::GetFont(),
			size,
			{ x - s.x, y },
			color,
			text
		);
	}

	void Panel(ImDrawList* dl, ImVec2 min, ImVec2 max) {
		dl->AddRectFilled(min, max, PANEL, 10);
		dl->AddRect(min, max, BORDER, 10);
	}

	void Filter(ImDrawList* dl, const char* label, const char* id, int* value, const char* const* items, int count, float x, float y, float width) {

		Text(dl, x, y, 13, DIM, label);

		ImGui::SetCursorScreenPos({ x, y + 20 });
		ImGui::SetNextItemWidth(width);
		ImGui::Combo(id, value, items, count);
            }

	int MontarEstados(int regiao, const char** nomes, int* indices) {
		int n = 0;

		nomes[n] = "Todos";
		indices[n++] = -1;

		for (int i = 0; i < qtdUF; ++i) {
			if (regiao != 0 && ufs[i].regiao != regiao)
				continue;

			nomes[n] = ufs[i].nome;
			indices[n++] = i;
        }
        static const ParticipantesPorUf amostra24 = participantesFicticios(kAmostra, 24);
        return amostra24[ufIdx];
    }

		return n;
        }
        s.areas[4] = { "Redação", 0.0f, 0, 0.0f };

	void MontarValores(int tipo, const char** nomes, uint8_t* valores, int& quantidade) {

		quantidade = 0;

		if (tipo == 0) {
			nomes[0] = "Masculino"; valores[0] = 1;
			nomes[1] = "Feminino";  valores[1] = 2;
			quantidade = 2;
                }
		else if (tipo == 1) {
			nomes[0] = "Pública"; valores[0] = 1;
			nomes[1] = "Privada"; valores[1] = 2;
			quantidade = 2;
            }
		else if (tipo == 2) {
			nomes[0] = "Não"; valores[0] = 0;
			nomes[1] = "Sim"; valores[1] = 1;
			quantidade = 2;
        }
		else if (tipo == 3) {
			nomes[0] = "Concluído"; valores[0] = 1;
			nomes[1] = "Cursando";  valores[1] = 2;
			quantidade = 2;
        }
		else if (tipo == 4) {
			nomes[0] = "Não declarado"; valores[0] = 0;
			nomes[1] = "Branca";        valores[1] = 1;
			nomes[2] = "Preta";         valores[2] = 2;
			nomes[3] = "Parda";         valores[3] = 3;
			nomes[4] = "Amarela";       valores[4] = 4;
			nomes[5] = "Indígena";      valores[5] = 5;
			quantidade = 6;
    }
		else if (tipo == 5) {
			nomes[0] = "Brasileira";   valores[0] = 1;
			nomes[1] = "Naturalizado"; valores[1] = 2;
			nomes[2] = "Estrangeira";  valores[2] = 3;
			quantidade = 3;
		}
		else if (tipo == 6) {
			static char idades[91][16];

			for (int i = 0; i <= 90; ++i) {
				int idade = i + 10;
				std::snprintf(idades[i], sizeof(idades[i]),
					"%d anos", idade);

				nomes[i] = idades[i];
				valores[i] = static_cast<uint8_t>(idade);
			}

			quantidade = 91;
		}
		else if (tipo == 7) {
			nomes[0] = "Até 1 salário";       valores[0] = 1;
			nomes[1] = "1 a 2 salários";      valores[1] = 2;
			nomes[2] = "2 a 5 salários";      valores[2] = 3;
			nomes[3] = "5 a 10 salários";    valores[3] = 4;
			nomes[4] = "10 a 20 salários";   valores[4] = 5;
			nomes[5] = "Mais de 20 salários"; valores[5] = 6;
			quantidade = 6;
        }
        return n;
    }

	// Ligar esta função ao files_manager.
	// Ela deve retornar os participantes do ano/região/UF selecionados.
	bool ObterParticipantes(int ano, int regiao, int uf, Participant* dados, size_t& total) {
		dados = nullptr;
		total = 0;

		Request request = receive(5);

		if (request.requiredData == 255) {
			ifstream response("files/connection1.dat", std::ios::binary);

			if (!response.is_open())
				return false;

			vector<Participant> filtredParticipants;
			Participant partBuffer{};

			while (response.read((char*)&partBuffer, sizeof(Participant))) {
				filtredParticipants.push_back(partBuffer);
    }

			if (response.bad())
				return false;

			response.close();

			total = filtredParticipants.size();

			if (total == 0)
				return false;

			dados = new Participant[total];

			std::copy(filtredParticipants.begin(), filtredParticipants.end(), dados);

			return true;
        }
		else {
			Request newRequest = { 5, (uint8_t)ano, (uint8_t)uf, 255 };
			if (send(1, newRequest) != ReturnCode::SUCCESS)
				return false;
    }

		return false;
    }

	Resultado Calcular(int ano, int regiao, int uf, int tipo, int valor) {

		Resultado resultado;

		Participant* participantes = nullptr;
		size_t total = 0;

		if (!ObterParticipantes(ano, regiao, uf, participantes, total))
			return resultado;

		const char* nomes[128];
		uint8_t valores[128];
		int quantidadeValores = 0;

		MontarValores(tipo, nomes, valores, quantidadeValores);

		if (valor >= quantidadeValores)
			return resultado;

		EstatNota* r = Est::Requisicao( tiposRequest[tipo],	participantes, total, valores[valor]);

		if (!r)
			return resultado;

		resultado.quantidade = r->quantidade;
		resultado.media = r->media;

		delete r;

		return resultado;
        }

    }

void DrawEstatisticasScreen() {

	ImDrawList* dl = ImGui::GetWindowDrawList();

	ImVec2 origin = ImGui::GetWindowPos();
	ImVec2 size = ImGui::GetWindowSize();

	float left = origin.x + MARGIN;
	float width = size.x - 2 * MARGIN;
	float y = origin.y + 100;

	Text(dl, left, y, 30, TITLE, "Estatísticas do ENEM");
	Text(dl, left, y + 40, 15, TEXT, "Participação e desempenho por edição.");

	y += 76;

	float gap = 16;
	float filterW = (width - 3 * gap) / 4;
	float x = left;

	Filter(dl, "ANO / EDIÇÃO", "##ano",	&anoSel, anos, 2, x, y, filterW);

	x += filterW + gap;

	Filter(dl, "REGIÃO", "##regiao", &regiaoSel, regioes, 6, x, y, filterW);

	x += filterW + gap;

	static const char* estados[qtdUF + 1];
	static int indicesUF[qtdUF + 1];
	static int regiaoAnterior = -1;

	if (regiaoSel != regiaoAnterior) {
		estadoSel = 0;
		regiaoAnterior = regiaoSel;
            }

	int qtdEstados = MontarEstados(regiaoSel, estados, indicesUF);

	Filter(dl, "ESTADO", "##estado", &estadoSel, estados, qtdEstados, x, y, filterW);

	x += filterW + gap;

	Filter(dl, "ESTATÍSTICA", "##tipo", &tipoSel, tipos, 8, x, y, filterW);

	y += 20 + ImGui::GetFrameHeight() + 20;

	static const char* valoresNomes[128];
	static uint8_t valoresCodigo[128];

	int qtdValores = 0;

	MontarValores(tipoSel, valoresNomes, valoresCodigo, qtdValores);

	if (valorSel >= qtdValores)
		valorSel = 0;

	Filter(dl, "VALOR", "##valor", &valorSel, valoresNomes, qtdValores, left, y, filterW);

	y += 20 + ImGui::GetFrameHeight() + 20;

	static int ultimoAno = -1;
	static int ultimaRegiao = -1;
	static int ultimoEstado = -2;
	static int ultimoTipo = -1;
	static int ultimoValor = -1;

	static Resultado resultado;

	bool mudou = anoSel != ultimoAno || regiaoSel != ultimaRegiao || indicesUF[estadoSel] != ultimoEstado || tipoSel != ultimoTipo || valorSel != ultimoValor;

	if (mudou) {
		resultado = Calcular(anosValor[anoSel], regiaoSel, indicesUF[estadoSel], tipoSel, valorSel );

		ultimoAno = anoSel;
		ultimaRegiao = regiaoSel;
		ultimoEstado = indicesUF[estadoSel];
		ultimoTipo = tipoSel;
		ultimoValor = valorSel;
    }

	char quantidade[32];
	char media[32];

	FormatInt(resultado.quantidade,	quantidade,	sizeof(quantidade));

	FormatDouble(resultado.media, media, sizeof(media));

	float cardW = (width - 2 * gap) / 3;
	float cardH = 112;

	Panel(dl,{ left, y }, { left + cardW, y + cardH });

	Text(dl, left + 20, y + 16, 13,	DIM, "PARTICIPANTES");

	Text(dl, left + 20, y + 36, 28,	TITLE, quantidade);

	Text(dl, left + 20, y + 72, 14,	TEXT, "participantes no filtro");

    // --- Filtros ---
    const float gap = 16.0f;
    const float filterW = std::min(220.0f, (contentW - 3.0f * gap) / 4.0f);
    float fx = left;
    DrawFilter(dl, "ANO / EDIÇÃO",     "##f_ano",    &g_anoSel,    kAnos,
               IM_ARRAYSIZE(kAnos),    fx, y, filterW); fx += filterW + gap;
    DrawFilter(dl, "REGIÃO",           "##f_regiao", &g_regiaoSel, kRegioes,
               IM_ARRAYSIZE(kRegioes), fx, y, filterW); fx += filterW + gap;

	float x2 = left + cardW + gap;

	Panel(dl, { x2, y }, { x2 + cardW, y + cardH });

	Text(dl, x2 + 20, y + 16, 13, DIM, "MÉDIA DE ACERTOS");

	Text(dl, x2 + 20, y + 36, 28, TITLE, media);

	Text(dl, x2 + 20, y + 72, 14, TEXT, "média nas quatro áreas");

    char inscritos[32], presentes[32], ausentes[32];
    char pctPresentes[16], pctAusentes[16];
    FormatInt(stats.inscritos, inscritos, sizeof(inscritos));
    FormatInt(stats.presentes, presentes, sizeof(presentes));
    FormatInt(stats.ausentes,  ausentes,  sizeof(ausentes));

	x2 += cardW + gap;

	Panel(dl, { x2, y }, { left + width, y + cardH });

	Text(dl, x2 + 20, y + 16, 13, DIM, tipos[tipoSel]);

	Text(dl, x2 + 20, y + 36, 20, TITLE, valoresNomes[valorSel]);

	Text(dl, x2 + 20, y + 72, 14, TEXT, "filtro selecionado");
}
