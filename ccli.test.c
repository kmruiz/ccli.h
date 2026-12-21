#define CCLI_H_IMPLEMENTATION
#include "ccli.h"

#include <assert.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define CCLI_TEST(case) \
void case (void)

#define CCLI_DEFINE(...) \
ccli_define(&cli, CCLI_ARG(__VA_ARGS__));

#define CCLI_SETUP(...) \
ccli cli = {0}; \
CCLI_DEFINE(__VA_ARGS__)

#define CCLI_RUN(_argc, ...) \
int argc = (_argc) + 1; \
char *argv[] = { (char *) __func__, __VA_ARGS__ }; \
ccli_parse(&cli, argc, argv);

#define CCLI_ASSERT_BOOL_EQ(flag, val) do { \
ccli_resolution v = ccli_resolve(&cli, flag); \
assert(ccli_is_provided(&v)); \
assert(ccli_get_boolean(&v) == (val)); \
} while (0)

#define CCLI_ASSERT_INT_EQ(flag, val) do { \
ccli_resolution v = ccli_resolve(&cli, flag); \
assert(ccli_is_provided(&v)); \
assert(ccli_get_int(&v) == (val)); \
} while (0)

#define CCLI_ASSERT_STRING_EQ(flag, val) do { \
ccli_resolution v = ccli_resolve(&cli, flag); \
assert(ccli_is_provided(&v)); \
const char *actual = ccli_get_string(&v); \
assert(actual != NULL); \
assert(strcmp(actual, (val)) == 0); \
} while (0)

#define CCLI_ASSERT_NOT_PROVIDED(flag) do { \
ccli_resolution v = ccli_resolve(&cli, flag); \
assert(!ccli_is_provided(&v)); \
} while (0)

#define CT(test) do { \
printf("> " #test "\n"); \
test(); \
} while (0)

static void assert_next_int(ccli_resolution *resolution, int expected) {
  assert(ccli_is_provided(resolution));
  assert(ccli_get_int(resolution) == expected);
}

static void assert_next_string(ccli_resolution *resolution, const char *expected) {
  assert(ccli_is_provided(resolution));
  const char *actual = ccli_get_string(resolution);
  assert(actual != NULL);
  assert(strcmp(actual, expected) == 0);
}

static void assert_child_aborts(pid_t child) {
  int status;
  assert(waitpid(child, &status, 0) == child);
  assert(WIFSIGNALED(status));
  assert(WTERMSIG(status) == SIGABRT);
}

#define CCLI_EXPECT_ABORT(...) do { \
pid_t child = fork(); \
assert(child >= 0); \
if (child == 0) { \
  __VA_ARGS__; \
  _Exit(0); \
} \
assert_child_aborts(child); \
} while (0)

#define CCLI_EXPECT_SUCCESS(...) do { \
pid_t child = fork(); \
assert(child >= 0); \
if (child == 0) { \
  __VA_ARGS__; \
  _Exit(0); \
} \
assert_child_succeeds(child); \
} while (0)

static char test_dir[] = "/tmp/ccli-test-XXXXXX";
static char test_file[256];
static char test_missing[256];

static void create_path_fixture(void) {
  assert(mkdtemp(test_dir) != NULL);

  int file_length = snprintf(test_file, sizeof test_file, "%s/input.txt", test_dir);
  assert(file_length > 0 && (size_t) file_length < sizeof test_file);

  int missing_length = snprintf(test_missing, sizeof test_missing, "%s/missing.txt", test_dir);
  assert(missing_length > 0 && (size_t) missing_length < sizeof test_missing);

  int fd = open(test_file, O_CREAT | O_EXCL | O_WRONLY, 0600);
  assert(fd >= 0);
  assert(close(fd) == 0);
  assert(chmod(test_file, 0600) == 0);
}

static void destroy_path_fixture(void) {
  assert(unlink(test_file) == 0);
  assert(rmdir(test_dir) == 0);
}

CCLI_TEST(supports_boolean_flags_like_help) {
  CCLI_SETUP(.long_name = "help", .takes_value = false);
  CCLI_RUN(1, "--help");
  CCLI_ASSERT_BOOL_EQ("help", true);
}

