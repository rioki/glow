// Copyright 2026 Sean Farrell. SPDX-License-Identifier: MIT
#pragma once

#include "config.h"

#include <functional>
#include <string_view>

#include "opengl.h"

namespace glow
{
    //! Receives source, type, ID, severity, and a message valid for the duration of the call.
    //! May run on a driver thread. The callback must synchronize its own mutable state.
    using TraceFunc = std::function<void (GLenum, GLenum, GLuint, GLenum, std::string_view)>;

    //! Register the library-wide trace sink, returning the previous callback.
    //! An empty function discards messages. Does not require or modify an OpenGL context.
    //! Registration is synchronized; an already-running callback may finish after replacement.
    GLOW_API TraceFunc set_trace_func(TraceFunc callback);

    //! Forward a diagnostic to the registered callback, if any.
    //! Callback exceptions are suppressed so diagnostics cannot interrupt rendering.
    GLOW_API void trace(GLenum source, GLenum type, GLuint id, GLenum severity, std::string_view message) noexcept;
}
