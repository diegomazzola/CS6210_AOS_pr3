# pragma once

#include <grpcpp/grpcpp.h>
#include <memory>
#include <string>

#include "vendor.grpc.pb.h"
#include "server_impl.h"
#include "store.grpc.pb.h"

using grpc::Channel;

class BidGetter {
    public:
        BidGetter(std::shared_ptr<Channel> channel, grpc::CompletionQueue* cq);
        void QueryBid(const std::string& productName);
        static store::ProductReply AsyncCompleteRpc(grpc::CompletionQueue& cq, int count);
    
    private:
        struct AsyncClientCall;
        std::unique_ptr<vendor::Vendor::Stub> stub_;
        grpc::CompletionQueue* cq_;
};