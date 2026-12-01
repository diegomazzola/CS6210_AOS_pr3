#pragma once

#include <vector>
#include <string>
#include <mutex>
#include <memory>

class Vendor {
    public:
        Vendor(std::string name);
        //Vendor();
        void setName(std::string name);
        void addServer(std::string serverAddress);
        std::string getNextServer();
        std::string getName() const;
        std::vector<std::string> getServers() const;
    private:
        std::string name_;
        std::vector<std::string> servers_;
        int index_ = 0;
        // making a pointer to mutex because otherwise vendors cannot be added dynamically to the vendors vector in store.cc
        std::unique_ptr<std::mutex> mutex_; 
};

