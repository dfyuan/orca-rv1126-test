#include "test_harness.h"

const char *tf_current_id = "";
int tf_fail_count = 0;
int tf_assert_count = 0;
int tf_total_pass = 0;
int tf_total_fail = 0;
long tf_total_asserts = 0;

void tf_fail(const char *file, int line, const char *expr)
{
    tf_fail_count++;
    printf("  ASSERT FAIL [%s] %s:%d: %s\n", tf_current_id, file, line, expr);
    fflush(stdout);
}

int tf_run_suite(const char *suite, const ut_case_t *cases, size_t count)
{
    int suite_fail = 0;
    printf("SUITE %s (%zu cases)\n", suite, count);
    for (size_t i = 0; i < count; ++i) {
        tf_current_id = cases[i].id;
        tf_fail_count = 0;
        tf_assert_count = 0;
        cases[i].fn();
        tf_total_asserts += tf_assert_count;
        if (tf_fail_count == 0) {
            tf_total_pass++;
            printf("%s PASS (%d assertions)\n", cases[i].id, tf_assert_count);
        } else {
            tf_total_fail++;
            suite_fail++;
            printf("%s FAIL (%d failed of %d assertions)\n", cases[i].id, tf_fail_count,
                   tf_assert_count);
        }
        fflush(stdout);
    }
    return suite_fail;
}
