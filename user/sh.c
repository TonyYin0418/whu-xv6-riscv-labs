#include "kernel/types.h"
#include "user/user.h"

#define MAXARGS 10

struct execcmd {
  char *argv[MAXARGS];
};

static const char whitespace[] = " \t\r\n\v";
static const char symbols[] = "<|>&;()";

static void
runcmd(struct execcmd *cmd)
{
  exec(cmd->argv[0], cmd->argv);
  fprintf(2, "exec %s failed\n", cmd->argv[0]);
  exit(1);
}

static int
getcmd(char *buf, int nbuf)
{
  write(2, "$ ", 2);
  gets(buf, nbuf);
  if(buf[0] == 0) // EOF
    return -1;
  return 0;
}

static int
parsecmd(char *s, struct execcmd *cmd)
{
  int argc = 0;

  while(*s){
    while(*s && strchr(whitespace, *s))
      s++;
    if(*s == 0)
      break;
    if(argc == MAXARGS - 1){
      fprintf(2, "too many args\n");
      return -1;
    }

    cmd->argv[argc++] = s;
    while(*s && !strchr(whitespace, *s)){
      if(strchr(symbols, *s)){
        fprintf(2, "syntax\n");
        return -1;
      }
      s++;
    }
    if(*s)
      *s++ = 0;
  }
  cmd->argv[argc] = 0;
  return argc;
}

int
main(void)
{
  static char buf[100];
  struct execcmd cmd;

  while(getcmd(buf, sizeof(buf)) >= 0){
    int argc = parsecmd(buf, &cmd);
    if(argc <= 0)
      continue;

    // 在 shell 自身修改 cwd，随后 fork 出来的进程才能继承它。
    if(strcmp(cmd.argv[0], "cd") == 0){
      if(argc != 2)
        fprintf(2, "usage: cd directory\n");
      else if(chdir(cmd.argv[1]) < 0)
        fprintf(2, "cannot cd %s\n", cmd.argv[1]);
      continue;
    }

    int pid = fork();
    if(pid == 0)
      runcmd(&cmd);
    if(pid < 0){
      fprintf(2, "fork failed\n");
      continue;
    }
    wait(0);
  }
  exit(0);
}
