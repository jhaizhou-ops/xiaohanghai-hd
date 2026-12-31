#pragma once
#ifdef __cplusplus
extern "C" {
#endif
extern char **_environ;
char ***w_argv(void);
#ifdef __cplusplus
}
#endif
#define environ _environ
#define _NSGetEnviron() (&_environ)
#define _NSGetArgv() w_argv()