CCLI_TEST(supports_negated_boolean_flags_like_help) {
  CCLI_SETUP(.long_name = "help", .takes_value = false);
  CCLI_RUN(1, "--!help");
  CCLI_ASSERT_BOOL_EQ("help", false);
}

CCLI_TEST(supports_short_boolean_flags) {
  CCLI_SETUP(.long_name = "help", .short_name = "h", .takes_value = false);
  CCLI_RUN(1, "-h");
  CCLI_ASSERT_BOOL_EQ("help", true);
}

CCLI_TEST(supports_negated_short_boolean_flags) {
  CCLI_SETUP(.long_name = "help", .short_name = "h", .takes_value = false);
  CCLI_RUN(1, "-!h");
  CCLI_ASSERT_BOOL_EQ("help", false);
}

CCLI_TEST(supports_commented_out_boolean_flags) {
  CCLI_SETUP(.long_name = "help", .takes_value = false);
  CCLI_RUN(1, "--/help");

  ccli_resolution v = ccli_resolve(&cli, "help");
  assert(ccli_is_provided(&v));
  assert(ccli_is_commented_out(&v));
  assert(ccli_get_boolean(&v));
}

CCLI_TEST(supports_explicit_false_boolean_values) {
  CCLI_SETUP(.long_name = "help");
  CCLI_RUN(2, "--help", "false");
  CCLI_ASSERT_BOOL_EQ("help", false);
}

CCLI_TEST(supports_integer_flags) {
  CCLI_SETUP(.long_name = "intval");
  CCLI_RUN(2, "--intval", "42");
  CCLI_ASSERT_INT_EQ("intval", 42);
}

CCLI_TEST(supports_negative_integer_values) {
  CCLI_SETUP(.long_name = "intval");
  CCLI_RUN(2, "--intval", "-42");
  CCLI_ASSERT_INT_EQ("intval", -42);
}

CCLI_TEST(supports_multiple_values_for_the_same_flag) {
  CCLI_SETUP(.long_name = "intval");
  CCLI_RUN(4, "--intval", "2", "--intval", "3");

  ccli_resolution v = ccli_resolve(&cli, "intval");
  assert_next_int(&v, 2);
  assert_next_int(&v, 3);
  assert(!ccli_is_provided(&v));
}

CCLI_TEST(supports_commented_out_integer_values) {
  CCLI_SETUP(.long_name = "intval");
  CCLI_RUN(2, "--/intval", "42");

  ccli_resolution v = ccli_resolve(&cli, "intval");
  assert(ccli_is_provided(&v));
  assert(ccli_is_commented_out(&v));
  assert(ccli_get_int(&v) == 42);
}

CCLI_TEST(supports_string_flags) {
  CCLI_SETUP(.long_name = "output");
  CCLI_RUN(2, "--output", "result.txt");
  CCLI_ASSERT_STRING_EQ("output", "result.txt");
}

CCLI_TEST(supports_short_value_flags) {
  CCLI_SETUP(.long_name = "output", .short_name = "o");
  CCLI_RUN(2, "-o", "result.txt");
  CCLI_ASSERT_STRING_EQ("output", "result.txt");
}

CCLI_TEST(supports_positional_arguments) {
  CCLI_SETUP(.long_name = "help", .takes_value = false);
  CCLI_RUN(2, "input.c", "header.h");

  ccli_resolution positional = ccli_resolve_positional(&cli);
  assert_next_string(&positional, "input.c");
  assert_next_string(&positional, "header.h");
  assert(!ccli_is_provided(&positional));
}

CCLI_TEST(supports_mixed_flags_and_positionals) {
  CCLI_SETUP(.long_name = "verbose", .takes_value = false);
  CCLI_DEFINE(.long_name = "output");
  CCLI_RUN(4, "--verbose", "input.c", "--output", "result.txt");

  CCLI_ASSERT_BOOL_EQ("verbose", true);
  CCLI_ASSERT_STRING_EQ("output", "result.txt");

  ccli_resolution positional = ccli_resolve_positional(&cli);
  assert_next_string(&positional, "input.c");
  assert(!ccli_is_provided(&positional));
}

