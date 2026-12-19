#include "http_tiny.h"

#include <stdio.h>
#include <string.h>

namespace {
// Is the token [p, p+n) exactly `word`?
bool tokenIs(const char* p, size_t n, const char* word) { return n == strlen(word) && memcmp(p, word, n) == 0; }

bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }
}  // namespace

HttpRequest httpRoute(const char* line) {
    const HttpRequest bad{HttpRoute::BadRequest, false};
    if (!line) return bad;
    // Three tokens separated by single spaces: METHOD SP TARGET SP VERSION.
    const char* sp1 = strchr(line, ' ');
    if (!sp1 || sp1 == line) return bad;
    const char* target = sp1 + 1;
    const char* sp2 = strchr(target, ' ');
    if (!sp2 || sp2 == target) return bad;
    const char* version = sp2 + 1;
    if (strchr(version, ' ')) return bad;
    if (strncmp(version, "HTTP/1.", 7) != 0 || strlen(version) != 8) return bad;

    const size_t methodLen = sp1 - line;
    for (size_t i = 0; i < methodLen; ++i)
        if (!isUpper(line[i])) return bad;
    if (*target != '/') return bad;

    const bool get = tokenIs(line, methodLen, "GET");
    const bool head = tokenIs(line, methodLen, "HEAD");
    if (!get && !head) return {HttpRoute::MethodNotAllowed, false};

    // Path ends at the query string or at the space.
    size_t pathLen = sp2 - target;
    const char* q = static_cast<const char*>(memchr(target, '?', pathLen));
    if (q) pathLen = q - target;

    HttpRoute r = HttpRoute::NotFound;
    if (tokenIs(target, pathLen, "/")) r = HttpRoute::Index;
    else if (tokenIs(target, pathLen, "/status") || tokenIs(target, pathLen, "/status/")) r = HttpRoute::Status;
    else if (tokenIs(target, pathLen, "/log")) r = HttpRoute::Log;
    return {r, head};
}

int httpStatusCode(HttpRoute r) {
    switch (r) {
        case HttpRoute::Status:
        case HttpRoute::Index:
        case HttpRoute::Log: return 200;
        case HttpRoute::NotFound: return 404;
        case HttpRoute::MethodNotAllowed: return 405;
        case HttpRoute::BadRequest: return 400;
    }
    return 500;
}

const char* httpReason(int code) {
    switch (code) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
    }
    return "Internal Server Error";
}

size_t httpHeader(int code, const char* contentType, size_t bodyLen, char* out, size_t cap) {
    const int n = snprintf(out, cap,
                           "HTTP/1.1 %d %s\r\n"
                           "Content-Type: %s\r\n"
                           "Content-Length: %u\r\n"
                           "Cache-Control: no-store\r\n"
                           "Connection: close\r\n"
                           "\r\n",
                           code, httpReason(code), contentType, (unsigned)bodyLen);
    if (n < 0 || (size_t)n >= cap) {
        if (cap) out[0] = 0;
        return 0;
    }
    return n;
}
