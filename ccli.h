/**
 * Copyright (c) 2026 Kevin Mas Ruiz
 * SPDX-License-Identifier: MIT
 *
 * parser for command line arguments.
 *
 * To use in your project, just download this file and include it in your project.
 * In your entrypoint file (usually main.c) define CCLI_H_IMPLEMENTATION
 * and then include this file so the actual implementations are imported.
 *
 * A simple example on how to use the library can be found in ccli.test.c
 * in this same repository: https://codeberg.org/kmruiz/ccli.h/ccli.test.c
 * --------------------------------------------------
 * Changelog:
 *   - 0.1 basic implementation based on the lwc compiler.
 *         supports ints, strings, bools and paths with permission checking.
 * --------------------------------------------------
 * Known limitations:
 *   - 0.1 . only supports up to 64 CLI arguments because we
 *         are using an uint64_t in cli_resolution to track the
 *         indices of arguments using the bit position.
 *         . does not support the --x=value syntax and actively rejects
 *         it
 *         . int values are limited to signed int 32 values.
 **/
#ifndef CCLI_H
#define CCLI_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#ifdef _WIN32
#error "Windows is not supported yet."
#endif

#ifndef CCLI_MAX_NUM_ARGS
#define CCLI_MAX_NUM_ARGS 32
#endif

#define CCLI_API
#define CCLI_OPTIONAL(default)
#define CCLI_BITFLAG_OF(type) int

