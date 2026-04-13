/*
 * Copyright (c) 2017 Simon Goldschmidt
 * All rights reserved. 
 * 
 * Redistribution and use in source and binary forms, with or without modification, 
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission. 
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED 
 * WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF 
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT 
 * SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, 
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT 
 * OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS 
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN 
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING 
 * IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY 
 * OF SUCH DAMAGE.
 *
 * This file is part of the lwIP TCP/IP stack.
 * 
 * Author: Simon Goldschmidt
 *
 */

#include "eth.h"

#include "../../board/panpu_diag.h"

#include <lwip/opt.h>
#include <lwip/arch.h>

#include "lwip/tcpip.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/sio.h"

#if !NO_SYS
#include "sys_arch.h"
#endif
#include <lwip/stats.h>
#include <lwip/debug.h>
#include <lwip/sys.h>
#include "lwip/dhcp.h"
#include <string.h>

int errno;

#ifndef PANPU_LWIP_USE_STATIC_SYS_ARCH
#define PANPU_LWIP_USE_STATIC_SYS_ARCH 0
#endif

#ifndef PANPU_LWIP_VERBOSE_STAGE_CODES
#define PANPU_LWIP_VERBOSE_STAGE_CODES 0U
#endif

static void sys_arch_stage(const char *tag) {
#if (PANPU_LWIP_VERBOSE_STAGE_CODES != 0U)
  const char *p = tag;

  while (*p != '\0') {
    panpu_diag_putc(*p);
    p++;
  }
#if (PANPU_ENABLE_LOG_PRINT != 0U)
  printf("%s\n", tag);
#endif
#else
  (void)tag;
#endif
}

#if PANPU_LWIP_USE_STATIC_SYS_ARCH && ( configSUPPORT_STATIC_ALLOCATION != 1 )
#error PANPU_LWIP_USE_STATIC_SYS_ARCH requires configSUPPORT_STATIC_ALLOCATION == 1
#endif

#define SYS_THREAD_MAX 4

#if PANPU_LWIP_USE_STATIC_SYS_ARCH
#define SYS_STATIC_SYNC_MAX          8U
#define SYS_STATIC_MBOX_MAX          4U
#define SYS_STATIC_MBOX_SIZE_MAX     16U
#define SYS_STATIC_THREAD_STACK_WORDS 4096U

static StaticSemaphore_t s_static_sync_pool[SYS_STATIC_SYNC_MAX];
static SemaphoreHandle_t s_static_sync_handle[SYS_STATIC_SYNC_MAX];
static u8_t s_static_sync_in_use[SYS_STATIC_SYNC_MAX];

static StaticQueue_t s_static_mbox_pool[SYS_STATIC_MBOX_MAX];
static QueueHandle_t s_static_mbox_handle[SYS_STATIC_MBOX_MAX];
static u8_t s_static_mbox_in_use[SYS_STATIC_MBOX_MAX];
static void *s_static_mbox_storage[SYS_STATIC_MBOX_MAX][SYS_STATIC_MBOX_SIZE_MAX];

static StaticTask_t s_static_thread_tcb[SYS_THREAD_MAX];
static StackType_t s_static_thread_stack[SYS_STATIC_THREAD_STACK_WORDS];
static u16_t s_static_thread_stack_words_used;

static int
sys_static_sync_alloc_slot(void)
{
  int i;

  for (i = 0; i < (int)SYS_STATIC_SYNC_MAX; i++) {
    if (s_static_sync_in_use[i] == 0U) {
      s_static_sync_in_use[i] = 1U;
      s_static_sync_handle[i] = NULL;
      return i;
    }
  }

  return -1;
}

static void
sys_static_sync_release_slot(SemaphoreHandle_t handle)
{
  int i;

  for (i = 0; i < (int)SYS_STATIC_SYNC_MAX; i++) {
    if ((s_static_sync_in_use[i] != 0U) && (s_static_sync_handle[i] == handle)) {
      s_static_sync_in_use[i] = 0U;
      s_static_sync_handle[i] = NULL;
      return;
    }
  }
}

