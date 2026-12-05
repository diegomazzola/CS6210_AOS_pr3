I need to pass the vector of Vendor to ServerImpl server in store.cc. I think it makes sense to pass the pointer to it, but doing it on a std::vector sounds strange to me. Is this the right approach?

---

Passing `std::vector<Vendor>*` is perfectly fine and idiomatic C++. A raw pointer to a vector is just a pointer to the vector object itself — no different than pointing to any other type.

Your current approach in main is correct:

```cpp
ServerImpl server(&threadsPool, &vendors);
```

The vector lives in main's stack frame for the duration of the program, so the pointer remains valid the entire time the server runs. This is the standard pattern.

The only thing worth double-checking is your `ServerImpl` constructor — make sure it stores it as `std::vector<Vendor>*` (pointer), not `std::vector<Vendor>` (copy):

```cpp
class ServerImpl {
public:
    ServerImpl(ThreadsPool* pool, std::vector<Vendor>* vendors)
        : pool_(pool), vendors_(vendors) {}
private:
    ThreadsPool* pool_;
    std::vector<Vendor>* vendors_;
};
```

If you wanted to be more explicit about non-ownership semantics, you could use a reference (`std::vector<Vendor>&`), but a raw pointer is equally valid here since `ServerImpl` doesn't own the vector.

---

Is passing a reference to the vector instead of a pointer a valid alternative?

---


Yes, a reference works just as well here. The main practical difference is:

- A reference must be bound at construction and can't be reseated, which actually matches your use case perfectly since `ServerImpl` should always have a valid vendor list
- It makes the non-owning intent slightly clearer at the call site

The constructor would look like:

```cpp
ServerImpl(ThreadsPool* pool, std::vector<Vendor>& vendors)
    : pool_(pool), vendors_(vendors) {}

std::vector<Vendor>& vendors_;
```

And the call site stays almost the same, just drop the `&`:

```cpp
ServerImpl server(&threadsPool, vendors);
```

Both approaches are valid. The reference is marginally more expressive since it communicates "this will always be valid" without the possibility of a null pointer.

---

Does the same apply to input param threadsPool, i.e. making it a reference?

---


Yes, exactly the same reasoning applies. `ThreadsPool` also lives in main's stack frame for the program's lifetime, so a reference is equally valid:

```cpp
ServerImpl(ThreadsPool& pool, std::vector<Vendor>& vendors)
    : pool_(pool), vendors_(vendors) {}

ThreadsPool& pool_;
```

And the call site becomes:

```cpp
ServerImpl server(threadsPool, vendors);
```

---

I am not sure I understand why living in the main stack makes the difference

---


The key concern with references (and pointers) is **dangling** — referring to something that has already been destroyed.

In your case, `vendors` and `threadsPool` are declared in main:

```cpp
auto vendors = getVendorsFromConfig(addressesFile);
ThreadsPool threadsPool(maxNumThreads);
ServerImpl server(threadsPool, vendors);
server.Run(port);  // blocks until server shuts down
```

`server.Run()` blocks, so `vendors` and `threadsPool` won't be destroyed until after `Run()` returns — which is after `server` itself is done using them. Everything goes out of scope together at the end of main.

If instead they were created in a shorter-lived scope, like a helper function that returns before the server stops running, the references would dangle. For example:

```cpp
ServerImpl createServer() {
    std::vector<Vendor> vendors = ...;
    ThreadsPool pool = ...;
    return ServerImpl(pool, vendors);  // DANGER: pool and vendors destroyed here
}
```

So it's not that "living in main" is special per se — it's that their lifetime covers the entire time `ServerImpl` uses them.

---

But if I used a pointer, dangling is still an issue

---


Exactly right. Dangling is a concern with both pointers and references — a dangling pointer is just as dangerous as a dangling reference. The lifetime argument applies equally to both.

The only real differences between pointer and reference in your case are:

- A pointer can be null, a reference cannot
- A reference can't be reseated after initialization
- Syntax preference

Neither gives you any safety advantage over the other regarding dangling.