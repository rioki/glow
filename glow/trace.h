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

#pragma once
#include <glow/config.h>

#include <functional>
#include <string_view>

namespace glow
{
    //! Receives source, type, ID, severity, and a message valid for the duration of the call.
    //! May run on a driver thread. The callback must synchronize its own mutable state.
    using TraceFunc = std::function<void (unsigned int, unsigned int, unsigned int, unsigned int, std::string_view)>;

    //! Register the library-wide trace sink, returning the previous callback.
    //! An empty function discards messages. Does not require or modify an OpenGL context.
    //! Registration is synchronized; an already-running callback may finish after replacement.
    GLOW_API TraceFunc set_trace_func(TraceFunc callback);

    //! Forward a diagnostic to the registered callback, if any.
    //! Callback exceptions are suppressed so diagnostics cannot interrupt rendering.
    GLOW_API void trace(unsigned int source, unsigned int type, unsigned int id, unsigned int severity, std::string_view message) noexcept;
}
