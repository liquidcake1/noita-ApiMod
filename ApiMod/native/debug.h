#include <stdio.h>

#define DEBUG_LEVEL_TRACE 1
#define DEBUG_LEVEL_DEBUG 2
#define DEBUG_LEVEL_INFO  3
#define DEBUG_LEVEL_WARN  4
#define DEBUG_LEVEL_ERROR 5
#define DEBUG_LEVEL_NEVER 6

#define DEBUG_FOR_ALL            DEBUG_LEVEL_WARN

// ApiMod calls
#define DEBUG_FOR_APIMOD         DEBUG_LEVEL_TRACE
// INFO = lua_newstate + unsafe suppression
#define DEBUG_FOR_HOOKS          DEBUG_LEVEL_TRACE
#define DEBUG_FOR_INIT           DEBUG_LEVEL_TRACE
// LIFECYCLE is GC and creation of ProxyFinaliser/RemoteProxy. DEBUG = objects; INFO = registry setup
#define DEBUG_FOR_LIFECYCLE      DEBUG_LEVEL_TRACE
// INFO = lua_newstate + unsafe suppression
#define DEBUG_FOR_PROXY          DEBUG_LEVEL_TRACE
// DEBUG = each object
#define DEBUG_FOR_TRANSFER       DEBUG_LEVEL_TRACE
#define DEBUG_FOR_UTIL           DEBUG_LEVEL_TRACE

#define DEBUG_OVERRIDE_APIMOD    DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_EXPORT    DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_HOOKS     DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_INIT      DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_LIFECYCLE DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_PROXY     DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_TRANSFER  DEBUG_LEVEL_NEVER
#define DEBUG_OVERRIDE_UTIL      DEBUG_LEVEL_NEVER

#define DBG(area, level, ...) \
do { \
	if ( \
		((DEBUG_OVERRIDE_ ## area) <= (DEBUG_LEVEL_ ## level)) || \
		( \
			(DEBUG_FOR_ALL <= (DEBUG_LEVEL_ ## level)) && \
			((DEBUG_FOR_ ## area) <= (DEBUG_LEVEL_ ## level)) \
		) \
	) { \
		fprintf(stderr, __VA_ARGS__); \
	} \
} while(0)
