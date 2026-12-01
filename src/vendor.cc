#include "vendor.h"

//Vendor::Vendor(){};

Vendor::Vendor(std::string name):
    name_(name), mutex_(std::make_unique<std::mutex>()){};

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

std::string Vendor::getNextServer(){
    std::lock_guard<std::mutex> lock(*mutex_);
    std::string nextServer = servers_[index_];
    index_ = (index_ + 1) % servers_.size();
    return nextServer;
}