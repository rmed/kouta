# Async library {#docs-async}

The async library provides the building blocks for an event-driven application: access to an Asio I/O context, a tree of components that share that context, a worker-thread wrapper, and timers.

All types in this library live in the `kouta::async` namespace. The Asio details are hidden from the public API.

## Architecture

A Kouta application is organized as a tree:

```text
Root (owns the event loop)
├── Component A
│   ├── Component A1
│   └── Component A2
└── Branch<Component B> (owns a second event loop and thread)
    └── Component B
        └── Component B1
```

- A `Root` owns a `Context`, which wraps an Asio I/O context.
- A `Component` does not own a context; it obtains one from its parent.
- Children are registered with their parent automatically.
- Every component in a tree runs in the same thread.
- A `Branch` is a `Root` that runs its event loop in a separate `std::thread`.

Because the event loop is accessed through the tree, most application code only deals with `Component` subclasses and never touches Asio directly.

## Context

Implemented in `kouta/async/context.hpp` as `kouta::async::Context`.

`Context` is a thin wrapper around the Asio I/O context. It provides:

| Method | Purpose |
| --- | --- |
| `run()` | Run the event loop. Blocks until the loop is stopped. |
| `stop()` | Stop the event loop. Posted work that has not run is discarded. |
| `post(handler)` | Schedule a `std::function<void()>` for execution in the event loop. |

`Context` is not copyable or movable. In normal applications it is owned by a `Root` and accessed through `Component::context()`. Prefer posting through a component rather than interacting with the context directly.

```cpp
#include <kouta/async/context.hpp>

// Usually not needed: Root provides this through Component::context()
void post_work(kouta::async::Context& context)
{
    context.post(
        []()
        {
            // This runs in the context's thread
        });
}
```

Posting is thread-safe, but the handler is always invoked from the thread on which the context resides. It is up to the caller to avoid unsafe inter-thread data access.

## Component

Implemented in `kouta/async/component.hpp` as `kouta::async::Component`.

`Component` is the base class for any asynchronous element that needs access to the event loop. It:

- receives a pointer to its parent in the constructor,
- registers itself with the parent's children list,
- obtains the `Context` from the parent through `context()`,
- posts member methods, `std::function` objects, or no-argument handlers to the event loop.

A `Component` must have a parent unless it is a `Root` (or another type that overrides `context()`), as the `Context` is obtained from the parent itself. The parent's lifetime must exceed the child's lifetime.

### Constructing a component

```cpp
#include <iostream>

#include <kouta/async/component.hpp>

class MyComponent : public kouta::async::Component
{
public:
    explicit MyComponent(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void print_message(int value)
    {
        std::cout << "Received message " << value << std::endl;
    }
};
```

Components are not copyable or movable. They are normally constructed in place, either on the stack or on the heap.

### Posting work

There are three common ways to post work:

```cpp
#include <functional>
#include <iostream>

#include <kouta/async/component.hpp>

class Worker : public kouta::async::Component
{
public:
    explicit Worker(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void handle(int value)
    {
        std::cout << "Handled " << value << std::endl;
    }

    void schedule()
    {
        // 1. Post a member function call
        post(&Worker::handle, 1);

        // 2. Post an explicitly typed std::function with arguments
        post(
            std::function<void(int)>{
                [this](int value)
                {
                    handle(value);
                }},
            2);

        // 3. Post a no-argument callable
        post(
            [this]()
            {
                handle(3);
            });
    }
};
```

Arguments must be owned by the posted event. Value-type arguments are moved when possible (temporaries or `std::move`), while lvalue and reference arguments are copied. This is what makes posting from another thread safe, but it also means that non-copyable types cannot be posted directly. Avoid raw pointers, `std::span`, and other non-owning views unless the referenced data is guaranteed to remain alive until the event runs.

Posted events are queued rather than executed immediately. Work queued earlier on a single-threaded event loop is normally dispatched first, but do not rely on ordering across threads: each `post()` is independent.

