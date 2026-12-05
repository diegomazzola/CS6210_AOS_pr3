### Example Question Styles

The questions below are **illustrative examples only**. They are intended to show the level and style of the interview; the actual questions and follow-up questions may differ and may be adapted to your implementation.

- "Walk us through one product request from the moment the store receives it until the final reply is sent to the client."
- "Where does asynchronous execution happen in your store, and how do the vendor RPCs overlap rather than run serially?"
- "How do your thread pool and round-robin state behave when multiple client requests arrive concurrently?"
- "Suppose one vendor backend is unavailable. What does your store do, and what should the client receive?"

You do not need to memorize a script for the interview. The best preparation is to review your own submitted code and README and make sure you understand the request path, asynchronous RPC design, shared state, concurrency behavior, and failure handling in your implementation.


`Readme.txt` - text file containing a brief description of both your threadpool implementation and the communicaiton pipelines you have built in the store (also include anything about the project that you want to tell the TAs).



# AOS CS6210 Project 3

## Overview

### Store Initialization
The store starts processing the input parameters, which are three: 

1- The port number in which the store is to listen for client requests.
2- The file containing the list of vendors and their servers and 
3- The number of threads for the threadpool. 

Main() at store.cc creates a vector of Vendor objects (defined in vendor.h/cc) with local function `getVendorsFromConfig()` and the threadpool (defined in threads_pool.h/cc) and with them it constructs object ServerImpl and runs it. ServerImpl is the class that implements the store.

`ServerImpl::run()` builds and starts the frontend gRPC service based on `store.proto` on the configured port, and from the gRPC service acquires the completion queue `cq_`. Then executes `ServerImpl::HandleRpc()` to run a loop for continously attending incoming client requests in `cq_`. 

`ServerImple::HandleRpc()` creates a `CallData` object. This object follows three states (CREATE, PROCESS and a default state). When called and thus in the initial state (CREATE) `CallData` requests the `Store::AsyncService` to start processing `getProducts` requests listing itself (i.e. the same `CallData`object) as the tag. `ServerImpl::HandleRpc()` then loops in the completion queue waiting for a next event. This event will bring the tag previously set, i.e. a `CallData`object. Once it obtains the `CallData` object from the completion queue, it executes `CallData::Proceed()` on it. In this state (PROCESS) `CallData` uses the `ThreadsPool`, enqueeing its own function `ProcessRequest()` to be executed by a thread in the pool. Also, `ProcessRequest()` creates a new `CallData` object, to server the next request from a client. 

Function `ProcessRequest()`, being run in one thread in the threads pool, takes care of querying each of the vendors for their bids and sending the collated response back to the client. The requests for bids run asynchronously over a common completion queue for all the requests. 

### End-to-End Flow



## Architecture

### Client RPCs


### Vendor RPCs

#### Handling Unavailable Vendor Backends


#### Round Robin Load Balancing

### ThreadPool Use

The threadpool code is taken from https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/. The number of threads is set through the command line. 

## References

- https://www.geeksforgeeks.org/cpp/thread-pool-in-cpp/ for the threadpool implementation
- greeter_asyn_server.cc in https://grpc.io/docs/languages/cpp/async/ for the frontend asynchronous gRPC implementation
- greeter_async_client2.cc in https://grpc.io/docs/languages/cpp/async/ for the backend asynchronous gRPC implementation
