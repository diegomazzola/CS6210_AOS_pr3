// Coode taken from greeter_async_client2.cc in https://grpc.io/docs/languages/cpp/async/

#include "bid_getter.h"
#include 

explicit BidGetter::BidGetter(std::shared_ptr<Channel> channel) :
    stub_(BidGetter::NewStub(channel))
{}

void BidGetter::QueryBid(const std::string& producName) {
    BidQuery request;
    request.set_product_name(productName);
    AsyncClientCall* call = new AsyncClientCall;
    call->response_reader->StartCall();
    call->response_reader->Finish(&call->reply, &call->status, (void*)call);
}

void BidGetter::AsyncCompleteRpc(){
    void* got_tag;
    bool ok = false;

    while (cq_.Next(&got_tag, &ok)) {
        AsyncClientCall* call = static_cast<AsyncClientCall*>(got_tag);
        CHECK(ok);
        if (call->status.ok()){
            std::cout << "Bid received. Price: " << call->bidReply.price << ", vendor ID: " << call->bidReply.vendor_id << std::endl;
        }
    }
}

struct BidGetter::AsyncClientCall {
    BidReply bidReply;
    ClientContext context;
    Status status;
    std::unique_ptr<ClientAsyncResponseReader<BidReply>> response_reader;
}