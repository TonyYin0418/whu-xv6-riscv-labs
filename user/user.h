// system calls
int fork(void);
void exit(int) __attribute__((noreturn));
int wait(int *);
int read(int, void *, int);
int kill(int);
int exec(const char *, char **);
int chdir(const char *);
int getpid(void);
char *sbrk(int);
int sleep(int);
int uptime(void);
int write(int, const void *, int);

// ulib.c
char *strcpy(char *, const char *);
int strcmp(const char *, const char *);
uint strlen(const char *);
void *memset(void *, int, uint);
char *strchr(const char *, char);
char *gets(char *, int);
int atoi(const char *);
void *memmove(void *, const void *, int);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);

// printf.c
void printf(const char *, ...);
void fprintf(int, const char *, ...);

// umalloc.c
void *malloc(uint);
void free(void *);
