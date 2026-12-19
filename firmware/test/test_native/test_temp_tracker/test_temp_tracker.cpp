// Native tests for TempTracker: last-good value, age and freshness.

#include <unity.h>

#include "temp_tracker.h"

void setUp() {}
void tearDown() {}

namespace {
Ds18b20Reading ok(float c) { return {Ds18b20Status::Ok, c}; }
Ds18b20Reading bad(Ds18b20Status s) { return {s, 0}; }
}  // namespace

static void test_starts_with_no_value_and_not_fresh() {
    TempTracker t;
    TEST_ASSERT_FALSE(t.hasValue());
    TEST_ASSERT_FALSE(t.fresh(1000));
    TEST_ASSERT_EQUAL_UINT32(0, t.ageMs(1000));
    TEST_ASSERT_EQUAL_UINT32(0, t.reads());
}

static void test_good_reading_is_kept_with_its_age() {
    TempTracker t;
    t.record(ok(21.25f), 5000);
    TEST_ASSERT_TRUE(t.hasValue());
    TEST_ASSERT_EQUAL_FLOAT(21.25f, t.celsius());
    TEST_ASSERT_EQUAL_UINT32(7000, t.ageMs(12000));
    TEST_ASSERT_TRUE(t.fresh(12000));
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::Ok, (int)t.lastStatus());
}

static void test_failure_keeps_last_good_value_and_its_age_keeps_growing() {
    TempTracker t;
    t.record(ok(20.5f), 0);
    t.record(bad(Ds18b20Status::CrcMismatch), 30000);
    TEST_ASSERT_TRUE(t.hasValue());
    TEST_ASSERT_EQUAL_FLOAT(20.5f, t.celsius());
    TEST_ASSERT_EQUAL_UINT32(30000, t.ageMs(30000));
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::CrcMismatch, (int)t.lastStatus());
    TEST_ASSERT_EQUAL_UINT32(2, t.reads());
    TEST_ASSERT_EQUAL_UINT32(1, t.failures());
}

static void test_fresh_until_the_limit_then_stale() {
    TempTracker t;
    t.record(ok(20.0f), 1000);
    TEST_ASSERT_TRUE(t.fresh(1000 + TempTracker::kFreshMs - 1));
    TEST_ASSERT_FALSE(t.fresh(1000 + TempTracker::kFreshMs));
}

static void test_a_new_good_reading_restores_freshness() {
    TempTracker t;
    t.record(ok(20.0f), 0);
    t.record(bad(Ds18b20Status::NoDevice), 200000);
    TEST_ASSERT_FALSE(t.fresh(200000));
    t.record(ok(19.5f), 230000);
    TEST_ASSERT_TRUE(t.fresh(230000));
    TEST_ASSERT_EQUAL_FLOAT(19.5f, t.celsius());
}

static void test_failure_before_any_good_reading_has_no_value() {
    TempTracker t;
    t.record(bad(Ds18b20Status::BusLow), 1000);
    TEST_ASSERT_FALSE(t.hasValue());
    TEST_ASSERT_FALSE(t.fresh(1000));
    TEST_ASSERT_EQUAL_INT((int)Ds18b20Status::BusLow, (int)t.lastStatus());
}

static void test_age_survives_millis_wraparound() {
    TempTracker t;
    t.record(ok(22.0f), 0xFFFFF000u);  // 4096 ms before the wrap
    TEST_ASSERT_EQUAL_UINT32(4096 + 1000, t.ageMs(1000));
    TEST_ASSERT_TRUE(t.fresh(1000));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_starts_with_no_value_and_not_fresh);
    RUN_TEST(test_good_reading_is_kept_with_its_age);
    RUN_TEST(test_failure_keeps_last_good_value_and_its_age_keeps_growing);
    RUN_TEST(test_fresh_until_the_limit_then_stale);
    RUN_TEST(test_a_new_good_reading_restores_freshness);
    RUN_TEST(test_failure_before_any_good_reading_has_no_value);
    RUN_TEST(test_age_survives_millis_wraparound);
    return UNITY_END();
}
