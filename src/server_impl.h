#pragma once

#include <grpcpp/grpcpp.h>
#include <string>

#include "store.grpc.pb.h"
#include "threads_pool.h"
#include "vendor.h"

using grpc::ServerCompletionQueue;
using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using store::Store;

class ServerImpl final{
    public:
        ServerImpl(ThreadsPool* threadsPool, std::vector<Vendor>* vendors);
        ~ServerImpl();
        void Run(const std::string& port);

    private:
        class CallData;

        void HandleRpcs();

        std::unique_ptr<ServerCompletionQueue> cq_;
        Store::AsyncService service_;
        std::unique_ptr<Server> server_;
        ThreadsPool* threadsPool_;
        std::vector<Vendor>* vendors_;
};