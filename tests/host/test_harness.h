#ifndef TEST_HARNESS_H
#define TEST_HARNESS_H

#include <stddef.h>
#include <stdio.h>

/* Minimal assertion/reporting harness for the S4 host unit tests.
 * No third-party dependency: a test file exports an array of ut_case_t and
 * test_main.c runs every suite. Each UT id is printed exactly once as
 * "UT-XXX-NN PASS" or "UT-XXX-NN FAIL". */

typedef void (*ut_fn_t)(void);

typedef struct {
    const char *id;
    ut_fn_t fn;
} ut_case_t;

extern const char *tf_current_id;
extern int tf_fail_count;
extern int tf_assert_count;
extern int tf_total_pass;
extern int tf_total_fail;
extern long tf_total_asserts;

void tf_fail(const char *file, int line, const char *expr);
int tf_run_suite(const char *suite, const ut_case_t *cases, size_t count);

/* Non-fatal assertion: keeps the case running, marks the case FAIL. */
#define TF_CHECK(cond)                                                              \
    do {                                                                            \
        tf_assert_count++;                                                          \
        if (!(cond))                                                                \
            tf_fail(__FILE__, __LINE__, #cond);                                     \
    } while (0)

/* Fatal assertion for the current case (returns from the case function). */
#define TF_REQUIRE(cond)                                                            \
    do {                                                                            \
        tf_assert_count++;                                                          \
        if (!(cond)) {                                                              \
            tf_fail(__FILE__, __LINE__, #cond);                                     \
            return;                                                                 \
        }                                                                           \
    } while (0)

#define UT_CASE(id_, fn_) { id_, fn_ }

#endif