### Ownership and lifetime

`Component` keeps a set of children:

- A **heap-allocated** child is deleted automatically when its parent is destroyed.
- A **stack-allocated** child removes itself from its parent when it is destroyed.

Stack allocation in reverse creation order satisfies the lifetime rules naturally:

```cpp
#include <kouta/async/root.hpp>

class Worker : public kouta::async::Component
{
public:
    explicit Worker(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }
};

kouta::async::Root root{};
Worker worker{&root};

// worker is destroyed before root, so it removes itself from root first
```

Heap-allocated children can be left to their parent:

```cpp
auto* worker = new Worker{&root};

// Optional: deleting the child early removes it from the parent
// delete worker;
```

**Warning:** mixing stack and heap allocation in the same tree can cause the parent to delete an object that was not allocated with `new`. If you need to mix them, make sure the stack objects outlive the parent, or avoid automatic child ownership entirely.

### Posting from another event loop

A component is a safe target for cross-thread posting. Calling `component.post(...)` schedules the operation on the component's event loop, even if the calling thread belongs to a different loop.

```cpp
// Can be called from any thread. The posted event owns its arguments.
worker.post(&Worker::handle, 42);
```

The component itself must still be alive when the event executes. Do not let a component be deleted before its queued events have run, unless the event loop is also being stopped.

## Root

Implemented in `kouta/async/root.hpp` as `kouta::async::Root`.

`Root` owns its own `Context` and is the entry point of an asynchronous tree. It can be constructed without a parent:

```cpp
#include <iostream>

#include <kouta/async/component.hpp>
#include <kouta/async/root.hpp>

class Printer : public kouta::async::Component
{
public:
    explicit Printer(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void print_message(int value)
    {
        std::cout << "Received " << value << std::endl;
    }
};

class Application : public kouta::async::Root
{
public:
    Application()
        : kouta::async::Root{}
        , m_printer{this}
    {
    }

    void run() override
    {
        m_printer.post(&Printer::print_message, 42);

        // Stop after the previously posted event has been handled
        post(
            [this]()
            {
                stop();
            });

        // Blocks the current thread until stop() is called
        kouta::async::Root::run();
    }

private:
    Printer m_printer;
};

int main()
{
    Application app{};
    app.run();
}
```

`Root::run()` is blocking. It returns when `Root::stop()` (or `Context::stop()`) is called.

A `Root` can also receive a parent pointer when it is heap-allocated inside another tree; the parent is then only used for memory management:

```cpp
class Parent : public kouta::async::Component
{
public:
    explicit Parent(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }
};

Parent parent{/* ... */};

// The parent deletes this root, but the root still owns its own event loop
auto* root = new kouta::async::Root{&parent};
```

## Branch

Implemented in `kouta/async/branch.hpp` as `kouta::async::Branch<TWrapped>`.

A `Branch` is useful when part of the application needs its own event loop and thread, for example for a high-throughput device handler or a blocking interface that should not stall the main loop. It:

- is a `Root`, so it owns a separate `Context`,
- owns a `std::thread` that runs the event loop,
- wraps one component, whose parent is automatically set to the branch,
- forwards `post()` calls to the wrapped component.

`Branch::run()` starts the worker thread and returns immediately. Calling it more than once has no effect. The destructor stops the event loop and joins the thread.

