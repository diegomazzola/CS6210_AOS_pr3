#pragma once

#include<vector>
#include<string>

class Vendor {
    public:
        Vendor();
        void setName(std::string name);
        void addServer(std::string serverAddress);
        std::vector<std::string> getServers();
    private:
        std::string name_;
        std::vector<std::string> servers_;
};

