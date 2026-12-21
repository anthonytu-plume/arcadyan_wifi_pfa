/****************************************************************************
 *
 * <:copyright-BRCM:2015:proprietary:voice
 * 
 *    Copyright (c) 2015 Broadcom 
 *    All Rights Reserved
 * 
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 * 
 *  Except as expressly set forth in the Authorized License,
 * 
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 * 
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 * 
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ****************************************************************************/
#include <memdbg.h>

#undef malloc
#undef realloc
#undef calloc
#undef free
#undef strdup
#undef strndup


/* ---- Include Files ---------------------------------------- */
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <pthread.h>

/* ---- Private Constants & Types ------------------ */
#define MIN(x, y)    ((x) < (y) ? (x) : (y))
typedef struct mem
{
   void* mem;
   const char* file;
   unsigned int line;
   size_t size;
   struct mem *next;
} mem_t;

typedef struct aorg
{
   unsigned int line;
   size_t       size;
   unsigned int allocs;
   struct aorg  *next;
} aorg_t;

typedef struct forg
{
   const char  *file;
   struct aorg *alloc;
   struct forg *next;
} forg_t;

/* ---- Externed Functions ------------------------- */
extern char *strndup (const char *, size_t );

/* ---- Private Variables -------------------------- */
static unsigned int    initialized = 0;
static unsigned long   total_allocs = 0;
static unsigned long   total_frees = 0;
static mem_t           mem[MAX_MEM_HANDLES] = {{ 0 }};
static mem_t           *free_list = &mem[0];
static mem_t           *active_list = NULL;
static pthread_mutex_t memlock = PTHREAD_MUTEX_INITIALIZER;

/* ---- Private Functions -------------------------- */
static void autoinit(void);
static void track_alloc(void* mem, size_t size, const char *file, int line);
static void track_free(void *mem, const char *file, int line);
static forg_t *get_sorted_alloc_table(void);
static void free_alloc_table(forg_t* head);
static forg_t* find_or_alloc_forg(forg_t **head, const char *file);
static aorg_t* find_or_alloc_aorg(aorg_t **head, unsigned int line, size_t size);

/* ---- Functions ---------------------------------- */

static void autoinit()
{
   if(!initialized)
   {
      int i;

      total_allocs = 0;
      total_frees = 0;
      free_list = &mem[0];
      active_list = NULL;

      memset(&mem, 0, sizeof(mem));
      for(i = 0; i < MAX_MEM_HANDLES; i++)
      {
         mem[i].next = &mem[i+1];
         if(i + 1 == MAX_MEM_HANDLES)
            mem[i].next = NULL;
      }
      initialized = 1;
   }
}

static void track_alloc(void* mem, size_t size, const char *file, int line)
{
   mem_t *tmp;
   if(!free_list)
   {
      printf("Mem tracking over buffer limit (%s line %d)\n", file, line);
      return;
   }

   total_allocs++;

   /* Move the head of the free list to the head of the active list */
   tmp         = free_list;
   free_list   = free_list->next;
   tmp->next   = active_list;
   active_list = tmp;

   /* Save mem stats */
   tmp->mem  = mem;
   tmp->file = file;
   tmp->line = line;
   tmp->size = size;
}

static void track_free(void *mem, const char *file, int line)
{
   mem_t *tmp, *tmp2;

   if(!active_list)
   {
      printf("Invalid free in %s line %d (memory %p)\n", file, line, mem);
      return;
   }

   /* Find the entry in the linked list */
   tmp = active_list;
   tmp2 = NULL;
   while(tmp)
   {
      if(tmp->mem == mem)
         break;

      tmp2 = tmp;
      tmp = tmp->next;
   }

   if(!tmp)
   {
      printf("Invalid free in %s line %d (memory %p)\n", file, line, mem);
      return;
   }

   total_frees++;

   /* Move the block out of the active list */
   if(tmp2)
      tmp2->next = tmp->next;
   else
      active_list = tmp->next;

   /* Move the memory to the free list */
   tmp->next = free_list;
   free_list = tmp;
}

void* mdbg_malloc( size_t size, const char* file, int line)
{
   void* mem;
   mem = malloc(size);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_alloc(mem, size, file, line);
   pthread_mutex_unlock( &memlock );
   return mem;
}

void* mdbg_realloc(void *m, size_t size, const char* file, int line)
{
   void *mem;
   mem = realloc(m, size);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_free(m, file, line);
   track_alloc(mem, size, file, line);
   pthread_mutex_unlock( &memlock );
   return mem;
}

void* mdbg_calloc(size_t num, size_t size, const char* file, int line)
{
   void* mem;
   mem = calloc(num, size);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_alloc(mem, num * size, file, line);
   pthread_mutex_unlock( &memlock );
   return mem;
}

void mdbg_free(void* mem, const char* file, int line)
{
   free(mem);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_free(mem, file, line);
   pthread_mutex_unlock( &memlock );
}

char* mdbg_strdup(const char *str, const char* file, int line)
{
   char* mem;
   mem = strdup(str);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_alloc(mem, strlen(str) + 1, file, line);
   pthread_mutex_unlock( &memlock );
   return mem;
}

