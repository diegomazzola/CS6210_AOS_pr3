# AOS CS6210 Project 3

## Overview

The store serves clients requesting prices for a given product, by providing price bids for that product from multiple vendors. To do this, the store implements an asynchronous gRPC process at the frontend to get client requests and to send them back product bids. At the backend, to collect the bids for a given client request the store initiates multiple asynchronous process to each vendor asking them for their bid for the requested product. The store uses the gRPC contention queue method for the async requests (which is specifically requested for the project to explicitly exercise the use of threads; the other alternative was the callback method, which makes the use threads implicit). In order to run multiple client requests simultaneously, the store implements a thread pool for the backend. Each thread handles a specific client request, and takes care of the requests for vendors' bids. The front end uses one gRPC completion queue for all requests, and the backend uses one completion queue for each request as well in the thread for the request.


### End-to-End Flow

The store starts processing the input parameters, which are three: 

1- The port number in which the store is to listen for client requests.
2- The file containing the list of vendors and their servers and 
3- The number of threads for the threadpool. 

Main() at store.cc creates a vector of Vendor objects (defined in vendor.h/cc) with local function `getVendorsFromConfig()` and the threadpool (defined in threads_pool.h/cc). With them it constructs the object that implements the store server, `ServerImpl`, and runs it. 

`ServerImpl::run()` builds and starts the frontend gRPC service based on `store.proto` on the configured port, and from the gRPC service acquires the completion queue `cq_`. Then executes `ServerImpl::HandleRpc()` to run a loop to continously attend incoming client requests received in `cq_`. 

`ServerImpl::HandleRpc()` creates a `CallData` object. This object follows three states (CREATE, PROCESS and a default state) through its own `CallData::Proceed` routine. When constructed, `CallData` calls `Proceed()` which in the initial state (CREATE) requests the `Store::AsyncService` to start processing `getProducts` client requests listing itself (i.e. the same `CallData`object) as the tag and changes status to PROCESS. `ServerImpl::HandleRpc()` then loops in the completion queue waiting for a next event. This event will bring the tag previously set, i.e. the `CallData` object. Once it obtains the `CallData` object from the completion queue, it executes `Proceed()` on it. In this state (PROCESS) `Proceed()` uses the `ThreadsPool`, enqueueing  `CallData::ProcessRequest()` to be executed by a thread in the pool. Also, `ProcessRequest()` creates a new `CallData` object, to server the next request from a client. 

Method `CallData::ProcessRequest()` (which as mentioned earlier runs in one thread in the threads pool) takes care of querying each of the vendors for their bids and sending the collated response back to the client. The requests for bids to each vendor run asynchronously over a **common completion queue** `localCQ` for all the requests to the vendors. The asynchronous requests to each vendor is encapsulated in the class `BidGetter`. `BidGetter` has both a `QueryBid()` method to send requests and a `AsyncCompleteRpc()` method to check `localCQ` for the responses; `AsyncCompleteRpc()` returns a `store::ProductReply` object, i.e. the final response for the external client. Method `ProcessRequest()` creates one `BidGetter` for each vendor, and calls `BidGetter::QueryBid()` for each of them. Then, it waits on `BidGetter::AsynCompleteRpc()` to get the reply to send to the client. With this response it changes the CallData status to FINISH and sends the response back to the client, putting the `CallData` object again as tag. 

Finally, `ServerImpl::HandleRpcs()` checks for the last event in the frontend queue that indicates that the communication process has ended. Upon the event, it takes the tag, i.e. the CallData object,  and it executes `Proceed()` on it. Now in the FINISH state, `Proceed()` deletes the `CallData` object to which it belongs.

#### Backend Round Robin Vendors Servers Load Balancing

Each vendor supports a number of servers of its own. The store uses the vendors' servers in a round robin fashion across all the backend threads, to balance load among them. This is supported by the `Vendor` class and in particular by `Vendor::getNextServer()`. Note that a vendor's server addresses are placed in a vector, and a particular address can then be referenced within the vector by an index. At the backend, a given thread gets the next vendor server and executes the query against it. Method `getNextServer()` makes sure that no two requests produce the same server by keeping track of the next server index (`index_`, initialized at zero) and serializing access to it using a mutex (`mutex_`). Method `getNextServer()` locks the mutex to get the current index and increase its value, before relaseing the mutex. 

#### Handling Unavailable Vendor Backends

Method `BidGetter::AsyncCompleteRpc` gets the next response event (for a bid query) from the completion queue. If the reply status is OK, then the price and vendor identifier are read. If the vendor was unavailable, the response status would not be ok, and the reading of values is skipped.

The code checks the response status (`call->status.ok()`) in conjunction with the status of the RPC itself (`ok`) in:

```
cq.Next(&got_tag, &ok);
AsyncClientCall* call = static_cast<AsyncClientCall*>(got_tag);
// CHECK(ok);
if (ok && call->status.ok()){...
```
so that the reading of the response values requires both to be positive. Note that the original example aborts the process if the CHECK() on ok returns false. 


### ThreadPool Use

The threadpool code is taken from https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/. The number of threads is set through the command line. 

## References

- https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/ for the threadpool implementation
- greeter_asyn_server.cc in https://grpc.io/docs/languages/cpp/async/ for the frontend asynchronous gRPC implementation
- greeter_async_client2.cc in https://grpc.io/docs/languages/cpp/async/ for the backend asynchronous gRPC implementation
