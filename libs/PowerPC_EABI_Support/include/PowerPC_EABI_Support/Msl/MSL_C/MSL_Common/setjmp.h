#ifndef MSL_SETJMP_H_
#define MSL_SETJMP_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned long jmp_buf[70];

int __setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val);

#define setjmp(env) __setjmp(env)

#ifdef __cplusplus
}
#endif

#endif