CCLI_TEST(prints_help) {
  CCLI_SETUP(
    .long_name = "help",
    .short_name = "h",
    .help = "Show this help",
    .takes_value = false
  );
  CCLI_RUN(1, "--help");

  FILE *output = tmpfile();
  assert(output != NULL);
  ccli_help(output, &cli);
  rewind(output);

  char buffer[512] = {0};
  assert(fread(buffer, 1, sizeof buffer - 1, output) > 0);
  assert(strstr(buffer, "--help") != NULL);
  assert(strstr(buffer, "-h") != NULL);
  assert(strstr(buffer, "Show this help") != NULL);
  assert(fclose(output) == 0);
}

CCLI_TEST(supports_file_paths) {
  CCLI_SETUP(.long_name = "fileval");
  CCLI_RUN(2, "--fileval", test_file);

  ccli_resolution v = ccli_resolve(&cli, "fileval");
  assert(ccli_is_provided(&v));
  const char *actual = ccli_get_path(&v, CCLI_PATH_FILE | CCLI_PATH_EXISTS, 0);
  assert(actual != NULL);
  assert(strcmp(actual, test_file) == 0);
}

CCLI_TEST(supports_directory_paths) {
  CCLI_SETUP(.long_name = "dirval");
  CCLI_RUN(2, "--dirval", test_dir);

  ccli_resolution v = ccli_resolve(&cli, "dirval");
  assert(ccli_is_provided(&v));
  const char *actual = ccli_get_path(&v, CCLI_PATH_DIRECTORY | CCLI_PATH_EXISTS, 0);
  assert(actual != NULL);
  assert(strcmp(actual, test_dir) == 0);
}

CCLI_TEST(rejects_wrong_path_types) {
  CCLI_SETUP(.long_name = "fileval");
  CCLI_RUN(2, "--fileval", test_file);

  ccli_resolution v = ccli_resolve(&cli, "fileval");
  assert(ccli_is_provided(&v));
  assert(ccli_get_path(&v, CCLI_PATH_DIRECTORY | CCLI_PATH_EXISTS, 0) == NULL);
}

CCLI_TEST(accepts_matching_path_permissions) {
  CCLI_SETUP(.long_name = "fileval");
  CCLI_RUN(2, "--fileval", test_file);

  ccli_resolution v = ccli_resolve(&cli, "fileval");
  assert(ccli_is_provided(&v));
  const char *actual = ccli_get_path(
    &v,
    CCLI_PATH_FILE | CCLI_PATH_WITH_PERMISSIONS | CCLI_PATH_EXISTS,
    0600
  );
  assert(actual != NULL);
  assert(strcmp(actual, test_file) == 0);
}

CCLI_TEST(rejects_insufficient_path_permissions) {
  assert(chmod(test_file, 0400) == 0);

  CCLI_SETUP(.long_name = "fileval");
  CCLI_RUN(2, "--fileval", test_file);

  ccli_resolution v = ccli_resolve(&cli, "fileval");
  assert(ccli_is_provided(&v));
  assert(ccli_get_path(
    &v,
    CCLI_PATH_FILE | CCLI_PATH_WITH_PERMISSIONS | CCLI_PATH_EXISTS,
    0600
  ) == NULL);

  assert(chmod(test_file, 0600) == 0);
}

/* Scanner regression tests. */

CCLI_TEST(resolves_value_flag_after_boolean_flag) {
  CCLI_SETUP(.long_name = "verbose", .takes_value = false);
  CCLI_DEFINE(.long_name = "output");
  CCLI_RUN(3, "--verbose", "--output", "result.txt");

  CCLI_ASSERT_BOOL_EQ("verbose", true);
  CCLI_ASSERT_STRING_EQ("output", "result.txt");
}

CCLI_TEST(resolves_value_flag_after_positional) {
  CCLI_SETUP(.long_name = "output");
  CCLI_RUN(3, "input.c", "--output", "result.txt");
  CCLI_ASSERT_STRING_EQ("output", "result.txt");
}

CCLI_TEST(does_not_resolve_bare_positionals_as_named_flags) {
  CCLI_SETUP(.long_name = "help", .takes_value = false);
  CCLI_RUN(1, "help");

  CCLI_ASSERT_NOT_PROVIDED("help");

  ccli_resolution positional = ccli_resolve_positional(&cli);
  assert_next_string(&positional, "help");
  assert(!ccli_is_provided(&positional));
}

