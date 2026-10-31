#include "types.h"
#include "stat.h"
#include "user.h"
#include "pstat.h"

int
main(void)
{
  int tix[3] = {30, 20, 10};
  int pid[3];
  int i, s, j;
  struct pstat st;

  for(i = 0; i < 3; i++){
    pid[i] = fork();
    if(pid[i] == 0){
      settickets(tix[i]);
      for(;;)
        ;
    }
  }

  for(s = 1; s <= 10; s++){
    sleep(100);
    getpinfo(&st);
    printf(1, "%d", s);
    for(i = 0; i < 3; i++)
      for(j = 0; j < NPROC; j++)
        if(st.inuse[j] && st.pid[j] == pid[i])
          printf(1, " %d", st.ticks[j]);
    printf(1, "\n");
  }

  for(i = 0; i < 3; i++)
    kill(pid[i]);
  for(i = 0; i < 3; i++)
    wait();
  exit();
}