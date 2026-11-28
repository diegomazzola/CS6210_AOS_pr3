#pragma once

#include<vector>
#include<string>

class Vendor {
    public:
        Vendor(std::string name);
        Vendor();
        void setName(std::string name);
        void addServer(std::string serverAddress);
        std::string getNextServer();
        std::string getName() const;
        std::vector<std::string> getServers() const;
    private:
        std::string name_;
        std::vector<std::string> servers_;
        int index_ = 0;
};