char* mdbg_strndup(const char *str, int size, const char* file, int line)
{
   char* mem;
   mem = strndup(str, size);

   pthread_mutex_lock( &memlock );
   autoinit();
   track_alloc(mem, MIN(strlen(str) + 1, size), file, line);
   pthread_mutex_unlock( &memlock );
   return mem;
}


void mdbg_showstats(int verbosity)
{
   unsigned long total_size = 0;
   mem_t  *tmp = active_list;
   char line[81] = { 0 };

   pthread_mutex_lock( &memlock );
   /* Run organizer and calculate sizes */
   while(tmp)
   {
      total_size += tmp->size;
      tmp = tmp->next;
   }

   printf("\n============================== Memory Statistics ===============================\n");
   printf("|  Total Allocations:     %11lu                                          |\n", total_allocs);
   printf("|  Total Frees:           %11lu                                          |\n", total_frees);
   sprintf(line, "|  Currently Unfreed:        %8lu   (%lu bytes)", total_allocs - total_frees, total_size);
   while(strlen(line) < 79)
      strcat(line, " ");
   printf("%s|\n", line);

   if(verbosity == VERBOSITY_FULL)
   {
      forg_t *forg_head;
      forg_t *fcur;
      aorg_t *acur;

      forg_head = get_sorted_alloc_table();
      pthread_mutex_unlock( &memlock );

      printf("|                                                                              |\n");
      printf("=========================== Active Memory Statistics ===========================\n");
      fcur = forg_head;
      while(fcur)
      {
         printf("|  %-70s      |\n", fcur->file);
         acur = fcur->alloc;
         while(acur)
         {
            printf("|       line %-6d  size: %-8d  #allocs: %-6d  total size: %-10d   |\n",
                   acur->line, acur->size, acur->allocs, acur->size * acur->allocs);
            acur = acur->next;
         }
         fcur = fcur->next;
      }
      printf("================================================================================\n");

      free_alloc_table(forg_head);
      return;
   }
   else
      printf("================================================================================\n");

   pthread_mutex_unlock( &memlock );
}

static forg_t *get_sorted_alloc_table(void)
{
   forg_t *head = NULL;
   forg_t *fcur;
   aorg_t *acur;
   mem_t *mem;

   mem = active_list;
   while(mem)
   {
      fcur = find_or_alloc_forg(&head, mem->file);
      acur = find_or_alloc_aorg(&fcur->alloc, mem->line, mem->size);
      acur->allocs++;
      mem = mem->next;
   }

   return head;
}

static void free_alloc_table(forg_t* head)
{
   forg_t *fcur, *ftmp;
   aorg_t *acur, *atmp;

   fcur = head;
   while(fcur)
   {
      acur = fcur->alloc;
      while(acur)
      {
         atmp = acur;
         acur = acur->next;
         free(atmp);
      }

      ftmp = fcur;
      fcur = fcur->next;
      free(ftmp);
   }
}

static forg_t* find_or_alloc_forg(forg_t **head, const char *file)
{
   forg_t *new, *cur;

#define new_forg(n) \
   new = (forg_t*) calloc(sizeof(forg_t), 1); \
   new->file = file; \
   new->next = n;

   /* Search through the list until we either find a matching file, or find a
    * spot to allocate a file entry */
   cur = *head;
   while(cur)
   {
      if(strcmp(cur->file, file) == 0)
         return cur;
      /* If our new name comes alphabetically before the current name (should
       * only happen when current is head) */
      else if(strcmp(file, cur->file) < 0)
      {
         if(cur == *head)
         {
            new_forg(cur);
            *head = new;
            return new;
         }
      }
      /* If the new name comes alphabetically after the current name, but
       * alphabetically before the next name (or there is no next name), then
       * allocate a new entry after the current one. */
      else /* strcmp(file, cur->file) > 0 */
      {
         if(!cur->next || strcmp(file, cur->next->file) < 0)
         {
            new_forg(cur->next);
            cur->next = new;
            return new;
         }
      }

      cur = cur->next;
   }

   /* If there is no cur, we need to allocate a new head */
   new_forg(NULL);
   *head = new;
   return new;
}


static aorg_t* find_or_alloc_aorg(aorg_t **head, unsigned int line, size_t size)
{
   aorg_t *new, *cur;

#define new_aorg(n) \
   new = (aorg_t*) calloc(sizeof(aorg_t), 1); \
   new->line = line; \
   new->size = size; \
   new->next = n;

   /* Search through the list until we either find a matching line, or find a
    * spot to allocate an entry */
   cur = *head;
   while(cur)
   {
      if(line == cur->line)
      {
         if(cur->size == size)
            return cur;
         else if(cur->size < size)
         {
            if(cur == *head)
            {
               new_aorg(cur);
               *head = new;
               return new;
            }
         }
         else
         {
            if(!cur->next || cur->next->size > size)
            {
               new_aorg(cur->next);
               cur->next = new;
               return new;
            }
         }
      }
      else if(line < cur->line)
      {
         if(cur == *head)
         {
            new_aorg(cur);
            *head = new;
            return new;
         }
      }
      else /* line > cur->line */
      {
         if(!cur->next || line < cur->next->line)
         {
            new_aorg(cur->next);
            cur->next = new;
            return new;
         }
      }

      cur = cur->next;
   }

   /* If there is no cur, we need to allocate a new head */
   new_aorg(NULL);
   *head = new;
   return *head;
}