#ifdef __cplusplus
extern "C" {
#endif
    typedef struct ccli_arg {
	const char	*long_name;
	const char	*short_name;
	const char	*help;
	bool      takes_value;
	const char	*__file;
	int		 __line;
    } ccli_arg;

    typedef struct ccli {
	int		  argc;
	char		**argv;
	ccli_arg	  args[CCLI_MAX_NUM_ARGS];
	uint32_t	  num_args;
    } ccli;

    typedef struct ccli_resolution {
	ccli		*cli;
	ccli_arg	*arg;
	uint64_t	 argv_indexes;
	uint64_t	 argv_comments;
    } ccli_resolution;

    typedef enum ccli_path_flags {
	// If it exists, it must be a file
	CCLI_PATH_FILE		   = 1,
	// If it exists, it must be a directory
	CCLI_PATH_DIRECTORY	   = 2,
	// It must exist
	CCLI_PATH_EXISTS	   = 4,
	// If it exists, it must at least have these permissions
	CCLI_PATH_WITH_PERMISSIONS = 8,
    } ccli_path_flags;

#define CCLI_ARG(...) (ccli_arg) { .__file = __FILE__, .__line = __LINE__, .takes_value = true, __VA_ARGS__ }

    /**
     * Defines a new argument with optionals long name, short name, help description and arity.
     * It's used like:
     * ```c
     * ccli cli = {0};
     * ccli_define(&cli, CLI_ARG(.long_name = "help", .short_name = "h", .help = "Shows this help.", .takes_value = false));
     * ```
     * You can define up to CCLI_MAX_NUM_ARGS arguments, which by default is 32. They are plenty, but if you need
     * more, you can define CCLI_MAX_NUM_ARGS yourself before importing this file.
     * It is done this way so we don't have to malloc/free data and everything can be stored in the stack.
     **/
    CCLI_API void ccli_define(ccli *cli, ccli_arg arg);
    /**
     * Stores the argc and argv into the cli struct and does an initial parsing sweep to ensure
     * that the format of the arguments is valid and that the arguments are known.
     * It's used like:
     * ```c
     * ccli cli = {0};
     * ccli_define(...);
     * ccli_parse(&cli, argc, argv);
     * ```
     * In general, this should be called only once at the beginning of the main function. It will abort with
     * relevant information if the user provides invalid arguments.
     **/
    CCLI_API void ccli_parse(ccli *cli, int argc, char **argv);
    /**
     * Returns a string (from argv) with the path to the current executable. Oftentimes it's just argv[0].
     * It's just a convenient method.
     **/
    CCLI_API const char *ccli_whoami(ccli *ccli);
    /**
     * Prints the help, based on the defined arguments (look at ccli_define for more info) into the
     * specified FILE descriptor. Usually you will want to print the help on invalid usages or when
     * a --help/-h argument was provided. 
     **/
    CCLI_API void ccli_help(FILE *file, ccli *ccli);
    /**
     * Resolves an argument by name. You can use the short or the long name indistinctly, as you wish.
     * If the argument was not defined and NDEBUG is not defined, it will abort and provide useful info
     * for debugging. If NDEBUG was defined (for example, a release build) the behaviour is undefined,
     * and likely will SEGFAULT. It's treated this way as these kind of errors are usually programmer
     * errors and should be catched on a debug build first.
     *
     * A ccli_resolution can be provided or commented, and a resolution can have multiple values. While
     * this feels complicated, it's easy to understand with a few examples.
     * ```
     * // Assume we have the following arguments to our CLI: --help/-h
     * <NO ARGV> => ccli_is_provided = false
     * --help => ccli_is_provided = true, ccli_is_commented_out = false
     * --/help => ccli_is_provided = true, ccli_is_commented_out = true
     * -h => ccli_is_provided = true, ccli_is_commented_out = false
     * -/h => ccli_is_provided = true, ccli_is_commented_out = true
     * ```
     * For a single argument, the user can provide multiple values, for example:
     * ```
     * --add 2 --add 3
     * ```
     * You usually use ccli_resolve as this if you want a single value:
     * ```c
     * ccli cli = {0};
     * ccli_define(...);
     * ccli_parse(...);
     * cli_resolution help = ccli_resolve(&cli, "help");
     * if (ccli_is_provided(&help) && ccli_get_boolean(&help)) {
     *    ccli_help(stderr, &cli);
     *    abort();
     * }
     * ```
     * For multiple values, you use it like this:
     * ```c
     * ccli cli = {0};
     * ccli_define(...);
     * ccli_parse(...);
     * cli_resolution add = ccli_resolve(&cli, "add");
     * int sum = 0;
     * while (ccli_is_provided(&add)) {
     *    sum += ccli_get_int(&add);
     * }
     * ```
     **/
    CCLI_API ccli_resolution ccli_resolve(ccli *cli, const char *arg);
    /**
     * Creates a resolution with all positional arguments (not named)
     * passed by the user. To consume all of them, you usually use
     * the tuple ccli_is_provided and ccli_get_* until ccli_is_provided is false.
     * For example:
     * ```c
     * ccli_resolution all_files = ccli_resolve_positional(&cli);
     * while (ccli_is_provided(&all_files)) {
     *    const char *file = ccli_get_path(&all_files, CCLI_PATH_FILE | CCLI_PATH_WITH_PERMISSIONS, 0600); // must be a file and be rw for us
     *    printf("Provided file: %s\n", file);
     * }
     * ```
     * In general this pattern can be used with any resolution (even named) to support multiple values in an argument.
     **/
    CCLI_API ccli_resolution ccli_resolve_positional(ccli *cli);
    /**
     * Consumes a single resolution and gets the int value of the argument. For example, for:
     * `--value 42 --value 64`
     * This code would print 42 64
     * ```c
     * ccli_resolution values = ccli_resolve(&cli, "value");
     * while (ccli_is_provided(&values)) {
     *    int val = ccli_get_int(&values);
     *    printf("%d ", val);
     * }
     * ```
     * It aborts with a useful error message when the value is not a number.
     **/
    CCLI_API int ccli_get_int(ccli_resolution *resolution);
    /**
     * Take a look at ccli_get_int on how to use this function. Basically it's the same but returns a boolean value from an argument.
     * A few examples on what it will return:
     * ```
     * .takes_value = false
     * --help => true
     * --!help => false
     * .takes_value = true
     * --help false => false
     * --help true => true
     * --help yes => false (only true is accepted).
     * ```
     * The negation syntax (the bang on !help) works also for short names, so --!help and -!h are identical.
     **/
    CCLI_API bool ccli_get_boolean(ccli_resolution *resolution);

    /**
     * Take a look at ccli_get_int on how to use this function. Basically it's the same but returns the string in argv.
     **/
    CCLI_API const char *ccli_get_string(ccli_resolution *resolution);
    
    /**
     * Take a look at ccli_get_int on how to use this function. The specifics of this function are:
     * It returns null if the constraints defined in flags and expected_permissions are not fulfilled.
     *
     * flags is a bitflag of ccli_path_flags. They are pretty self-explanatory, so I'm not going into the details here,
     * the only more complicated example is CCLI_PATH_WITH_PERMISSIONS, which assumes you provide expected_permissions.
     *
     * If CCLI_PATH_WITH_PERMISSIONS is provided and expected_permissions expected a permission mask. A file or a directory
     * must _at least_ be a superset of the expected permissions. So for example, if we want 0600 and the file is 0777, it will
     * be accepted because the current user can read and write.
     **/
    CCLI_API const char *ccli_get_path(ccli_resolution *resolution, CCLI_BITFLAG_OF(ccli_path_flags) flags, CCLI_OPTIONAL(0) int expected_permissions);

    /**
     * Checks if the current resolution has a value. So basically, it has a value if it was provided by the user as an argument
     * to the CLI. It will return true until all values in the resolution where consumed using the ccli_get_* functions.
     **/
    CCLI_API bool ccli_is_provided(ccli_resolution *resolution);

    /**
     * Checks if the current resolution has a commented value. A commented value is a flag that starts with a /. For example:
     * --/help => help is commented out
     * --help  => help is not commented out
     *
     * It works with multiple values, if we have the following:
     * --help --/help
     *
     * When consuming the first value, ccli_is_commented_out will return false and then true. A sample snippet of code to test
     * it is:
     *
     * ```c
     * ccli_resolution help = ccli_resolve(&cli, "help");
     * while (ccli_is_provided(&help)) {
     *    bool is_comment = cli_is_commented_out(&help);
     *    bool bool_value = cli_get_boolean(&help);
     *    printf("Commented: %d, Value: %d\n", is_comment, bool_value);
     * }
     * ```
     **/
    CCLI_API bool ccli_is_commented_out(ccli_resolution *resolution);

#ifdef __cplusplus
}
#endif

