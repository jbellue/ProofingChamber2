#include <unity.h>
#include <cstring>

#include "../../src/SimpleTime.h"
#include "../../src/TemperatureLimits.h"
#include "../../src/services/WebState.h"
#include "../../src/TimezoneHelpers.h"

void setUp() {}
void tearDown() {}

void test_simple_time_wraps_hours_and_minutes() {
    SimpleTime t(0, 23, 59);
    t.incrementMinutes();
    TEST_ASSERT_EQUAL_INT(1, t.days);
    TEST_ASSERT_EQUAL_INT(0, t.hours);
    TEST_ASSERT_EQUAL_INT(0, t.minutes);

    t.decrementMinutes();
    TEST_ASSERT_EQUAL_INT(23, t.hours);
    TEST_ASSERT_EQUAL_INT(59, t.minutes);
}

void test_simple_time_comparison() {
    TEST_ASSERT_TRUE(SimpleTime(0, 1, 0) < SimpleTime(0, 2, 0));
    TEST_ASSERT_TRUE(SimpleTime(1, 0, 0) > SimpleTime(0, 23, 59));
    TEST_ASSERT_TRUE(SimpleTime(0, 5, 5) == SimpleTime(0, 5, 5));
}

void test_temperature_limits_are_clamped_and_ordered() {
    TEST_ASSERT_TRUE(temperature::isValidLimitPair(20, 30));
    TEST_ASSERT_FALSE(temperature::isValidLimitPair(30, 20));
    TEST_ASSERT_FALSE(temperature::isValidLimitPair(-51, 20));

    const auto target = temperature::heatingLowerTarget();
    TEST_ASSERT_EQUAL_INT(29, temperature::clampLimitWithPartner(40, target, 30));
    TEST_ASSERT_EQUAL_INT(temperature::MIN_LIMIT,
                          temperature::clampLimitWithPartner(-100, target, 30));

    const auto upper = temperature::heatingUpperTarget();
    TEST_ASSERT_EQUAL_INT(21, temperature::clampLimitWithPartner(20, upper, 20));
    TEST_ASSERT_EQUAL_INT(temperature::MAX_LIMIT,
                          temperature::clampLimitWithPartner(1000, upper, 20));
}

void test_web_state_json_contains_all_fields() {
    services::WebState state;
    state.temperature = 23.4f;
    state.mode = "heating";
    state.screenName = "Proofing";
    state.proofingStartTime = 1767225600;

    char output[256];
    const size_t length = services::formatWebStateJson(output, sizeof(output), state);
    TEST_ASSERT_GREATER_THAN(0, length);
    TEST_ASSERT_NOT_NULL(strstr(output, "\"temperature\":23.4"));
    TEST_ASSERT_NOT_NULL(strstr(output, "\"mode\":\"heating\""));
    TEST_ASSERT_NOT_NULL(strstr(output, "\"screenName\":\"Proofing\""));
    TEST_ASSERT_NOT_NULL(strstr(output, "\"proofingStartTime\":1767225600"));
    TEST_ASSERT_NULL(strstr(output, "coolingEndTime"));
}

void test_web_state_json_reports_overflow() {
    services::WebState state;
    char output[8];
    TEST_ASSERT_EQUAL_UINT(0, services::formatWebStateJson(output, sizeof(output), state));
}

void test_timezone_data_is_generated() {
    TEST_ASSERT_GREATER_THAN(0, timezones::TIMEZONE_COUNT);
    TEST_ASSERT_GREATER_THAN(0, timezones::getContinentCount());
    TEST_ASSERT_TRUE(timezones::DEFAULT_TIMEZONE_INDEX >= 0);
    TEST_ASSERT_TRUE(timezones::DEFAULT_TIMEZONE_INDEX < timezones::TIMEZONE_COUNT);
    TEST_ASSERT_NOT_NULL(timezones::getContinentName(0));

    const timezones::Timezone& defaultZone =
        timezones::TIMEZONES[timezones::DEFAULT_TIMEZONE_INDEX];
    TEST_ASSERT_EQUAL_STRING("Europe", defaultZone.continent);
    TEST_ASSERT_EQUAL_STRING("Paris", defaultZone.name);
    TEST_ASSERT_TRUE(defaultZone.posixString[0] != '\0');
    TEST_ASSERT_EQUAL_INT(timezones::DEFAULT_TIMEZONE_INDEX,
                          timezones::findTimezoneIndexByName("Europe", "Paris"));
}

int main(int argc, char** argv) {
    UNITY_BEGIN();
    RUN_TEST(test_simple_time_wraps_hours_and_minutes);
    RUN_TEST(test_simple_time_comparison);
    RUN_TEST(test_temperature_limits_are_clamped_and_ordered);
    RUN_TEST(test_web_state_json_contains_all_fields);
    RUN_TEST(test_web_state_json_reports_overflow);
    RUN_TEST(test_timezone_data_is_generated);
    return UNITY_END();
}
