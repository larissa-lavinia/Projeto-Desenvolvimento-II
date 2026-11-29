#include "nucleoMaster.hpp"

#include "estruturas.hpp"
#include "../Arquivo/files_manager.hpp"

#include <fstream>
#include <iostream>

void Estatistica(Request request) {
	request.id = 1;
	ReturnCode code = returnData(request);
	if(code) std::cout << "RETURN DATA CODE (" << code << ")" << std::endl;
	send(5, request);
};


void Nucleo::Listener() {
	Request request = receive(1);
	if (request.id == 5 && request.requiredData == 255) {
		Estatistica(request);
	}
}
 