static int
sys_static_mbox_alloc_slot(void)
{
  int i;

  for (i = 0; i < (int)SYS_STATIC_MBOX_MAX; i++) {
    if (s_static_mbox_in_use[i] == 0U) {
      s_static_mbox_in_use[i] = 1U;
      s_static_mbox_handle[i] = NULL;
      return i;
    }
  }

  return -1;
}

static void
sys_static_mbox_release_slot(QueueHandle_t handle)
{
  int i;

  for (i = 0; i < (int)SYS_STATIC_MBOX_MAX; i++) {
    if ((s_static_mbox_in_use[i] != 0U) && (s_static_mbox_handle[i] == handle)) {
      s_static_mbox_in_use[i] = 0U;
      s_static_mbox_handle[i] = NULL;
      return;
    }
  }
}
#endif


u32_t lwip_sys_now;

struct sys_timeouts {
  struct sys_timeo *next;
};

struct timeoutlist
{
	struct sys_timeouts timeouts;
	xTaskHandle pid;
};

static struct timeoutlist s_timeoutlist[SYS_THREAD_MAX];

static u16_t s_nextthread = 0;

u32_t
sys_jiffies(void)
{
  lwip_sys_now = xTaskGetTickCount();
  return lwip_sys_now;
}

u32_t
sys_now(void)
{
  lwip_sys_now = xTaskGetTickCount();
  return lwip_sys_now;
}

void
sys_init(void)
{
	int i;
	// Initialize the the per-thread sys_timeouts structures
	// make sure there are no valid pids in the list
	for(i = 0; i < SYS_THREAD_MAX; i++)
	{
		s_timeoutlist[i].pid = 0;
		s_timeoutlist[i].timeouts.next = NULL;
	}
	// keep track of how many threads have been created
	s_nextthread = 0;
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
	memset(s_static_sync_in_use, 0, sizeof(s_static_sync_in_use));
	memset(s_static_sync_handle, 0, sizeof(s_static_sync_handle));
	memset(s_static_mbox_in_use, 0, sizeof(s_static_mbox_in_use));
	memset(s_static_mbox_handle, 0, sizeof(s_static_mbox_handle));
	s_static_thread_stack_words_used = 0U;
#endif
}

struct sys_timeouts *sys_arch_timeouts(void)
{
	int i;
	xTaskHandle pid;
	struct timeoutlist *tl;
	pid = xTaskGetCurrentTaskHandle( );
	for(i = 0; i < s_nextthread; i++)
	{
		tl = &(s_timeoutlist[i]);
		if(tl->pid == pid)
		{
			return &(tl->timeouts);
		}
	}
	return NULL;
}

sys_prot_t sys_arch_protect(void)
{
	vPortEnterCritical();
	return 1;
}

void sys_arch_unprotect(sys_prot_t pval)
{
	( void ) pval;
	vPortExitCritical();
}

#if !NO_SYS

//test_sys_arch_waiting_fn the_waiting_fn;

//void
//test_sys_arch_wait_callback(test_sys_arch_waiting_fn waiting_fn)
//{
//  the_waiting_fn = waiting_fn;
//}

err_t
sys_sem_new(sys_sem_t *sem, u8_t count)
{
  sys_arch_stage("Z2");
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
  int slot = sys_static_sync_alloc_slot();

  if (slot < 0) {
    sys_arch_stage("XZ");
    printf("[sys_arch]:static sem pool exhausted!\n");
    return ERR_MEM;
  }

  /* 创建 sem */
  if(count <= 1)
  {
    *sem = xSemaphoreCreateBinaryStatic(&s_static_sync_pool[slot]);
    if((count == 1) && (*sem != SYS_SEM_NULL))
    {
      sys_sem_signal(sem);
    }
  }
  else
    *sem = xSemaphoreCreateCountingStatic(count, count, &s_static_sync_pool[slot]);
#else
  /* 创建 sem */
  if(count <= 1)
  {    
    *sem = xSemaphoreCreateBinary();
    if(count == 1)
    {
      sys_sem_signal(sem);
    }
  }
  else
    *sem = xSemaphoreCreateCounting(count,count);
#endif
  
#if SYS_STATS
	++lwip_stats.sys.sem.used;
 	if (lwip_stats.sys.sem.max < lwip_stats.sys.sem.used) {
		lwip_stats.sys.sem.max = lwip_stats.sys.sem.used;
	}
#endif /* SYS_STATS */
  
  if(*sem != SYS_SEM_NULL)
  {
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    s_static_sync_handle[slot] = *sem;
#endif
    sys_arch_stage("Z3");
    return ERR_OK;
  }
  else
  {
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    s_static_sync_in_use[slot] = 0U;
#endif
#if SYS_STATS
    ++lwip_stats.sys.sem.err;
#endif /* SYS_STATS */
    printf("[sys_arch]:new sem fail!\n");
    sys_arch_stage("XZ");
    return ERR_MEM;
  }
}