CCLI_TEST(does_not_resolve_option_values_as_named_flags) {
  CCLI_SETUP(.long_name = "output");
  CCLI_DEFINE(.long_name = "help", .takes_value = false);
  CCLI_RUN(2, "--output", "help");

  CCLI_ASSERT_STRING_EQ("output", "help");
  CCLI_ASSERT_NOT_PROVIDED("help");
}

CCLI_TEST(returns_missing_paths_when_existence_is_not_requested) {
  CCLI_SETUP(.long_name = "fileval");
  CCLI_RUN(2, "--fileval", test_missing);

  ccli_resolution v = ccli_resolve(&cli, "fileval");
  assert(ccli_is_provided(&v));
  const char *actual = ccli_get_path(&v, CCLI_PATH_FILE, 0);
  assert(actual != NULL);
  assert(strcmp(actual, test_missing) == 0);
}

/* Validation regressions. Child processes isolate expected aborts. */

CCLI_TEST(rejects_missing_value_at_end) {
  CCLI_EXPECT_ABORT(
    CCLI_SETUP(.long_name = "output");
    CCLI_RUN(1, "--output");
  );
}

CCLI_TEST(rejects_missing_value_before_another_flag) {
  CCLI_EXPECT_ABORT(
    CCLI_SETUP(.long_name = "output");
    CCLI_DEFINE(.long_name = "verbose", .takes_value = false);
    CCLI_RUN(2, "--output", "--verbose");
  );
}

CCLI_TEST(rejects_strtol_overflow) {
  CCLI_EXPECT_ABORT(
    CCLI_SETUP(.long_name = "intval");
    CCLI_RUN(2, "--intval", "999999999999999999999999999999");
    ccli_resolution v = ccli_resolve(&cli, "intval");
    assert(ccli_is_provided(&v));
    (void) ccli_get_int(&v);
  );
}

CCLI_TEST(rejects_int32_overflow) {
  CCLI_EXPECT_ABORT(
    CCLI_SETUP(.long_name = "intval");
    CCLI_RUN(2, "--intval", "2147483648");
    ccli_resolution v = ccli_resolve(&cli, "intval");
    assert(ccli_is_provided(&v));
    (void) ccli_get_int(&v);
  );
}

CCLI_TEST(accepts_int32_boundaries) {
  CCLI_SETUP(.long_name = "intval");
  CCLI_RUN(4, "--intval", "2147483647", "--intval", "-2147483648");

  ccli_resolution v = ccli_resolve(&cli, "intval");
  assert_next_int(&v, INT32_MAX);
  assert_next_int(&v, INT32_MIN);
  assert(!ccli_is_provided(&v));
}

int main(void) {
  CT(supports_boolean_flags_like_help);
  CT(supports_negated_boolean_flags_like_help);
  CT(supports_short_boolean_flags);
  CT(supports_negated_short_boolean_flags);
  CT(supports_commented_out_boolean_flags);
  CT(supports_explicit_false_boolean_values);
  CT(supports_integer_flags);
  CT(supports_negative_integer_values);
  CT(supports_multiple_values_for_the_same_flag);
  CT(supports_commented_out_integer_values);
  CT(supports_string_flags);
  CT(supports_short_value_flags);
  CT(supports_positional_arguments);
  CT(supports_mixed_flags_and_positionals);
  CT(prints_help);

  create_path_fixture();
  CT(supports_file_paths);
  CT(supports_directory_paths);
  CT(rejects_wrong_path_types);
  CT(accepts_matching_path_permissions);
  CT(rejects_insufficient_path_permissions);

  CT(resolves_value_flag_after_boolean_flag);
  CT(resolves_value_flag_after_positional);
  CT(does_not_resolve_bare_positionals_as_named_flags);
  CT(does_not_resolve_option_values_as_named_flags);
  CT(returns_missing_paths_when_existence_is_not_requested);

  CT(accepts_int32_boundaries);
  CT(rejects_missing_value_at_end);
  CT(rejects_missing_value_before_another_flag);
  CT(rejects_strtol_overflow);
  CT(rejects_int32_overflow);

  destroy_path_fixture();
  return 0;
}
