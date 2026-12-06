/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_ASSERT_FAIL_H
#define INCLUDE_MAIN_ASSERT_FAIL_H

/* Assertion failure report: the original body only tail-calls assertExit. */
void assertFailed(const char *message, const char *file, int line);
/* Assertion failure with a formatted message, a formatted warning, and a formatted report under a condition. */
void assertFailedWithFormat(const char *condition, const char *file, int line, const char *format, ...);
void debugLogSourcePosition(const char *file, int line, const char *format, ...);
void assertWarnFormatted(const char *condition, const char *file, int line, const char *format, ...);
/* Binds the IOP sub module's RPC server, retrying until it answers. */
int func_00193600(void);

#endif /* INCLUDE_MAIN_ASSERT_FAIL_H */
