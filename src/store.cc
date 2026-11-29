

#include <cstdlib>
#include <iostream>
#include <fstream>
#include <vector>
#include "vendor.h"
#include "server_impl.h"
#include "threads_pool.h"


class StoreServer { 
	public:
		StoreServer(std::vector<Vendor> vendors) :
			vendors_(vendors){}
	private:
		std::vector<Vendor> vendors_;

};

std::vector<Vendor> getVendorsFromConfig(const std::string& fileName){
	std::cout << "Getting vendors from config" << std::endl;
	std::vector<Vendor> vendors; 
	std::ifstream file(fileName);
	if (!file.is_open()){
		std::cout << "File could not be opened" << std::endl;
		return vendors;
	}
	std::string line;
	Vendor vendor;
	bool vendorFound = false;
	bool serverFound = false;

	while (std::getline(file, line)) {
		if (line.empty()) {
			continue;
		}
		if (!vendorFound) {
			if (line[0] == 'V') {
				std::cout << "vendor found: " << line.substr(7) << std::endl;
				vendorFound = true;
			}
		}
		if (vendorFound) {
			if (line[0] == 'V') {
				if (serverFound) {
					vendors.push_back(std::move(vendor));
				}
				serverFound = false;
				std::cout << "vendor: " << line.substr(7) << std::endl;
				vendor = Vendor(line.substr(7)); 
			}
			else if (line[0] == '-') {
				std::cout << "server: " << line.substr(1) << std::endl;
				serverFound = true;
				vendor.addServer(line.substr(1));
			}	
			else {
				std::cout << "Ill-formatted line: " << line << std::endl;
			}
		}
	}
	if (serverFound) {
		vendors.push_back(vendor);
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
	int maxNumThreads = std::stoul(argv[3]);

	// Initializing vendors
	auto vendors = getVendorsFromConfig(addressesFile);
	if (vendors.empty()){
		std::cerr << "File has no vendors" << std::endl;
		return 1;
	}
	
	for (const Vendor& vendor: vendors) {
		std::cout << "Vendor " << vendor.getName() << std::endl;
		auto servers = vendor.getServers();
		for (const auto& server: servers) {
			std::cout << "Server: " << server << std::endl;
		}
	}

	for (int i = 0; i < 10; i++) {
		for (Vendor& vendor: vendors) {
			std::cout << "Vendor " << vendor.getName() << " server " << vendor.getNextServer() << std::endl;
		}
	}

	// Creating threads pool for polling vendors
	ThreadsPool threadsPool(maxNumThreads);
	// Running server
	ServerImpl server(&threadsPool, &vendors);
	server.Run(port);

	return EXIT_SUCCESS;
}