```cpp
#include <chrono>
#include <functional>
#include <iostream>
#include <thread>

#include <kouta/async/branch.hpp>
#include <kouta/async/root.hpp>
#include <kouta/async/timer.hpp>

class Worker : public kouta::async::Component
{
public:
    explicit Worker(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void handle(int value)
    {
        std::cout << "Worker received " << value << " on thread " << std::this_thread::get_id() << std::endl;
    }
};

class Application : public kouta::async::Root
{
public:
    Application()
        : kouta::async::Root{}
        // The branch wraps a Worker; the Worker receives the branch as its parent
        , m_worker{this}
        , m_stop_timer{this, std::chrono::milliseconds{100}, std::bind_front(&Application::stop_all, this)}
    {
    }

    void run() override
    {
        // Start the branch's worker thread and event loop (returns immediately)
        m_worker.run();

        // Post to the wrapped component; the call executes in the worker thread
        m_worker.post(&Worker::handle, 42);

        // Give the worker time to handle the event, then stop both loops
        m_stop_timer.start();

        // Block the main thread until stop() is called
        kouta::async::Root::run();
    }

private:
    void stop_all(kouta::async::Timer&)
    {
        m_worker.stop();
        stop();
    }

    kouta::async::Branch<Worker> m_worker;
    kouta::async::Timer m_stop_timer;
};

int main()
{
    Application app{};
    app.run();
}
```

The wrapped component can be accessed directly through `component()`:

```cpp
m_worker.component().handle(42);
```

Prefer `post()` when calling from another thread; a direct method call runs in the caller's thread and bypasses the wrapped component's event loop.

## Timer

Implemented in `kouta/async/timer.hpp` as `kouta::async::Timer`.

`Timer` performs an action after a duration. It is a one-shot timer, so it must be manually rearmed for periodic execution. The duration is relative to the current time ("100 ms from now").

The callback runs in the timer's parent event loop. Use `start()`, `stop()`, and `set_duration()` to control it. `set_duration()` does not affect an already-running timer; call `stop()` and `start()` explicitly if that is required.

```cpp
#include <chrono>
#include <functional>
#include <iostream>

#include <kouta/async/component.hpp>
#include <kouta/async/timer.hpp>

class MyComponent : public kouta::async::Component
{
public:
    explicit MyComponent(kouta::async::Component* parent)
        : kouta::async::Component{parent}
        , m_timer{this, std::chrono::milliseconds{200}, std::bind_front(&MyComponent::handle_timeout, this)}
    {
    }

    void arm()
    {
        m_timer.start();
    }

private:
    void handle_timeout(kouta::async::Timer& timer)
    {
        std::cout << "Timer expired" << std::endl;

        // Modify the duration and rearm (one-shot timer)
        timer.set_duration(std::chrono::milliseconds{500});
        timer.start();
    }

    kouta::async::Timer m_timer;
};
```

`start()` restarts the timer if it was already running. `stop()` cancels a pending timeout without invoking the callback.

## Deferred callbacks

`kouta::async::DeferredCallback<TArgs...>` is declared in `kouta/async/deferred-callback.hpp`. It wraps a callable and posts the invocation to the event loop of an object that implements a `post()` method, such as a `Component`.

```cpp
#include <cstdint>
#include <iostream>
#include <string>

#include <kouta/async/component.hpp>
#include <kouta/async/deferred-callback.hpp>

class Receiver : public kouta::async::Component
{
public:
    explicit Receiver(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void on_text(int value, const std::string& text)
    {
        std::cout << "Received " << value << ": " << text << std::endl;
    }
};

// ...
// Receiver receiver{parent};

kouta::async::DeferredCallback<int, const std::string&> callback{&receiver, &Receiver::on_text};
callback(7, "hello");
```

The same argument-ownership rules as `Component::post()` apply: value arguments are moved when possible, reference arguments are copied, the target object must outlive the callback, and non-owning views should be avoided.

See @ref docs-callback "Callback library" for the rest of the callback types.

## Threading and lifetime rules

- A `Context` and all components attached to it run in one thread.
- `Root::run()` blocks that thread until the loop is stopped.
- `Branch::run()` starts a second thread and returns immediately.
- Posting is thread-safe; the handler always runs in the destination context's thread.
- Posted arguments are owned by the event: value arguments are moved when possible and reference arguments are copied. The destination object must remain alive until the event runs.
- A parent must outlive its children.
- Do not mix stack- and heap-allocated components unless the lifetimes are guaranteed to be compatible.
- A `Timer` callback runs in its parent's event loop.
