#include "threadpool.h"

#include <cstdlib>
#include <iostream>

class store { 

};

int main(int argc, char** argv) {
	std::cout << "I'm starting to be ready!" << std::endl;
	if (argc != 4) {
		std::cerr << "Wrong number of params\n";
		return 1;
	}
	std::string addressesFile = argv[1];
	std::string port = argv[2];
	int maxNumThreads = std::stoi(argv[3]);

	return EXIT_SUCCESS;
}
