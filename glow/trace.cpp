// OpenGL Object Wrapper
// Copyright 2016-2026 Sean Farrell <sean.farrell@rioki.org>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#include "trace.h"

#include <memory>
#include <mutex>
#include <utility>

namespace glow
{
    struct TraceRegistry
    {
        std::mutex                 mutex;
        std::shared_ptr<TraceFunc> callback;
    };

    TraceRegistry& trace_registry()
    {
        static auto registry = TraceRegistry();
        return registry;
    }

    TraceFunc set_trace_func(TraceFunc callback)
    {
        auto next = callback ? std::make_shared<TraceFunc>(std::move(callback)) : nullptr;
        auto& registry = trace_registry();
        auto previous = std::shared_ptr<TraceFunc>();
        {
            const auto lock = std::lock_guard(registry.mutex);
            previous = std::exchange(registry.callback, std::move(next));
        }
        if (!previous)
        {
            return {};
        }
        return [previous](GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view message) {
            (*previous)(source, type, id, severity, message);
        };
    }

    void trace(GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view message) noexcept
    {
        try
        {
            auto& registry = trace_registry();
            auto callback = std::shared_ptr<TraceFunc>();
            {
                const auto lock = std::lock_guard(registry.mutex);
                callback = registry.callback;
            }
            // Invoke outside the registry lock, allowing callbacks to replace the sink.
            if (callback)
            {
                (*callback)(source, type, id, severity, message);
            }
        }
        catch (...)
        {
            // Logging must not escape through an OpenGL callback or hide a shader error.
        }
    }
}