#endif // CCLI_H

#ifdef CCLI_H_IMPLEMENTATION
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define __CCLI_STR_IMPL(x) #x
#define __CCLI_STR(x) __CCLI_STR_IMPL(x)

#define __CCLI_NUM_ARGS_OVERFLOW ("The cli instance can not hold more than " __CCLI_STR(CCLI_MAX_NUM_ARGS) " arguments. Define CCLI_MAX_NUM_ARGS to the desired value before importing ccli.h")

static int sstrcmp(const char *a, const char *b) {
    if (a == NULL && b == NULL) {
	return 100;
    }
    if (a == NULL && b != NULL) {
	return -1;
    }
    if (a != NULL && b == NULL) {
	return 1;
    }
    return strcmp(a, b);
}

static int sstrncmp(const char *a, const char *b, int len) {
    if (a == NULL && b == NULL) {
	return 100;
    }
    if (a == NULL && b != NULL) {
	return -1;
    }
    if (a != NULL && b == NULL) {
	return 1;
    }
    return strncmp(a, b, len);
}

static bool sstrflag(const char *a) {
    if (a == NULL) {
	return false;
    }
    
    bool is_short_flag = strlen(a) > 1 && a[0] == '-' && !isdigit(a[1]);
    bool is_long_flag = strlen(a) > 2 && a[0] == '-' && a[1] == '-' && !isdigit(a[2]);

    return is_short_flag || is_long_flag;
}

static ccli_arg *get_arg(ccli *cli, const char *arg) {
    if (arg[0] == '-') {
	arg += 1;
    }

    if (arg[0] == '-') {
	arg += 1;
    }
    if (arg[0] == '/') {
	arg += 1;
    }
    if (arg[0] == '!') {
	arg += 1;
    }

    for (int i = 0; i < cli->num_args; i++) {
	ccli_arg *reg_arg = &cli->args[i];
	if (sstrcmp(reg_arg->long_name, arg) == 0 || sstrcmp(reg_arg->short_name, arg) == 0) {
	    return reg_arg;
	}
    }

    return NULL;
}