void
sys_sem_free(sys_sem_t *sem)
{
#if SYS_STATS
   --lwip_stats.sys.sem.used;
#endif /* SYS_STATS */
  /* 删除 sem */
  if(*sem != SYS_SEM_NULL)
  {
    vSemaphoreDelete(*sem);
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    sys_static_sync_release_slot(*sem);
#endif
  }
  *sem = SYS_SEM_NULL;
}


int sys_sem_valid(sys_sem_t *sem)                                               
{
  return (*sem != SYS_SEM_NULL);                                    
}


void
sys_sem_set_invalid(sys_sem_t *sem)
{
  *sem = SYS_SEM_NULL;
}

/* 
 如果timeout参数不为零，则返回值为
 等待信号量所花费的毫秒数。如果
 信号量未在指定时间内发出信号，返回值为
 SYS_ARCH_TIMEOUT。如果线程不必等待信号量
 该函数返回零。 */
u32_t
sys_arch_sem_wait(sys_sem_t *sem, u32_t timeout)
{
  u32_t wait_tick = 0;
  u32_t start_tick = 0 ;
  
  //看看信号量是否有效
  if(*sem == SYS_SEM_NULL)
    return SYS_ARCH_TIMEOUT;
  
  //首先获取开始等待信号量的时钟节拍
  start_tick = xTaskGetTickCount();
  
  //timeout != 0，需要将ms换成系统的时钟节拍
  if(timeout != 0)
  {
    //将ms转换成时钟节拍
    wait_tick = timeout / portTICK_PERIOD_MS;
    if (wait_tick == 0)
      wait_tick = 1;
  }
  else
    wait_tick = portMAX_DELAY;  //一直阻塞
  
  //等待成功，计算等待的时间，否则就表示等待超时
  if(xSemaphoreTake(*sem, wait_tick) == pdTRUE)
    return ((xTaskGetTickCount()-start_tick)*portTICK_RATE_MS);
  else
    return SYS_ARCH_TIMEOUT;
}

void
sys_sem_signal(sys_sem_t *sem)
{
  if(xSemaphoreGive( *sem ) != pdTRUE)
    printf("[sys_arch]:sem signal fail!\n");
}

err_t
sys_mutex_new(sys_mutex_t *mutex)
{
  sys_arch_stage("Z4");
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
  int slot = sys_static_sync_alloc_slot();

  if (slot < 0) {
    sys_arch_stage("XZ");
    printf("[sys_arch]:static mutex pool exhausted!\n");
    return ERR_MEM;
  }

  *mutex = xSemaphoreCreateMutexStatic(&s_static_sync_pool[slot]);
#else
  /* 创建 sem */   
  *mutex = xSemaphoreCreateMutex();
#endif
  if(*mutex != SYS_MRTEX_NULL)
  {
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    s_static_sync_handle[slot] = *mutex;
#endif
    sys_arch_stage("Z5");
    return ERR_OK;
  }
  else
  {
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    s_static_sync_in_use[slot] = 0U;
#endif
    printf("[sys_arch]:new mutex fail!\n");
    sys_arch_stage("XZ");
    return ERR_MEM;
  }
}

void
sys_mutex_free(sys_mutex_t *mutex)
{
  if(*mutex != SYS_MRTEX_NULL)
  {
    vSemaphoreDelete(*mutex);
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    sys_static_sync_release_slot(*mutex);
#endif
    *mutex = SYS_MRTEX_NULL;
  }
}

void
sys_mutex_set_invalid(sys_mutex_t *mutex)
{
  *mutex = SYS_MRTEX_NULL;
}

