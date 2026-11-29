#pragma once

#include <grpcpp/grpcpp.h>
#include <string>

#include "store.grpc.pb.h"

using grpc::ServerCompletionQueue;
using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using store::Store;

class ServerImpl final{
    public:
        ~ServerImpl();
        void Run(const std::string& port);

    private:
        class CallData;

        void HandleRpcs();

        std::unique_ptr<ServerCompletionQueue> cq_;
        Store::AsyncService service_;
        std::unique_ptr<Server> server_;
};