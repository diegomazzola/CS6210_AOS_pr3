// Coode taken from greeter_async_client2.cc in https://grpc.io/docs/languages/cpp/async/

#include "bid_getter.h"
#include <absl/log/check.h>

BidGetter::BidGetter(std::shared_ptr<Channel> channel, grpc::CompletionQueue* cq) :
    stub_(vendor::Vendor::NewStub(channel)), cq_(cq)
{}

struct BidGetter::AsyncClientCall {
    vendor::BidReply bidReply;
    grpc::ClientContext context;
    grpc::Status status;
    std::unique_ptr<grpc::ClientAsyncResponseReader<vendor::BidReply>> response_reader;
};

void BidGetter::QueryBid(const std::string& productName) {
    vendor::BidQuery request;
    request.set_product_name(productName);
    AsyncClientCall* call = new AsyncClientCall;
    call->response_reader = stub_->PrepareAsyncgetProductBid(&call->context, request, cq_);
    call->response_reader->StartCall();
    call->response_reader->Finish(&call->bidReply, &call->status, (void*)call);
}

store::ProductReply BidGetter::AsyncCompleteRpc(grpc::CompletionQueue& cq, int count){
    store::ProductReply reply;
    for (int i=0; i<count; i++){
            void* got_tag;
            bool ok = false;

            cq.Next(&got_tag, &ok);
            AsyncClientCall* call = static_cast<AsyncClientCall*>(got_tag);
            // CHECK(ok);
            if (ok && call->status.ok()){
                std::cout << "Bid received. Price: " << call->bidReply.price() << ", vendor ID: " << call->bidReply.vendor_id() << std::endl;
                store::ProductInfo* info = reply.add_products();
                info->set_price(call->bidReply.price());
                info->set_vendor_id(call->bidReply.vendor_id());
            }
            else {
                std::cout << "Bid request failed. Completion queue status: " << ok << ". Call status: " << call->status.ok() << std::endl;
            }
            delete call;
    }    
    return reply;
}