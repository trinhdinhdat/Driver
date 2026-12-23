#define _GNU_SOURCE
#include "tests.h"
#include <pthread.h>
#include <time.h>
#include <poll.h>
#include <signal.h>
#include <string.h>

static int f;
static char b[8192];
static void sig(int n){(void)n;}
static void *io(void *arg){
    int wr=(arg!=NULL);
    char c='X';
    ssize_t n=wr?write(f,&c,1):read(f,&c,1);
    CHECK(n==1 && c=='X');
    return NULL;
}
static double now(void){
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}
static void block(int wr){
    pthread_t p;
    CHECK(!pthread_create(&p,NULL,io,wr?b:NULL));
    usleep(100000);
    CHECK(pthread_tryjoin_np(p,NULL)==EBUSY);
    double start=now();
    if(wr) CHECK(read(f,b,1)==1);
    else CHECK(write(f,"X",1)==1);
    CHECK(!pthread_join(p,NULL));
    printf("T%d wake %.3f s\n",wr?4:3,now()-start);
    if (now() - start >= 1.0) {
        fprintf(stderr, "T%d FAIL wake timeout (limit 1 s)\n", wr ? 4 : 3);
        exit(1);
    }
}
static void ready(int mask){
    struct pollfd p={f,POLLIN|POLLOUT,0};
    CHECK(poll(&p,1,0)==1 && p.revents==mask);
}
int run_functional_tests(void){
   
    const char *path="/dev/sbpipe0";
    f=open(path,O_RDWR);
    int g=open("/dev/sbpipe1",O_RDONLY|O_NONBLOCK);
    CHECK(f>=0 && g>=0);
    CHECK(lseek(f,0,SEEK_SET)==-1 && errno==ESPIPE);
    CHECK(write(f,"abc",3)==3 && read(g,b,1)==0);
    CHECK(read(f,b,2)==2 && !memcmp(b,"ab",2));
    CHECK(read(f,b,4)==1 && b[0]=='c');
    puts("T1 PASS isolation FIFO ESPIPE EOF");
    close(g);
    CHECK(write(f,b,4100)==4096 && read(f,b,4096)==4096);
    puts("T2 PASS partial 4096");
    block(0); puts("T3 PASS");
    memset(b,'A',4096);
    CHECK(write(f,b,4096)==4096);
    block(1);
    CHECK(read(f,b,4096)==4096 && b[4095]=='X');
    puts("T4 PASS");
    CHECK(!fcntl(f,F_SETFL,O_NONBLOCK));
    ready(POLLOUT);
    CHECK(read(f,b,1)<0 && errno==EAGAIN);
    CHECK(write(f,b,4095)==4095);
    ready(POLLIN|POLLOUT);
    CHECK(write(f,b,64)<0 && errno==EAGAIN);
    CHECK(write(f,b,65)==1);
    ready(POLLIN);
    CHECK(write(f,b,1)<0 && errno==EAGAIN);
    CHECK(read(f,b,4096)==4096);
    puts("T5 PASS EAGAIN atomic partial poll");
    CHECK(!fcntl(f,F_SETFL,0));
    struct sigaction sa={.sa_handler=sig};
    sigemptyset(&sa.sa_mask);
    sigaction(SIGALRM,&sa,NULL);
    alarm(1); CHECK(read(f,b,1)<0 && errno==EINTR);
    CHECK(write(f,b,4096)==4096);
    alarm(1); CHECK(write(f,b,1)<0 && errno==EINTR);
    CHECK(read(f,b,4096)==4096);
    puts("T6 PASS EINTR read/write");
    CHECK(write(f,"data",4)==4);
    CHECK(syscall(SYS_read,f,-1L,4)<0 && errno==EFAULT);
    CHECK(syscall(SYS_write,f,-1L,4)<0 && errno==EFAULT);
    CHECK(read(f,b,8)==4 && !memcmp(b,"data",4));
    puts("T7 PASS EFAULT preserved");
    for(int i=0;i<4096;i++) b[i]=i%127;
    CHECK(write(f,b,4096)==4096 && read(f,b+4096,4096)==4096);
    CHECK(!memcmp(b,b+4096,4096));
    puts("T8 PASS wrap");
    close(f);
    return 0;
}
