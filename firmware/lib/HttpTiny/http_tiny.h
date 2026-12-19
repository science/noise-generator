// The smallest HTTP needed to answer Home Assistant: pure logic, host-tested.
//
// The board serves read-only resources only. A request is judged by its first
// line alone ("GET /status HTTP/1.1"); headers are read and discarded by the
// device code. Anything malformed gets a 400, never a crash or a hang.
#pragma once

#include <stddef.h>

enum class HttpRoute {
    Status,            // GET /status  -> the JSON status
    Index,             // GET /        -> a one-line pointer to /status
    Log,               // GET /log     -> the event log, plain text
    NotFound,          // GET of anything else
    MethodNotAllowed,  // a well-formed request that is not GET or HEAD
    BadRequest,        // not an HTTP request line at all
};

struct HttpRequest {
    HttpRoute route;
    bool head;  // HEAD: send the headers only
};

// `line` is the request line without its CR/LF, possibly truncated by the
// caller's buffer. A query string ("/status?x=1") is ignored.
HttpRequest httpRoute(const char* line);

int httpStatusCode(HttpRoute r);
const char* httpReason(int code);

// Writes status line + headers for a body of `bodyLen` bytes into `out`.
// Returns the length written, or 0 if `cap` is too small.
size_t httpHeader(int code, const char* contentType, size_t bodyLen, char* out, size_t cap);