void
sys_mutex_lock(sys_mutex_t *mutex)
{
  xSemaphoreTake(*mutex,/* 互斥量句柄 */
                 portMAX_DELAY); /* 等待时间 */
}

void
sys_mutex_unlock(sys_mutex_t *mutex)
{
  xSemaphoreGive( *mutex );//给出互斥量
}


sys_thread_t
sys_thread_new(const char *name, lwip_thread_fn function, void *arg, int stacksize, int prio)
{
  sys_thread_t handle = NULL;
  sys_arch_stage("Z6");
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
  if ((stacksize <= 0) || (s_nextthread >= SYS_THREAD_MAX)) {
    sys_arch_stage("XZ");
    printf("[sys_arch]:static thread slot exhausted!\n");
    return NULL;
  }

  if ((s_static_thread_stack_words_used + (u16_t)stacksize) > SYS_STATIC_THREAD_STACK_WORDS) {
    sys_arch_stage("XZ");
    printf("[sys_arch]:static thread stack exhausted!\n");
    return NULL;
  }

  handle = xTaskCreateStatic((TaskFunction_t)function,
                             (const char *)name,
                             (uint32_t)stacksize,
                             (void *)arg,
                             (UBaseType_t)prio,
                             &s_static_thread_stack[s_static_thread_stack_words_used],
                             &s_static_thread_tcb[s_nextthread]);
  if (handle == NULL) {
    printf("[sys_arch]:create task fail!err:%#lx\n", (unsigned long)errCOULD_NOT_ALLOCATE_REQUIRED_MEMORY);
    sys_arch_stage("XZ");
    return NULL;
  }

  s_timeoutlist[s_nextthread].pid = handle;
  s_timeoutlist[s_nextthread].timeouts.next = NULL;
  s_static_thread_stack_words_used = (u16_t)(s_static_thread_stack_words_used + (u16_t)stacksize);
  s_nextthread++;
  sys_arch_stage("Z7");
  return handle;
#else
  BaseType_t xReturn = pdPASS;
  /* 创建MidPriority_Task任务 */
  xReturn = xTaskCreate((TaskFunction_t )function,  /* 任务入口函数 */
                        (const char*    )name,/* 任务名字 */
                        (uint16_t       )stacksize,  /* 任务栈大小 */
                        (void*          )arg,/* 任务入口函数参数 */
                        (UBaseType_t    )prio, /* 任务的优先级 */
                        (TaskHandle_t*  )&handle);/* 任务控制块指针 */ 
  if(xReturn != pdPASS)
  {
    printf("[sys_arch]:create task fail!err:%#lx\n",xReturn);
    sys_arch_stage("XZ");
    return NULL;
  }
  if (s_nextthread < SYS_THREAD_MAX) {
    s_timeoutlist[s_nextthread].pid = handle;
    s_timeoutlist[s_nextthread].timeouts.next = NULL;
    s_nextthread++;
  }
  sys_arch_stage("Z7");
  return handle;
#endif
}

err_t
sys_mbox_new(sys_mbox_t *mbox, int size)
{
  sys_arch_stage("Z0");
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
  int slot = sys_static_mbox_alloc_slot();

  if (slot < 0) {
    sys_arch_stage("XZ");
    printf("[sys_arch]:static mbox pool exhausted!\n");
    return ERR_MEM;
  }

  if ((size <= 0) || ((u32_t)size > SYS_STATIC_MBOX_SIZE_MAX)) {
    s_static_mbox_in_use[slot] = 0U;
    sys_arch_stage("XZ");
    printf("[sys_arch]:static mbox size invalid:%d\n", size);
    return ERR_MEM;
  }

  *mbox = xQueueCreateStatic((UBaseType_t)size,
                             (UBaseType_t)sizeof(void *),
                             (uint8_t *)s_static_mbox_storage[slot],
                             &s_static_mbox_pool[slot]);
#else
  /* 创建Test_Queue */
  *mbox = xQueueCreate((UBaseType_t ) size,/* 消息队列的长度 */
                       (UBaseType_t ) sizeof(void *));/* 消息的大小 */
#endif
#if SYS_STATS
      ++lwip_stats.sys.mbox.used;
      if (lwip_stats.sys.mbox.max < lwip_stats.sys.mbox.used) {
         lwip_stats.sys.mbox.max = lwip_stats.sys.mbox.used;
 	  }
#endif /* SYS_STATS */
	if(NULL == *mbox)
  {
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    s_static_mbox_in_use[slot] = 0U;
#endif
    sys_arch_stage("XZ");
    return ERR_MEM;
  }
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
  s_static_mbox_handle[slot] = *mbox;
#endif
  
  sys_arch_stage("Z1");
  return ERR_OK;
}

