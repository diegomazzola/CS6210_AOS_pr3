#include "vendor.h"

Vendor::Vendor(){};

void Vendor::setName(std::string name){
    name_ = name;
}

void Vendor::addServer(std::string serverAddress) {
    servers_.push_back(serverAddress);
}

std::vector<std::string> Vendor::getServers() {
    return servers_;
}
