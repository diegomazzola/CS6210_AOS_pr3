#include "threadpool.h"

#include <cstdlib>
#include <iostream>
#include <fstream>
#include <vector>
#include "vendor.h"




class store { 
	public:
		store (std::vector<Vendor> vendors) :
			vendors_(vendors){}
	private:
		std::vector<Vendor> vendors_;

};

std::vector<Vendor> getVendorsFromConfig(std::string fileName){
	std::cout << "Getting vendors from config" << std::endl;
	std::vector<Vendor> vendors; 
	std::ifstream file(fileName);
	if (!file.is_open()){
		std::cout << "File could not be opened" << std::endl;
		return vendors;
	}
	std::string line;
	Vendor vendor; 

	while (std::getline(file, line)) {
		if (line.empty()) {
			continue;
		}
		if (line[0] == 'V') {
			//vendor = new Vendor(line.substring(7)); 
			std::cout << "vendor: " << line.substr(7) << std::endl;
		}
		else {
			//vendor.addServer(line.substring(1));
			std::cout << "server: " << line.substr(1) << std::endl;
		}
	}
	return vendors;
}

int main(int argc, char** argv) {
	std::cout << "I'm starting to be ready!" << std::endl;
	if (argc != 4) {
		std::cerr << "Wrong number of params\n";
		return 1;
	}
	std::string addressesFile = argv[1];
	std::string port = argv[2];
	int maxNumThreads = std::stoi(argv[3]);

	// Initializing vendors
	auto vendors = getVendorsFromConfig(addressesFile);

	return EXIT_SUCCESS;
}


