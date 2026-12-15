# Callback library {#docs-callback}

The callback library provides safe wrappers for callables. Callbacks are used throughout Kouta to decouple the code that produces an event from the code that handles it, and to defer work to another component's event loop.

Most callback types live in `kouta::callback`. The exception is `DeferredCallback`, which lives in `kouta::async` because it depends on the async library's `post()` mechanism.

Callbacks do not return values. Their signatures are `void(TArgs...)`.

## Callback types

| Type | Header | Behaviour |
| --- | --- | --- |
| `kouta::callback::AbstractCallback<TArgs...>` | `kouta/callback/abstract-callback.hpp` | Base type. Can be empty. Calling an empty callback throws `std::bad_function_call`. |
| `kouta::callback::DirectCallback<TArgs...>` | `kouta/callback/direct-callback.hpp` | Invokes the target immediately in the calling thread. |
| `kouta::async::DeferredCallback<TArgs...>` | `kouta/async/deferred-callback.hpp` | Posts the target call to the event loop of an object with a `post()` method, such as a `Component`. |
| `kouta::callback::NullCallback<TArgs...>` | `kouta/callback/null-callback.hpp` | Does nothing when invoked, instead of throwing. |
| `kouta::callback::CallbackList<TArgs...>` | `kouta/callback/callback-list.hpp` | Invokes a list of callbacks in order. |

The callback library is header-only and exposes the `kouta::callback` CMake target.

## AbstractCallback

`AbstractCallback` is the common base type. It is useful when a class wants to accept any callback implementation without caring about its internal details:

```cpp
#include <functional>
#include <iostream>
#include <utility>

#include <kouta/callback/abstract-callback.hpp>
#include <kouta/callback/direct-callback.hpp>

class Button
{
public:
    void set_handler(kouta::callback::AbstractCallback<int> handler)
    {
        m_handler = std::move(handler);
    }

    void click(int id)
    {
        m_handler(id);
    }

private:
    kouta::callback::AbstractCallback<int> m_handler;
};

class Application
{
public:
    void on_click(int id)
    {
        std::cout << "Clicked " << id << std::endl;
    }
};

// ...

Application app{};
Button button{};

button.set_handler(kouta::callback::DirectCallback<int>{&app, &Application::on_click});
button.click(42);

// An empty callback throws when invoked
kouta::callback::AbstractCallback<int> empty{};
try
{
    empty(1);
}
catch (const std::bad_function_call&)
{
    // No callable was set
}
```

`AbstractCallback` is copyable and movable. It is also the type stored by `CallbackList`.

## DirectCallback

`DirectCallback` behaves like a normal function call: the target executes immediately, in the thread that invoked the callback. It can point to:

- a free function,
- a member function and object,
- a lambda or other callable convertible to `std::function`.

```cpp
#include <iostream>
#include <string>

#include <kouta/callback/direct-callback.hpp>

void print_free(int value)
{
    std::cout << "Free function: " << value << std::endl;
}

class Handler
{
public:
    void print_member(int value)
    {
        std::cout << "Member function: " << value << std::endl;
    }
};

// ...

Handler handler{};

kouta::callback::DirectCallback<int> free_cb{print_free};
kouta::callback::DirectCallback<int> member_cb{&handler, &Handler::print_member};
kouta::callback::DirectCallback<int> lambda_cb{
    [](int value)
    {
        std::cout << "Lambda: " << value << std::endl;
    }};

free_cb(1);
member_cb(2);
lambda_cb(3);
```

The object referenced by a member callback must outlive the callback.

## DeferredCallback

`DeferredCallback` posts the call to an object's event loop. The target object must implement a `post()` method that accepts the callback's arguments. `kouta::async::Component` provides this API.

```cpp
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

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

    void on_bytes(const std::vector<std::uint8_t>& bytes)
    {
        std::cout << "Received " << bytes.size() << " bytes" << std::endl;
    }
};

// ...
// Receiver receiver{parent};

kouta::async::DeferredCallback<int, const std::string&> text_cb{&receiver, &Receiver::on_text};

kouta::async::DeferredCallback<const std::vector<std::uint8_t>&> bytes_cb{
    &receiver,
    [](const std::vector<std::uint8_t>& bytes)
    {
        std::cout << "Lambda received " << bytes.size() << " bytes" << std::endl;
    }};

std::vector<std::uint8_t> data{1, 2, 3};

text_cb(7, "hello");
bytes_cb(data);

// The vector was copied by post(); clearing it is safe
data.clear();
```

### Argument ownership

A deferred call posts a new event to the destination event loop. The posted event must own its arguments, so the callback's declared argument types decide what happens:

- Value-type arguments are moved into the event when the callback is invoked with an rvalue (or a temporary).
- Lvalue arguments passed to a value-type callback are copied once, then moved through the posting chain.
- Reference-type arguments (for example `const std::string&`) are copied, because the event may outlive the caller's expression.

Avoid these argument types unless you can guarantee the lifetime and synchronization of the referenced data:

- raw pointers,
- non-copyable types,
- `std::span` and other non-owning views,
- references to stack objects that may go out of scope before the event runs.

Prefer owning values (`std::string`, `std::vector`, smart pointers with controlled lifetime) for deferred calls.

### Lifetime

- The object passed to `DeferredCallback` must outlive the callback.
- The object must remain alive until all posted calls have run.
- The callback's `post()` target must belong to the intended event loop.
- `DeferredCallback` is copyable and movable, like the other callback types.

## NullCallback

`NullCallback` is a callback that intentionally does nothing. It is useful when an API accepts an optional callback but the caller does not want to install one:

```cpp
#include <kouta/callback/null-callback.hpp>

kouta::callback::NullCallback<int> noop{};

// Does nothing and does not throw
noop(42);
```

## CallbackList

`CallbackList` stores several callbacks and invokes all of them, in order, when called. The callbacks may be of different types, so a list can mix direct and deferred callbacks:

```cpp
#include <iostream>

#include <kouta/async/component.hpp>
#include <kouta/async/deferred-callback.hpp>
#include <kouta/callback/callback-list.hpp>
#include <kouta/callback/direct-callback.hpp>
#include <kouta/callback/null-callback.hpp>

class Handler : public kouta::async::Component
{
public:
    explicit Handler(kouta::async::Component* parent)
        : kouta::async::Component{parent}
    {
    }

    void print(int value)
    {
        std::cout << "Handler: " << value << std::endl;
    }
};

// ...
// Handler handler{parent};

kouta::callback::CallbackList<int> callbacks{
    kouta::callback::DirectCallback<int>{&handler, &Handler::print},
    kouta::async::DeferredCallback<int>{&handler, &Handler::print},
    kouta::callback::NullCallback<int>{}};

callbacks(42);
```

`CallbackList` provides `set_callbacks()` to replace its contents later. As with the other callback types, the contained callbacks and the objects they point to must outlive the list.

## Choosing a callback type

| Situation | Use |
| --- | --- |
| The handler must run immediately in the caller's thread. | `DirectCallback` |
| The handler must run in another component's event loop. | `DeferredCallback` |
| The callback is optional and may be left unset. | `AbstractCallback` (check before calling) or `NullCallback` (safe no-op) |
| Several handlers must be notified for the same event. | `CallbackList` |
| A class should accept any callback implementation. | `AbstractCallback` as the parameter/member type |