static bool flag_takes_value(ccli *cli, const char *arg) {
    ccli_arg *reg_arg = get_arg(cli, arg);
    if (reg_arg) {
	return reg_arg->takes_value;
    }

    return false;
}

void ccli_define(ccli *cli, ccli_arg arg) {
    assert(cli != NULL && "The cli instance can't be null. You can initialised it in the stack with: ccli cli = {0};");
    assert((arg.long_name || arg.short_name) && "The argument must provide either a long_name or short_name, but both are NULL");
    assert(cli->num_args < CCLI_MAX_NUM_ARGS && __CCLI_NUM_ARGS_OVERFLOW);
  
#ifndef NDEBUG
    // In debug builds we check that the arg is define just once.
    for (int i = 0; i < cli->num_args; i++) {
	const ccli_arg *ex = &cli->args[i];
	if (sstrcmp(ex->long_name, arg.long_name) == 0) {
	    fprintf(stderr, "ccli: Argument '%s' (long) defined more than once.\n", ex->long_name);
	    fprintf(stderr, "ccli: It was registered before at %s:%i.\n", ex->__file, ex->__line);
	    abort();
	}

	if (sstrcmp(ex->short_name, arg.short_name) == 0) {
	    fprintf(stderr, "ccli: Argument '%s' (short) defined more than once.\n", ex->short_name);
	    fprintf(stderr, "ccli: It was registered before at %s:%i.\n", ex->__file, ex->__line);
	    abort();
	}

	if (sstrcmp(ex->long_name, arg.short_name) == 0) {
	    fprintf(stderr, "ccli: Argument '%s' (short) defined as long too.\n", arg.short_name);
	    fprintf(stderr, "ccli: It was registered before at %s:%i.\n", ex->__file, ex->__line);
	    abort();
	}

	if (sstrcmp(ex->short_name, arg.long_name) == 0) {
	    fprintf(stderr, "ccli: Argument '%s' (long) defined as short too.\n", arg.long_name);
	    fprintf(stderr, "ccli: It was registered before at %s:%i.\n", ex->__file, ex->__line);
	    abort();
	}
    }
#endif

    cli->args[cli->num_args++] = arg;
}

void ccli_parse(ccli *cli, int argc, char **argv) {
    assert(cli != NULL && "The cli instance can't be null. You can initialised it in the stack with: ccli cli = {0};");
    assert(argc >= 0 && "argc can't be negative. In a C environment, argc must be equal or greater than 0. You can retrieve argc from the main arguments (int main(int _argc_, char **argv).");
    assert(argv != NULL && "argv can't be null. You can retrieve argv from the main arguments (int main(int argc, char **_argv_).");

    if (argc > 64) {
	fprintf(stderr, "ccli: There are more than the maximum number of supported parameters. Maximum: 64, provided: %d\n", argc);
	abort();
    }
    
    cli->argc = argc;
    cli->argv = argv;

    // check for invalid arguments (basically, arguments like --x= or -x=) which are not supported and
    // for arguments that were not registered beforehand
    for (int i = 1; i < argc; i++) {
	char *arg = argv[i];
	char *eqptr = strchr(arg, '=');

	if (sstrflag(arg)) {
	    if (eqptr != NULL) {
		int arg_name_len = eqptr - arg;
	    
		fprintf(stderr, "%s: Unsupported argument %s\n", ccli_whoami(cli), arg);
		fprintf(stderr,"The supported syntax is %.*s %s", arg_name_len, arg, eqptr + 1);
		abort();
	    } else {
		ccli_arg *reg_arg = get_arg(cli, arg);
		if (reg_arg == NULL) {
		    fprintf(stderr, "%s: Unsupported argument %s\n", ccli_whoami(cli), arg);
		    ccli_help(stderr, cli);
		    abort();
		} else if (reg_arg->takes_value && (i + 1 >= argc || sstrflag(argv[i + 1]))) {
		    fprintf(stderr, "%s: Expected value for '%s' but none provided.\n", ccli_whoami(cli), argv[i]);
		    abort();
		}
	    }
	}
    }
}

