#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdbool.h>

static const char *_program = NULL;
static bool          _debug = false;

void cw_log_init(const char *program, bool debug)
{
    _program = program;
    _debug = debug;
}

/* Debug logging is off until the program enables it from its configuration. */
void cw_log_set_debug(bool on)
{
    _debug = on;
}

/* True when CW_LOG_D output is enabled. */
bool cw_debug_enabled(void)
{
    return _debug;
}

int cw_log_emerg(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stderr, "%s: ", _program);
    vfprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    va_end(arg);
    return EXIT_FAILURE;
}

int cw_log_alert(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stderr, "%s: ", _program);
    vfprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    va_end(arg);
    return EXIT_FAILURE;
}

int cw_log_crit(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stderr, "%s: ", _program);
    vfprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    va_end(arg);
    return EXIT_FAILURE;
}

int cw_log_error(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stderr, "%s: ", _program);
    vfprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    va_end(arg);
    return EXIT_FAILURE;
}

int cw_log_warning(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stderr, "%s: ", _program);
    vfprintf(stderr, fmt, arg);
    fprintf(stderr, "\n");
    va_end(arg);
    return EXIT_FAILURE;
}

int cw_log_notice(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stdout, "%s: ", _program);
    vfprintf(stdout, fmt, arg);
    fprintf(stdout, "\n");
    va_end(arg);
    fflush(stdout);
    return EXIT_SUCCESS;
}

int cw_log_info(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    fprintf(stdout, "%s: ", _program);
    vfprintf(stdout, fmt, arg);
    fprintf(stdout, "\n");
    va_end(arg);
    fflush(stdout);
    return EXIT_SUCCESS;
}

/* Debug logging is gated on the debug option (see cw_log_set_debug). */
int cw_log_debug(const char *fmt, ...)
{
    if (!_debug)
        return EXIT_SUCCESS;
    va_list arg;
    va_start(arg, fmt);
    fprintf(stdout, "%s: ", _program);
    vfprintf(stdout, fmt, arg);
    fprintf(stdout, "\n");
    va_end(arg);
    fflush(stdout);
    return EXIT_SUCCESS;
}

int cw_log_prompt(const char *fmt, ...)
{
    va_list arg;
    va_start(arg, fmt);
    vfprintf(stderr, fmt, arg);
    va_end(arg);
    return EXIT_SUCCESS;
}
