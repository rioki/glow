// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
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
