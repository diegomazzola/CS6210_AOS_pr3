// Code copied from greeter_asyn_server.cc in https://grpc.io/docs/languages/cpp/async/
#include "absl/log/check.h"

#include "server_impl.h"
#include "bid_getter.h"

using grpc::ServerAsyncResponseWriter;
using store::ProductQuery;
using store::ProductReply;

ServerImpl::ServerImpl(ThreadsPool* threadsPool, std::vector<Vendor>* vendors) :
    threadsPool_(threadsPool), vendors_(vendors)
{}

ServerImpl::~ServerImpl() {
    server_->Shutdown();
    // Always shutdown the completion queue after the server.
    cq_->Shutdown();
}

// There is no shutdown handling in this code.
void ServerImpl::Run(const std::string& port) {
    std::string server_address = port;

    ServerBuilder builder;
    // Listen on the given address without any authentication mechanism.
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    // Register "service_" as the instance through which we'll communicate with
    // clients. In this case it corresponds to an *asynchronous* service.
    builder.RegisterService(&service_);
    // Get hold of the completion queue used for the asynchronous communication
    // with the gRPC runtime.
    cq_ = builder.AddCompletionQueue();
    // Finally assemble the server.
    server_ = builder.BuildAndStart();
    std::cout << "Server listening on " << server_address << std::endl;

    // Proceed to the server's main loop.
    HandleRpcs();
}

// Class encompassing the state and logic needed to serve a request.
class ServerImpl::CallData {
public:
    // Take in the "service" instance (in this case representing an asynchronous
    // server) and the completion queue "cq" used for asynchronous communication
    // with the gRPC runtime.
    CallData(Store::AsyncService* service, ServerCompletionQueue* cq, ThreadsPool* threadsPool, std::vector<Vendor>* vendors)
        : service_(service), cq_(cq), responder_(&ctx_), status_(CREATE), threadsPool_(threadsPool), vendors_(vendors) {
        // Invoke the serving logic right away.
        Proceed();
    }

    void Proceed() {
        if (status_ == CREATE) {
            // Make this instance progress to the PROCESS state.
            status_ = PROCESS;

            // As part of the initial CREATE state, we *request* that the system
            // start processing getProducts requests. In this request, "this" acts are
            // the tag uniquely identifying the request (so that different CallData
            // instances can serve different requests concurrently), in this case
            // the memory address of this CallData instance.
            service_->RequestgetProducts(&ctx_, &request_, &responder_, cq_, cq_,
                                        this);
        } else if (status_ == PROCESS) {
            // Spawn a new CallData instance to serve new clients while we process
            // the one for this CallData. The instance will deallocate itself as
            // part of its FINISH state.
            new CallData(service_, cq_, threadsPool_, vendors_);

            /*
            // The actual processing.
            store::ProductInfo* info = reply_.add_products();
            info->set_price(111.11);
            info->set_vendor_id("Vendor 1");

            // And we are done! Let the gRPC runtime know we've finished, using the
            // memory address of this instance as the uniquely identifying tag for
            // the event.
            status_ = FINISH;
            responder_.Finish(reply_, Status::OK, this);*/
            // Passing to the threads pool "this" callData, plus responder_
            threadsPool_->enqueue([this]{processRequest();});

        } else {
            CHECK_EQ(status_, FINISH);
            // Once in the FINISH state, deallocate ourselves (CallData).
            delete this;
        }
    }

private:
    // The means of communication with the gRPC runtime for an asynchronous
    // server.
    Store::AsyncService* service_;
    // The producer-consumer queue where for asynchronous server notifications.
    ServerCompletionQueue* cq_;
    // Context for the rpc, allowing to tweak aspects of it such as the use
    // of compression, authentication, as well as to send metadata back to the
    // client.
    ServerContext ctx_;

    // What we get from the client.
    ProductQuery request_;
    // What we send back to the client.
    ProductReply reply_;

    // The means to get back to the client.
    ServerAsyncResponseWriter<ProductReply> responder_;

    // Let's implement a tiny state machine with the following states.
    enum CallStatus { CREATE, PROCESS, FINISH };
    CallStatus status_;  // The current serving state.

    ThreadsPool* threadsPool_;

    // Process for the lambda to be executed on the thread
    void processRequest() {
        /*// Mock data for the time being
        store::ProductInfo* info = reply_.add_products();
        info->set_price(111.11);
        info->set_vendor_id("Vendor 1");*/
        std::cout << "Querying bids for " << request_.product_name() << std::endl;
        grpc::CompletionQueue localCQ;
        std::string nextServer;
        for (auto& vendor: *vendors_) {
            BidGetter bidGetter(grpc::CreateChannel(vendor.getNextServer(), grpc::InsecureChannelCredentials()), &localCQ);
            bidGetter.QueryBid(request_.product_name());
        }

        reply_ = BidGetter::AsyncCompleteRpc(localCQ, static_cast<int>(vendors_->size()));

        status_ = FINISH;
        responder_.Finish(reply_, Status::OK, this);
    };

    std::vector<Vendor>* vendors_; 
};

// This can be run in multiple threads if needed.
void ServerImpl::HandleRpcs() {
    // Spawn a new CallData instance to serve new clients.
    new CallData(&service_, cq_.get(), threadsPool_, vendors_);
    void* tag;  // uniquely identifies a request.
    bool ok;
    while (true) {
        // Block waiting to read the next event from the completion queue. The
        // event is uniquely identified by its tag, which in this case is the
        // memory address of a CallData instance.
        // The return value of Next should always be checked. This return value
        // tells us whether there is any kind of event or cq_ is shutting down.
        CHECK(cq_->Next(&tag, &ok));
        CHECK(ok);
        static_cast<CallData*>(tag)->Proceed();
    }
}
