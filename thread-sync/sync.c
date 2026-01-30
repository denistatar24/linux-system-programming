#include<stdlib.h>
#include<pthread.h>
#include<semaphore.h>
#include "a2_helper.h"
#include<fcntl.h>
#include<stdio.h>
#include<unistd.h>
#include<sys/wait.h>

int nr_thread=0;
int thr15_waiting=0;
int t15_ended=0;

typedef struct
{
    int process_id;
    int thread_id;
    sem_t *sem3_start;
    sem_t *sem5_end;
    sem_t *p4t3_end;
    sem_t *p2t2_end;
}TH_STRUCT;
typedef struct
{
    int process_id;
    int thread_id;
    pthread_mutex_t *lock;
    sem_t *barrier;
    sem_t *no_threads;
    sem_t *wait_t15;
}TH_STRUCT_p3;
void *threadFn(void *param)
{
    TH_STRUCT *s=(TH_STRUCT*)param;
    if(3==s->thread_id)
    {
        info(BEGIN, s->process_id, s->thread_id);
        sem_post(s->sem3_start);
        sem_wait(s->sem5_end);
        info(END, s->process_id, s->thread_id);
    }
    else
    {
        if(5==s->thread_id)
        {
            sem_wait(s->sem3_start);
            info(BEGIN, s->process_id, s->thread_id);
            info(END, s->process_id, s->thread_id);
            sem_post(s->sem5_end);
        }
        else
        {
            if(2==s->thread_id)
            {
                sem_wait(s->p4t3_end);
                info(BEGIN, s->process_id, s->thread_id);
                info(END, s->process_id, s->thread_id);
                sem_post(s->p2t2_end);
            }
            else
            {
                info(BEGIN, s->process_id, s->thread_id);
                info(END, s->process_id, s->thread_id);
            }
        }
    }
    return NULL;
}
void *threadFn_p4(void *param)
{
    TH_STRUCT *s=(TH_STRUCT*)param;
    if(3==s->thread_id)
    {
        info(BEGIN, s->process_id, s->thread_id);
        info(END, s->process_id, s->thread_id);
        sem_post(s->p4t3_end);
    }
    else
    {
        if(4==s->thread_id)
        {
            sem_wait(s->p2t2_end);
            info(BEGIN, s->process_id, s->thread_id);
            info(END, s->process_id, s->thread_id);
        }
        else
        {
            info(BEGIN, s->process_id, s->thread_id);
            info(END, s->process_id, s->thread_id);
        }
    }
    return NULL;
}
void *threadFn_p3(void *param)
{
    TH_STRUCT_p3 *s=(TH_STRUCT_p3*)param;

    sem_wait(s->no_threads);
 
    pthread_mutex_lock(s->lock);
    nr_thread++;
   
    if(15==s->thread_id)
    {
        thr15_waiting=1;
    }
    if(1==thr15_waiting && 4==nr_thread)
    {
        sem_post(s->barrier);
    }
    pthread_mutex_unlock(s->lock);

    info(BEGIN, s->process_id, s->thread_id);

    if(15==s->thread_id)
    {
        sem_wait(s->barrier);
        info(END, s->process_id, s->thread_id);

        pthread_mutex_lock(s->lock);
        thr15_waiting=0;
        t15_ended=1;
        nr_thread--;
        pthread_mutex_unlock(s->lock);
        for(int i=0; i<3; i++)
        {
            sem_post(s->wait_t15);
        }
    }
    else
    {
        pthread_mutex_lock(s->lock);
        if(1==thr15_waiting && 0==t15_ended)
        {
            pthread_mutex_unlock(s->lock);
            sem_wait(s->wait_t15);
        }
        else
        {
            pthread_mutex_unlock(s->lock);
        }

        
        pthread_mutex_lock(s->lock);
        info(END, s->process_id, s->thread_id);
        nr_thread--;
        pthread_mutex_unlock(s->lock);
    }
    sem_post(s->no_threads);
    return NULL;
}
int main()
{
    init();
    info(BEGIN, 1, 0);
    sem_t *p4t3;
    sem_t *p2t2;
    p4t3=sem_open("/a2_p4t3_semaphore", O_CREAT, 0644, 0);
    if(NULL==p4t3)
    {
        perror("Could not aquire the semaphore");
        return -1;
    }
    p2t2=sem_open("/a2_p2t2_semaphore", O_CREAT, 0644, 0);
    if(NULL==p2t2)
    {
        perror("Could not aquire the semaphore");
        return -1;
    }
    pid_t pid1;
    pid1=fork();
    sem_t sem3, sem5;
    if(-1==pid1)
    {
        perror("Could not create child process");
        return -1;
    }
    if(sem_init(&sem3, 0, 0)!=0)
    {
        perror("Could not init the semaphore");
        return -1;
    }
    if(sem_init(&sem5, 0, 0)!=0)
    {
        perror("Could not init the semaphore");
        return -1;
    }
    if(0==pid1)
    {
        //child(p2)
        info(BEGIN, 2, 0);
        TH_STRUCT params[6];
        pthread_t tid[6];
        for(int i=0; i<5; i++)
        {
            params[i].process_id=2;
            params[i].thread_id=i+1;
            params[i].sem3_start=&sem3;
            params[i].sem5_end=&sem5;
            params[i].p4t3_end=p4t3;
            params[i].p2t2_end=p2t2;
            pthread_create(&tid[i], NULL, threadFn, &params[i]);
        }
        for(int i=0; i<5; i++)
        {
            pthread_join(tid[i], NULL);
        }

        pid_t pid5;
        pid5=fork();
        if(-1==pid5)
        {
            perror("Could not create child process");
            return -1;
        }
        if(0==pid5)
        {
            //child(p5)
            info(BEGIN, 5, 0);
            info(END, 5, 0);
            exit(0);
        }
        else
        {
            //parent(p2)
            wait(NULL);
            info(END, 2, 0);
            exit(0);
        }
    }
    else
    {
        //parent(p1)
        pid_t pid3;
        pid3=fork();
        if(-1==pid3)
        {
            perror("Could not create child process");
            return -1;
        }
        if(0==pid3)
        {
            //child(p3)
            info(BEGIN, 3, 0);
            pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
            sem_t no_threads;
            sem_t barrier;
            sem_t wait15;
            if(sem_init(&no_threads, 0, 4)!=0)
            {
                perror("Could not init the semaphore");
                return -1;
            }
            if(sem_init(&barrier, 0, 0)!=0)
            {
                perror("Could not init the semaphore");
                return -1;
            }
            if(sem_init(&wait15, 0, 0)!=0)
            {
                perror("Could not init the semaphore");
                return -1;
            }
            TH_STRUCT_p3 params[39];
            pthread_t tid[39];
            for(int i=0; i<39; i++)
            {
                params[i].process_id=3;
                params[i].thread_id=i+1;
                params[i].lock=&lock;
                params[i].wait_t15=&wait15;
                params[i].no_threads=&no_threads;
                params[i].barrier=&barrier;
                pthread_create(&tid[i], NULL, threadFn_p3, &params[i]);
            }
            for(int i=0; i<39; i++)
            {
                pthread_join(tid[i], NULL);
            }
            sem_destroy(&no_threads);
            sem_destroy(&barrier);
            sem_destroy(&wait15);
            pid_t pid4, pid7, pid8;
            pid4=fork();
            if(-1==pid4)
            {
                perror("Could not create child process");
                return -1;
            }
            if(0==pid4)
            {
                //child(p4)
                TH_STRUCT params[7];
                pthread_t tid[8];
                for(int i=0; i<6; i++)
                {
                    params[i].process_id=4;
                    params[i].thread_id=i+1;
                    params[i].p4t3_end=p4t3;
                    params[i].p2t2_end=p2t2;
                    pthread_create(&tid[i], NULL, threadFn_p4, &params[i]);
                }
                for(int i=0; i<6; i++)
                {
                    pthread_join(tid[i], NULL);
                }
                info(BEGIN, 4, 0);
                pid_t pid6;
                pid6=fork();
                if(-1==pid6)
                {
                    perror("Could not create child process");
                    return -1;
                }
                if(0==pid6)
                {
                    //child(p6)
                    info(BEGIN, 6, 0);
                    info(END, 6, 0);
                    exit(0);
                }
                else
                {
                    //parent(p4)
                    wait(NULL);
                    info(END, 4, 0);
                    exit(0);
                }
            }
            else
            {
                //parent(p3)
                pid7=fork();
                if(-1==pid7)
                {
                    perror("Could not create child process");
                    return -1;
                }
                if(0==pid7)
                {
                    //child(p7)
                    info(BEGIN, 7, 0);
                    info(END, 7, 0);
                    exit(0);
                }
                else
                {
                    //parent(p3)
                    pid8=fork();
                    if(-1==pid8)
                    {
                        perror("Could not create child process");
                        return -1;
                    }
                    if(0==pid8)
                    {
                        //child(p8)
                        info(BEGIN, 8, 0);
                        info(END, 8, 0);
                        exit(0);
                    }
                    else
                    {
                        //parent(p3)
                        wait(NULL);
                        wait(NULL);
                        wait(NULL);
                        info(END, 3, 0);
                        exit(0);
                    }
                }
            }
        }
        else
        {
            //parent(p1)
            pid_t pid9;
            pid9=fork();
            if(-1==pid9)
            {
                perror("Could not create child process");
                return -1;
            }
            if(0==pid9)
            {
                //child(p9)
                info(BEGIN, 9, 0);
                info(END, 9, 0);
                exit(0);
            }
            else
            {
                wait(NULL);
                wait(NULL);
                wait(NULL);
                info(END, 1, 0);
            }
        }
    }
    sem_destroy(&sem3);
    sem_destroy(&sem5);
    sem_close(p4t3);
    sem_close(p2t2);
    sem_unlink("/a2_p4t3_semaphore");
    sem_unlink("/a2_p2t2_semaphore");
    return 0;
}