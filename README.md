# ccli.h
[![status-badge](https://ci.codeberg.org/api/badges/18619/status.svg)](https://ci.codeberg.org/repos/18619)
---

Single header library for command line argument parsing in C. This library was
extracted from the in-progress compiler for the leeward programming language.

**Features**
- No-alloc easy-to-use library.
- Supports named and positional arguments.
- Supports comments in arguments `--/help`
- Supports negating boolean flags `--!help`
- Supports multiple values in arguments `--val 42 --val 43`

## Quick Example

```c
#define CCLI_H_IMPLEMENTATION

#include <stdio.h>
#include "ccli.h"

int main(int argc, char **argv) {
   ccli cli = {0};
   ccli_define(&cli, CCLI_ARG(.long_name = "help", .short_name = "h", .takes_value = false));
   ccli_define(&cli, CCLI_ARG(.long_name = "add", .short_name = "a", .help = "Numbers to be added together"));
   ccli_parse(&cli, argc, argv);
   
   ccli_resolution help = ccli_resolve(&cli, "help");
   if (ccli_is_provided(&help) && !ccli_is_commented_out(&help)) {
      bool needs_help = ccli_get_boolean(&help);
	  if (needs_help) {
	     ccli_help(stderr, &cli);
		 return 1;
	  }
   }
   
   int sum = 0;
   ccli_resolution nums = ccli_resolve(&cli, "add");
   while (ccli_is_provided(&nums)) {
      if (ccli_is_commented_out(&nums)) {
	     continue;
	  }
	  
	  sum += ccli_get_int(&nums);
   }
   
   printf("Sum is: %d\n", sum);
   return 0;
}
```

## Documentation

The library is pretty simple, so it's documented in-code with examples. 
