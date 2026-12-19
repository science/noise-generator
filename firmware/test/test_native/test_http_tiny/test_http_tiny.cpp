// Native tests for HttpTiny: request-line routing and response headers.

#include <unity.h>

#include <string.h>

#include <string>

#include "http_tiny.h"

void setUp() {}
void tearDown() {}

namespace {
HttpRoute route(const char* line) { return httpRoute(line).route; }
void assertRoute(HttpRoute want, const char* line) {
    TEST_ASSERT_EQUAL_INT_MESSAGE((int)want, (int)route(line), line);
}
}  // namespace

static void test_status_routes() {
    assertRoute(HttpRoute::Status, "GET /status HTTP/1.1");
    assertRoute(HttpRoute::Status, "GET /status HTTP/1.0");
    assertRoute(HttpRoute::Status, "GET /status?cachebust=1 HTTP/1.1");
    assertRoute(HttpRoute::Status, "GET /status/ HTTP/1.1");
}

static void test_log_route() {
    assertRoute(HttpRoute::Log, "GET /log HTTP/1.1");
    assertRoute(HttpRoute::Log, "GET /log?x HTTP/1.1");
    assertRoute(HttpRoute::NotFound, "GET /logs HTTP/1.1");
    TEST_ASSERT_EQUAL_INT(200, httpStatusCode(HttpRoute::Log));
}

static void test_index_and_not_found() {
    assertRoute(HttpRoute::Index, "GET / HTTP/1.1");
    assertRoute(HttpRoute::NotFound, "GET /statusx HTTP/1.1");
    assertRoute(HttpRoute::NotFound, "GET /status/extra HTTP/1.1");
    assertRoute(HttpRoute::NotFound, "GET /../etc/passwd HTTP/1.1");
    assertRoute(HttpRoute::NotFound, "GET /STATUS HTTP/1.1");
}

static void test_head_is_allowed_and_flagged() {
    const HttpRequest r = httpRoute("HEAD /status HTTP/1.1");
    TEST_ASSERT_EQUAL_INT((int)HttpRoute::Status, (int)r.route);
    TEST_ASSERT_TRUE(r.head);
    TEST_ASSERT_FALSE(httpRoute("GET /status HTTP/1.1").head);
}

static void test_other_methods_are_not_allowed() {
    assertRoute(HttpRoute::MethodNotAllowed, "POST /status HTTP/1.1");
    assertRoute(HttpRoute::MethodNotAllowed, "PUT / HTTP/1.1");
    assertRoute(HttpRoute::MethodNotAllowed, "DELETE /status HTTP/1.1");
}

static void test_garbage_is_a_bad_request() {
    assertRoute(HttpRoute::BadRequest, "");
    assertRoute(HttpRoute::BadRequest, "GET");
    assertRoute(HttpRoute::BadRequest, "GET /status");              // no version
    assertRoute(HttpRoute::BadRequest, "GET status HTTP/1.1");      // path must start with /
    assertRoute(HttpRoute::BadRequest, "GET /status SMTP/1.1");
    assertRoute(HttpRoute::BadRequest, "\x16\x03\x01\x02\x00");     // a TLS ClientHello
    assertRoute(HttpRoute::BadRequest, "get /status HTTP/1.1");     // methods are case-sensitive
    assertRoute(HttpRoute::BadRequest, "GET  /status HTTP/1.1");    // double space
    assertRoute(HttpRoute::BadRequest, "GET /status HTTP/1.1 extra");
}

static void test_overlong_path_is_not_found_not_a_crash() {
    std::string line = "GET /" + std::string(5000, 'a') + " HTTP/1.1";
    assertRoute(HttpRoute::NotFound, line.c_str());
}

static void test_status_codes_and_reasons() {
    TEST_ASSERT_EQUAL_INT(200, httpStatusCode(HttpRoute::Status));
    TEST_ASSERT_EQUAL_INT(200, httpStatusCode(HttpRoute::Index));
    TEST_ASSERT_EQUAL_INT(404, httpStatusCode(HttpRoute::NotFound));
    TEST_ASSERT_EQUAL_INT(405, httpStatusCode(HttpRoute::MethodNotAllowed));
    TEST_ASSERT_EQUAL_INT(400, httpStatusCode(HttpRoute::BadRequest));
    TEST_ASSERT_EQUAL_STRING("OK", httpReason(200));
    TEST_ASSERT_EQUAL_STRING("Bad Request", httpReason(400));
    TEST_ASSERT_EQUAL_STRING("Not Found", httpReason(404));
    TEST_ASSERT_EQUAL_STRING("Method Not Allowed", httpReason(405));
}

static void test_header_format() {
    char buf[256];
    const size_t n = httpHeader(200, "application/json", 42, buf, sizeof buf);
    TEST_ASSERT_EQUAL_UINT(strlen(buf), n);
    TEST_ASSERT_EQUAL_STRING(
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: 42\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        "\r\n",
        buf);
}

static void test_header_refuses_a_small_buffer() {
    char buf[20];
    TEST_ASSERT_EQUAL_UINT(0, httpHeader(200, "application/json", 42, buf, sizeof buf));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_status_routes);
    RUN_TEST(test_log_route);
    RUN_TEST(test_index_and_not_found);
    RUN_TEST(test_head_is_allowed_and_flagged);
    RUN_TEST(test_other_methods_are_not_allowed);
    RUN_TEST(test_garbage_is_a_bad_request);
    RUN_TEST(test_overlong_path_is_not_found_not_a_crash);
    RUN_TEST(test_status_codes_and_reasons);
    RUN_TEST(test_header_format);
    RUN_TEST(test_header_refuses_a_small_buffer);
    return UNITY_END();
}
