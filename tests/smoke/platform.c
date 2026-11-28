#include <stdio.h>
#include <sys/utsname.h>

int main(void) {
  struct utsname info;
  if (uname(&info) == -1) {
    perror("uname");
    return 1;
  }

  printf("OS: %s\nRelease: %s\nArchitecture: %s\n",
         info.sysname, info.release, info.machine);
  return 0;
}