void
sys_mbox_free(sys_mbox_t *mbox)
{
  if(*mbox == SYS_MBOX_NULL)
  {
    return;
  }

  if( uxQueueMessagesWaiting( *mbox ) )
	{
		/* Line for breakpoint.  Should never break here! */
		portNOP();
#if SYS_STATS
	    lwip_stats.sys.mbox.err++;
#endif /* SYS_STATS */

		// TODO notify the user of failure.
	}
  
  if(*mbox != SYS_MBOX_NULL)
  {
    vQueueDelete(*mbox);
#if PANPU_LWIP_USE_STATIC_SYS_ARCH
    sys_static_mbox_release_slot(*mbox);
#endif
    *mbox = SYS_MBOX_NULL;
  }
  
#if SYS_STATS
     --lwip_stats.sys.mbox.used;
#endif /* SYS_STATS */
}

int sys_mbox_valid(sys_mbox_t *mbox)          
{      
  if (*mbox == SYS_MBOX_NULL) 
    return 0;
  else
    return 1;
}   

void
sys_mbox_set_invalid(sys_mbox_t *mbox)
{
  *mbox = SYS_MBOX_NULL; 
}

void
sys_mbox_post(sys_mbox_t *q, void *msg)
{
  while(xQueueSend( *q, /* 消息队列的句柄 */
                    &msg,/* 发送的消息内容 */
                    portMAX_DELAY) != pdTRUE); /* 等待时间 */
}

err_t
sys_mbox_trypost(sys_mbox_t *q, void *msg)
{
  if(xQueueSend(*q,&msg,0) == pdPASS)  
    return ERR_OK;
  else
    return ERR_MEM;
}

err_t
sys_mbox_trypost_fromisr(sys_mbox_t *q, void *msg)
{
  return sys_mbox_trypost(q, msg);
}

u32_t
sys_arch_mbox_fetch(sys_mbox_t *q, void **msg, u32_t timeout)
{
  void *dummyptr;
  u32_t wait_tick = 0;
  u32_t start_tick = 0 ;
  
  if ( msg == NULL )  //看看存储消息的地方是否有效
		msg = &dummyptr;
  
  //首先获取开始等待信号量的时钟节拍
  start_tick = sys_now();
  
  //timeout != 0，需要将ms换成系统的时钟节拍
  if(timeout != 0)
  {
    //将ms转换成时钟节拍
    wait_tick = timeout / portTICK_PERIOD_MS;
    if (wait_tick == 0)
      wait_tick = 1;
  }
  //一直阻塞
  else
    wait_tick = portMAX_DELAY;
  
  //等待成功，计算等待的时间，否则就表示等待超时
  if(xQueueReceive(*q,&(*msg), wait_tick) == pdTRUE)
    return ((sys_now() - start_tick)*portTICK_PERIOD_MS);
  else
  {
    *msg = NULL;
    return SYS_ARCH_TIMEOUT;
  }
}

u32_t
sys_arch_mbox_tryfetch(sys_mbox_t *q, void **msg)
{
	void *dummyptr;
	if ( msg == NULL )
		msg = &dummyptr;
  
  //等待成功，计算等待的时间
  if(xQueueReceive(*q,&(*msg), 0) == pdTRUE)
    return ERR_OK;
  else
    return SYS_MBOX_EMPTY;
}

#if LWIP_NETCONN_SEM_PER_THREAD
#error LWIP_NETCONN_SEM_PER_THREAD==1 not supported
#endif /* LWIP_NETCONN_SEM_PER_THREAD */

#endif /* !NO_SYS */

