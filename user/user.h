// system calls
int fork(void);
void exit(int) __attribute__((noreturn));
int wait(int *);
int kill(int);
int exec(const char *, char **);
int getpid(void);
char *sbrk(int);
int sleep(int);
int uptime(void);
int write(int, const void *, int);

// printf.c
void printf(const char *, ...);
void fprintf(int, const char *, ...);

// umalloc.c
void *malloc(uint);
void free(void *);
