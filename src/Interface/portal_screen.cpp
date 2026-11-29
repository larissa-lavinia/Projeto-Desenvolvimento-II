#include "Interface/portal_screen.hpp"
#include "Portal_de_Estudos/Portal_header.h"

#include "imgui.h"

namespace{
    
    PortalEstudos portal{};
    bool portalInicializado = false;
    int areaSelecionada = -1;
    int materiaSelecionada = -1;
    char* conteudoMateria = nullptr;


     void  DrawPortalHeader(ImDrawList* drawList, ImVec2 origin) {

        drawList->AddText(ImGui::GetFont(), 30.0f, ImVec2(origin.x + 64.0f, origin.y + 150.0f),
            IM_COL32(240, 245, 250, 255), "Portal");
        drawList->AddText(ImGui::GetFont(), 16.0f, ImVec2(origin.x + 64.0f, origin.y + 198.0f),
            IM_COL32(164, 179, 198, 255), "Selecione uma area para visualizar suas materias.");
     }


     void DrawPortalPanels(
        ImDrawList* drawList,
        ImVec2 origin,
        float inicioX,
        float topPanel,
        float basePanel,
        float panelWidth,
        float space
    ) {

            drawList -> AddRectFilled(ImVec2(origin.x + inicioX, origin.y + topPanel),
                                    ImVec2(origin.x + inicioX + panelWidth,  origin.y + basePanel),
                                    IM_COL32(38, 53, 72, 255),
                                    12.0f
                            );

            drawList -> AddRectFilled(ImVec2(origin.x + inicioX + panelWidth + space, origin.y + topPanel),
                                    ImVec2(origin.x + inicioX + 922.0f, origin.y + basePanel),
                                    IM_COL32(38, 53, 72, 255),
                                    12.0f
                            );


            drawList->AddText(ImGui::GetFont(), 16.0f, ImVec2(origin.x + inicioX + 16.0f, origin.y + 248.0f),
            IM_COL32(164, 179, 198, 255), "ÁREAS");


            drawList->AddText(ImGui::GetFont(), 16.0f, ImVec2(origin.x + inicioX + panelWidth + space + 16.0f, origin.y + 248.0f),
            IM_COL32(164, 179, 198, 255), "MATÉRIAS");
            
    }


    void ApplyButtonStyle(bool selected){

        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);

        ImGui::PushStyleColor(ImGuiCol_Button,
            selected ? ImVec4(0.20f, 0.72f, 0.60f, 1.0f)
                    : ImVec4(0.10f, 0.15f, 0.23f, 1.0f));

        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
            ImVec4(0.23f, 0.34f, 0.43f, 1.0f));

        ImGui::PushStyleColor(ImGuiCol_ButtonActive,
            ImVec4(0.18f, 0.58f, 0.51f, 1.0f));

        ImGui::PushStyleColor(ImGuiCol_Text,
            selected ? ImVec4(0.04f, 0.10f, 0.13f, 1.0f)
                    : ImVec4(0.84f, 0.88f, 0.93f, 1.0f));
     }


}

void DrawPortalScreen() {

    if(!portalInicializado){
        portal = iniciarPortalEstudos();
        portalInicializado = true;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetWindowPos();
    const ImVec2 windowSize = ImGui::GetWindowSize();

    // Dimensões e posicionamento dos painéis
    const float topPanel = 230.0f;
    const float basePanel =  windowSize.y - 32.0f;
    const float panelWidth = 452.0f;
    const float space =  18.0f;
    const float inicioX = 48.0f;



     DrawPortalHeader(drawList, origin);


     if(materiaSelecionada >= 0){

            const  Materia& materia = portal.areas[areaSelecionada].materias[materiaSelecionada];

            ImGui::SetCursorPos(ImVec2(64.0f,280.0f));


            if(ImGui::Button("Voltar",ImVec2(110.0f,40.0f))){

                liberarTextoLido(conteudoMateria);
                materiaSelecionada = -1;
            }
        
            ImGui::SetCursorPos(ImVec2(64.0f, 340.0f));

            ImGui::PushStyleColor(
                ImGuiCol_ChildBg,
                ImVec4(0.18f, 0.20f, 0.23f, 1.0f)
            );


            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,12.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(20.0f, 20.0f));

            ImGui::BeginChild("ConteudoMateria",ImVec2(windowSize.x - 128.0f, windowSize.y - 380.0f),
                                true );
            
            ImGui::SetWindowFontScale(1.4f);

            ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.75f, 1.0f),
                                "%s", materia.nome);

        ImGui::SetWindowFontScale(1.0f);
        
            ImGui::Separator();
            ImGui::Spacing();

            if(conteudoMateria != nullptr){
                ImGui::SetWindowFontScale(1.15f);
                ImGui::TextWrapped("%s", conteudoMateria);

                ImGui::SetWindowFontScale(1.0f);
            }
            else{
                ImGui::TextWrapped("Nao foi possivel abrir o arquivo desta materia.");
            }

            ImGui::EndChild();

            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor();

            return;
     }




     DrawPortalPanels(
        drawList, origin,
        inicioX, topPanel, basePanel,
        panelWidth, space
    );

   
    
    ImGui::SetCursorPos(ImVec2(inicioX + 16.0f, 280.0f));
   
    ImGui::PushID("areas");

   for (int i = 0; i < portal.totalAreas; i++) {

        ImGui::SetCursorPosX(inicioX + 16.0f);

        const bool selected = (areaSelecionada == i);


        ApplyButtonStyle(selected);


        ImGui::PushID(i);

        if (ImGui::Button(portal.areas[i].nome, ImVec2(panelWidth - 32.0f, 40.0f))) {
            areaSelecionada = i;
             materiaSelecionada = -1;
        }

        ImGui::PopID();
        

        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar();

        ImGui::Spacing();
  }
  
    ImGui::PopID();



    if (areaSelecionada >= 0 && areaSelecionada < portal.totalAreas) {

        const Area& area = portal.areas[areaSelecionada];

        ImGui::SetCursorPos(
            ImVec2(inicioX + panelWidth + space + 16.0f, 280.0f)
        );

      
        ImGui::PushID("materias"); 

        for (int i = 0; i < area.totalMaterias; i++) {

            ImGui::SetCursorPosX(inicioX + panelWidth + space + 16.0f);

            const bool selected = (materiaSelecionada == i);

            ApplyButtonStyle(selected);

            
            ImGui::PushID(i);
            
            if(ImGui::Button(
                    area.materias[i].nome,
                ImVec2(panelWidth - 32.0f, 40.0f)
                )){
                    liberarTextoLido(conteudoMateria);

                    materiaSelecionada = i;
                    conteudoMateria = lerConteudoDoArquivo(area.materias[i]);
                };
                

                ImGui::PopID(); 

                ImGui::PopStyleColor(4); 
                ImGui::PopStyleVar();
                ImGui::Spacing();
        }
        
         ImGui::PopID();
    }


}
