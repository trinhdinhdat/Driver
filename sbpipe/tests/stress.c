#define _GNU_SOURCE
#include "tests.h"
#include <pthread.h>
#include <time.h>
#include <stdatomic.h>

static int f, wf;
static double now(void){
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}
static atomic_int stop;
static unsigned long sent[4],received[4];
static atomic_uchar seen[4][1<<26];
static void *writer(void *arg){
    unsigned long id=(unsigned long)arg;
    while(!atomic_load(&stop)){
        CHECK(sent[id] < (1UL << 26));
        unsigned long a[8];
        for(int j=0;j<8;j++) a[j]=(id<<56)|(sent[id]<<8)|j;
        ssize_t n=write(wf,a,64);
        if(n<0 && errno==EAGAIN) continue;
        CHECK(n==64);
        sent[id]++;
    }
    return NULL;
}
static void *reader(void *arg){
    unsigned long k=(unsigned long)arg;
    for(;;){
        unsigned long a[8];
        ssize_t n=read(f,a,64);
        if(n<0 && errno==EAGAIN) continue;
        if(!n) break;
        CHECK(n==64);
        unsigned long id=a[0]>>56,i=(a[0]>>8)&0xffffffffffffUL;
        CHECK(id<4 && i<(1<<26));
        for(int j=0;j<8;j++) CHECK(a[j]==((id<<56)|(i<<8)|j));
        CHECK(!atomic_exchange(&seen[id][i],1));
        received[k]++;
    }
    return NULL;
}

int run_stress_test(void)
{
    f = open(DEVICE, O_RDONLY | O_NONBLOCK);
    wf = open(DEVICE, O_WRONLY | O_NONBLOCK);
    CHECK(f >= 0 && wf >= 0);
    puts("4 writers, 4 readers, 64-byte records, 61 seconds");
    pthread_t w[4],r[4];
    double t=now();
    for(unsigned long i=0;i<4;i++){
        CHECK(!pthread_create(w+i,NULL,writer,(void*)i));
        CHECK(!pthread_create(r+i,NULL,reader,(void*)i));
    }
    sleep(61);
    atomic_store(&stop,1);
    for(int i=0;i<4;i++) pthread_join(w[i],NULL);
    close(wf);
    unsigned long a=0,d=0;
    for(int i=0;i<4;i++){
        pthread_join(r[i],NULL);
        printf("thread %d sent=%lu read=%lu\n",i,sent[i],received[i]);
        CHECK(sent[i] && received[i]);
        a+=sent[i]; d+=received[i];
        for(unsigned long j=0;j<sent[i];j++) CHECK(atomic_load(&seen[i][j]));
    }
    CHECK(a==d && now()-t>=60);
    printf("T10 PASS %.2fs records=%lu bytes=%lu\n",now()-t,a,a*64);
    close(f);
    return 0;
}
