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
	constexpr int qtdUF = sizeof(ufs) / sizeof(ufs[0]);

	int anoSelecionado = 25;
	int regiaoSel = 0;
	int estadoSel = 0;
	int tipoSel = 0;
	int valorSel = 0;
	std::vector<Participant> participantesCache;
	int anoCache = -1;
	int estadoCache = -2;
	bool requisicaoPendente = false;
	int anoPendente = -1;
	int estadoPendente = -2;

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

	void Text(ImDrawList* dl, float x, float y, float size, ImU32 color, const char* text) {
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

	bool ArquivoDisponivel(const std::string& caminho) {
		std::ifstream arquivo(caminho, std::ios::binary);
		return arquivo.is_open();
	}

	int MontarAnosDisponiveis(const char** nomes, int* valores) {
		static const char* nomesAnos[] = { "2024", "2025" };
		static const int valoresAnos[] = { 24, 25 };
		int quantidade = 0;

		for (int i = 0; i < 2; ++i) {
			const std::string ano = std::to_string(valoresAnos[i]);
			const std::string prefixo = "files/";

			if (!ArquivoDisponivel(prefixo + "enem_social_" + ano + ".dat") ||
				!ArquivoDisponivel(prefixo + "enem_social_header_" + ano + ".dat") ||
				!ArquivoDisponivel(prefixo + "enem_results_" + ano + ".dat") ||
				!ArquivoDisponivel(prefixo + "enem_results_header_" + ano + ".dat")) {
				continue;
			}

			nomes[quantidade] = nomesAnos[i];
			valores[quantidade] = valoresAnos[i];
			++quantidade;
		}

		return quantidade;
	}

	int MontarEstados(int regiao, const char** nomes, int* indices) {
		int n = 0;

		nomes[n] = "Todos";
		indices[n++] = -1;

		for (int i = 0; i < qtdUF; ++i) {
			if (regiao != 0 && ufs[i].regiao != regiao)
				continue;

			nomes[n] = ufs[i].nome;
			indices[n++] = ufIndex(ufs[i].nome);
		}
		return n;
	}

	void MontarValores(int tipo, const char** nomes, uint8_t* valores, int& quantidade) {

		quantidade = 0;

		if (tipo == 0) {
			nomes[0] = "Masculino"; valores[0] = 0;
			nomes[1] = "Feminino";  valores[1] = 1;
			quantidade = 2;
		}
		else if (tipo == 1) {
			nomes[0] = "Pública"; valores[0] = 0;
			nomes[1] = "Privada"; valores[1] = 1;
			quantidade = 2;
		}
		else if (tipo == 2) {
			nomes[0] = "Não"; valores[0] = 0;
			nomes[1] = "Sim"; valores[1] = 1;
			quantidade = 2;
		}
		else if (tipo == 3) {
			nomes[0] = "Já concluiu";                      valores[0] = 0;
			nomes[1] = "Concluirá neste ano";              valores[1] = 1;
			nomes[2] = "Concluirá após este ano";          valores[2] = 2;
			nomes[3] = "Não concluiu e não está cursando"; valores[3] = 3;
			quantidade = 4;
		}
		else if (tipo == 4) {
			nomes[0] = "Não declarado"; valores[0] = 0;
			nomes[1] = "Branca";        valores[1] = 1;
			nomes[2] = "Preta";         valores[2] = 2;
			nomes[3] = "Parda";         valores[3] = 3;
			nomes[4] = "Amarela";       valores[4] = 4;
			nomes[5] = "Indígena";      valores[5] = 5;
			nomes[6] = "Não dispõe da informação"; valores[6] = 6;
			quantidade = 7;
		}
		else if (tipo == 5) {
			nomes[0] = "Não informado";                  valores[0] = 0;
			nomes[1] = "Brasileira";                     valores[1] = 1;
			nomes[2] = "Brasileira naturalizada";        valores[2] = 2;
			nomes[3] = "Estrangeira";                    valores[3] = 3;
			nomes[4] = "Brasileira nascida no exterior"; valores[4] = 4;
			quantidade = 5;
		}
		else if (tipo == 6) {
			static const char* faixas[] = {
				"Menor de 17 anos", "17 anos", "18 anos", "19 anos", "20 anos",
				"21 anos", "22 anos", "23 anos", "24 anos", "25 anos",
				"26 a 30 anos", "31 a 35 anos", "36 a 40 anos", "41 a 45 anos",
				"46 a 50 anos", "51 a 55 anos", "56 a 60 anos", "61 a 65 anos",
				"66 a 70 anos", "Mais de 70 anos"
			};

			for (int i = 0; i < 20; ++i) {
				nomes[i] = faixas[i];
				valores[i] = static_cast<uint8_t>(i + 1);
			}

			quantidade = 20;
		}
		else if (tipo == 7) {
			static const char* faixas[] = {
				"Nenhuma renda",
				"Até 1 salário mínimo",
				"Mais de 1 até 1,5 salários mínimos",
				"Mais de 1,5 até 2 salários mínimos",
				"Mais de 2 até 2,5 salários mínimos",
				"Mais de 2,5 até 3 salários mínimos",
				"Mais de 3 até 4 salários mínimos",
				"Mais de 4 até 5 salários mínimos",
				"Mais de 5 até 6 salários mínimos",
				"Mais de 6 até 7 salários mínimos",
				"Mais de 7 até 8 salários mínimos",
				"Mais de 8 até 9 salários mínimos",
				"Mais de 9 até 10 salários mínimos",
				"Mais de 10 até 12 salários mínimos",
				"Mais de 12 até 15 salários mínimos",
				"Mais de 15 até 20 salários mínimos",
				"Mais de 20 salários mínimos"
			};

			for (int i = 0; i < 17; ++i) {
				nomes[i] = faixas[i];
				valores[i] = static_cast<uint8_t>(i);
			}

			quantidade = 17;
		}
	}

	// Ligar esta função ao files_manager.
	// Ela deve retornar os participantes do ano/região/UF selecionados.
	bool ObterParticipantes(int ano, int regiao, int uf, const Participant*& dados, size_t& total) {
		dados = nullptr;
		total = 0;

		const int estadoRequisitado = uf < 0 ? 255 : uf;
		if (anoCache == ano && estadoCache == estadoRequisitado) {
			requisicaoPendente = false;
			dados = participantesCache.data();
			total = participantesCache.size();
			return total > 0;
		}

		Request resposta = receive(5);

		if (resposta.id == 1 && resposta.year == ano &&
			resposta.state == estadoRequisitado && resposta.requiredData == 255) {
			requisicaoPendente = false;

			ifstream responseFile("files/connection1.dat", std::ios::binary);
			if (!responseFile.is_open())
				return false;

			vector<Participant> participantesRecebidos;
			Participant partBuffer{};

			while (responseFile.read((char*)&partBuffer, sizeof(Participant))) {
				participantesRecebidos.push_back(partBuffer);
			}

			if (responseFile.bad())
				return false;

			responseFile.close();

			participantesCache.swap(participantesRecebidos);
			anoCache = ano;
			estadoCache = estadoRequisitado;
			dados = participantesCache.data();
			total = participantesCache.size();
			return total > 0;
		}

		if (!requisicaoPendente || anoPendente != ano || estadoPendente != estadoRequisitado) {
			Request novaRequisicao = { 5, (uint8_t)ano, (uint8_t)estadoRequisitado, 255 };
			if (send(1, novaRequisicao) != ReturnCode::SUCCESS) {
				requisicaoPendente = false;
				return false;
			}

			requisicaoPendente = true;
			anoPendente = ano;
			estadoPendente = estadoRequisitado;
		}

		return false;
	}

	Resultado Calcular(int ano, int regiao, int uf, int tipo, int valor) {

		Resultado resultado;

		const Participant* participantes = nullptr;
		size_t total = 0;

		if (!ObterParticipantes(ano, regiao, uf, participantes, total))
			return resultado;
		
		const char* nomes[128];
		uint8_t valores[128];
		int quantidadeValores = 0;

		MontarValores(tipo, nomes, valores, quantidadeValores);

		if (valor >= quantidadeValores)
			return resultado;
		
		EstatNota* r = Est::Requisicao(tiposRequest[tipo], participantes, total, valores[valor]);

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

	const char* anosDisponiveis[2];
	int valoresAnosDisponiveis[2];
	const int quantidadeAnos = MontarAnosDisponiveis(anosDisponiveis, valoresAnosDisponiveis);
	if (quantidadeAnos == 0) {
		Text(dl, left, y, 15, TEXT, "Não há edições com todos os arquivos de dados necessários.");
		return;
	}

	int anoSel = 0;
	for (int i = 0; i < quantidadeAnos; ++i) {
		if (valoresAnosDisponiveis[i] == anoSelecionado) {
			anoSel = i;
			break;
		}
	}
	if (valoresAnosDisponiveis[anoSel] != anoSelecionado) {
		anoSel = quantidadeAnos - 1;
		anoSelecionado = valoresAnosDisponiveis[anoSel];
	}

	Filter(dl, "ANO / EDIÇÃO", "##ano", &anoSel, anosDisponiveis, quantidadeAnos, x, y, filterW);
	anoSelecionado = valoresAnosDisponiveis[anoSel];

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

	bool mudou = anoSelecionado != ultimoAno || regiaoSel != ultimaRegiao || indicesUF[estadoSel] != ultimoEstado || tipoSel != ultimoTipo || valorSel != ultimoValor;

	if (mudou) {
		resultado = Calcular(anoSelecionado, regiaoSel, indicesUF[estadoSel], tipoSel, valorSel);

		ultimoAno = anoSelecionado;
		ultimaRegiao = regiaoSel;
		ultimoEstado = indicesUF[estadoSel];
		ultimoTipo = tipoSel;
		ultimoValor = valorSel;
	}
	else if (requisicaoPendente) {
		resultado = Calcular(anoSelecionado, regiaoSel, indicesUF[estadoSel], tipoSel, valorSel);
	}

	char quantidade[32];
	char media[32];

	FormatInt(resultado.quantidade, quantidade, sizeof(quantidade));

	FormatDouble(resultado.media, media, sizeof(media));

	float cardW = (width - 2 * gap) / 3;
	float cardH = 112;

	Panel(dl, { left, y }, { left + cardW, y + cardH });

	Text(dl, left + 20, y + 16, 13, DIM, "PARTICIPANTES");

	Text(dl, left + 20, y + 36, 28, TITLE, quantidade);

	Text(dl, left + 20, y + 72, 14, TEXT, "participantes no filtro");

	float x2 = left + cardW + gap;

	Panel(dl, { x2, y }, { x2 + cardW, y + cardH });

	Text(dl, x2 + 20, y + 16, 13, DIM, "MÉDIA DE ACERTOS");

	Text(dl, x2 + 20, y + 36, 28, TITLE, media);

	Text(dl, x2 + 20, y + 72, 14, TEXT, "média nas quatro áreas");

	x2 += cardW + gap;

	Panel(dl, { x2, y }, { left + width, y + cardH });

	Text(dl, x2 + 20, y + 16, 13, DIM, tipos[tipoSel]);

	Text(dl, x2 + 20, y + 36, 20, TITLE, valoresNomes[valorSel]);

	Text(dl, x2 + 20, y + 72, 14, TEXT, "filtro selecionado");
}