ccli_resolution ccli_resolve(ccli *cli, const char *arg) {
#ifndef NDEBUG
    // In debug mode, check that arg is defined properly.
    for (int i = 0; i < cli->num_args; i++) {
	ccli_arg *reg_arg = &cli->args[i];
	if (sstrcmp(reg_arg->long_name, arg) == 0) {
	    goto found;
	}

	if (sstrcmp(reg_arg->short_name, arg) == 0) {
	    goto found;
	}
    }
  
    fprintf(stderr, "ccli: Argument '%s' was not registered so it can't be resolved.\n", arg);
    fprintf(stderr, "ccli: Maybe you forgot it or mispelled?\n");
    fprintf(stderr, "ccli: To define an argument take a look at the ccli_define function\n");
    fprintf(stderr, "ccli: Example: ccli_define(&cli, CCLI_ARG(.long_name = \"%s\"))\n", arg);
    fprintf(stderr, "ccli: Known registered arguments:\n");
    for (int i = 0; i < cli->num_args; i++) {
	ccli_arg *reg_arg = &cli->args[i];
	fprintf(stderr, "\t%s:%d", reg_arg->__file, reg_arg->__line);
	if (reg_arg->long_name) {
	    fprintf(stderr, " --%s", reg_arg->long_name);
	}
  
	if (reg_arg->short_name) {
	    fprintf(stderr, " -%s", reg_arg->short_name);
	}
	fprintf(stderr, "\n");
    }
    abort();
 found:
#endif
  
    ccli_resolution resolution = {0};
    resolution.cli = cli;
    for (int i = 0; i < cli->num_args; i++) {
	ccli_arg *reg_arg = &cli->args[i];	
	if (sstrcmp(reg_arg->long_name, arg) == 0) {
	    resolution.arg = reg_arg;
	    break;
	}

	if (sstrcmp(reg_arg->short_name, arg) == 0) {
	    resolution.arg = reg_arg;
	    break;
	}
    }

    int i = 1;
    while (i < cli->argc) {
	char *argn = cli->argv[i];
	bool commented = false;

	if (sstrncmp(argn, "--", 2) == 0) { // long argument
	    argn += 2;
	    commented = argn[0] == '/';
	    if (commented) {
		argn += 1;
	    }

	    argn += argn[0] == '!' ? 1 : 0;
	} else if (sstrncmp(argn, "-", 1) == 0) { // short argument
	    argn += 1;
	    commented = argn[0] == '/';
	    if (commented) {
		argn += 1;
	    }

	    argn += argn[0] == '!' ? 1 : 0;
	} else {
	    i += 1;
	    continue;
	}

	if (sstrcmp(argn, resolution.arg->long_name) == 0 || sstrcmp(argn, resolution.arg->short_name) == 0) {
	    uint64_t index = resolution.arg->takes_value ? (1ULL << i) : (1ULL << (i - 1));
	    resolution.argv_indexes |= index;
	    if (commented) {
		resolution.argv_comments |= index;
	    }
	}

	i += flag_takes_value(cli, argn) ? 2 : 1;
    }
    return resolution;
}

ccli_resolution ccli_resolve_positional(ccli *cli) {
    ccli_resolution resolution = {0};
    resolution.cli = cli;

    int i = 1;
    while (i < cli->argc) {
	char *argn = cli->argv[i];
	bool is_flag = sstrflag(argn);
	
	if (is_flag) {
	    i += 1;
	    if (flag_takes_value(cli, argn)) {
		i += 1;
	    }
	    continue;
	}
	
	resolution.argv_indexes |= 1ULL << (i - 1);
	i += 1;
    }
    return resolution;
}

const char *ccli_whoami(ccli *ccli) {
    return ccli->argv[0];
}

void ccli_help(FILE *file, ccli *ccli) {
    fprintf(file, "%s\nOptions:\n", ccli_whoami(ccli));
    for (int i = 0; i < ccli->num_args; i++) {
	ccli_arg *arg = &ccli->args[i];
	fprintf(file, "\t");
	if (arg->long_name) {
	    fprintf(file, "--%s", arg->long_name);
	}

	if (arg->short_name) {
	    if (arg->long_name) {
		fprintf(file, " ");
	    }
	    fprintf(file, "-%s", arg->short_name);
	}
	if (arg->help) {
	    fprintf(file, "\t%s", arg->help);
	}
	fprintf(file, "\n");
    }
}


