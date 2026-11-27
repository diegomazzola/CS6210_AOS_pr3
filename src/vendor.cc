#include "vendor.h"

Vendor::Vendor(){};

Vendor::Vendor(std::string name):
    name_(name){};

void Vendor::setName(std::string name){
    name_ = name;
}

void Vendor::addServer(std::string serverAddress) {
    servers_.push_back(serverAddress);
}

std::vector<std::string> Vendor::getServers() const {
    return servers_;
}

std::string Vendor::getName() const{
    return name_;
}