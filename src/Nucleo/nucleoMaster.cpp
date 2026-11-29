#include "nucleoMaster.hpp"

#include "estruturas.hpp"
#include "../Arquivo/files_manager.hpp"

#include <fstream>

void Estatistica(Request request) {
	request.id = 1;
	returnData(request);
	send(5, request);
};


void Nucleo::Listener() {
	Request request = receive(1);

	switch (request.id) {
	case 5:
		Estatistica(request);
		break;
	}
}
 