bool ccli_is_provided(ccli_resolution *resolution) {
    return resolution->argv_indexes > 0;
}

bool ccli_is_commented_out(ccli_resolution *resolution) {
    if (!ccli_is_provided(resolution)) {
	return 0;
    }

    int index = __builtin_ctzll(resolution->argv_indexes);
    return resolution->argv_comments & (1ULL << index);
}

int ccli_get_int(ccli_resolution *resolution) {
    if (!ccli_is_provided(resolution)) {
	return 0;
    }

    int index = __builtin_ctzll(resolution->argv_indexes);
    const char *v = resolution->cli->argv[index + 1];

    resolution->argv_indexes &= resolution->argv_indexes - 1;
    resolution->argv_comments &= ~(1ULL << index);

    errno = 0;
    char *p;
    long vl = strtol(v, &p, 10);

    if (p == v || *p != '\0') {
	fprintf(stderr, "%s: Invalid number '%s'\n",
		ccli_whoami(resolution->cli), v);
	abort();
    }

    if (errno == ERANGE) {
	fprintf(stderr, "%s: Number outside long range '%s'\n",
		ccli_whoami(resolution->cli), v);
	abort();
    }

    if (vl < INT32_MIN || vl > INT32_MAX) {
	fprintf(stderr, "%s: Number outside int32 range '%s'\n",
		ccli_whoami(resolution->cli), v);
	abort();
    }

    return (int) vl;
}

bool ccli_get_boolean(ccli_resolution *resolution) {
    if (!ccli_is_provided(resolution)) {
	return 0;
    }

    int index = __builtin_ctzll(resolution->argv_indexes);
    const char *v = resolution->cli->argv[index + 1];

    bool flag_name = false;
    bool value = true;

    if (strncmp(v, "--", 2) == 0) {
	flag_name = true;
	v += 2;
    }

    if (strncmp(v, "-", 1) == 0) {
	flag_name = true;
	v += 1;
    }

    if (flag_name && strncmp(v, "/", 1) == 0) { // ignore comments, already in argv_comments
	v += 1;
    }

    if (flag_name && strncmp(v, "!", 1) == 0) {
	value = false;
	v += 1;
    }

    if (!flag_name) {
	value = strcmp(v, "true") == 0;
    }
    
    resolution->argv_indexes &= resolution->argv_indexes - 1;
    resolution->argv_comments &= ~(1ULL << index);
  
    return value;
}

const char *ccli_get_string(ccli_resolution *resolution) {
    if (!ccli_is_provided(resolution)) {
	return 0;
    }

    int index = __builtin_ctzll(resolution->argv_indexes);
    const char *value = resolution->cli->argv[index + 1];

    resolution->argv_indexes &= resolution->argv_indexes - 1;
    resolution->argv_comments &= ~(1ULL << index);
  
    return value;
}

const char *ccli_get_path(ccli_resolution *resolution, CCLI_BITFLAG_OF(ccli_path_flags) flags, CCLI_OPTIONAL(0) int expected_permissions) {
    if (!ccli_is_provided(resolution)) {
	return NULL;
    }

    int index = __builtin_ctzll(resolution->argv_indexes);
    const char *path = resolution->cli->argv[index + 1];

    resolution->argv_indexes &= resolution->argv_indexes - 1;
    resolution->argv_comments &= ~(1ULL << index);
    
    struct stat st;
    int _stat = stat(path, &st);

    if ((flags & CCLI_PATH_EXISTS) != 0 && _stat != 0) {
	return NULL;
    }

    if (flags & CCLI_PATH_FILE && _stat == 0 && !S_ISREG(st.st_mode)) {
	return NULL;
    }

    if (flags & CCLI_PATH_DIRECTORY && _stat == 0 && !S_ISDIR(st.st_mode)) {
	return NULL;
    }

    if (flags & CCLI_PATH_WITH_PERMISSIONS && _stat == 0) {
	int perms = st.st_mode & 0777;
	if ((perms & expected_permissions) != expected_permissions) {
	    return NULL;
	}
    }
  
    return path;
}


#endif // CCLI_H_IMPLEMENTATION
