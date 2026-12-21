/****************************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:voice
 * 
 *    Copyright (c) 2015 Broadcom 
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ***************************************************************************/

#include <dsphal.h>
#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/debugfs.h>
#include <linux/list.h>
#include <linux/module.h>
#include <linux/poll.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#if defined(CONFIG_PCM_V2)
#include <bcm_ext_timer.h>
#endif

#include <dsphal_chip.h>
#include <linux/interrupt.h>
#include <linux/kthread.h>
#include <linux/delay.h>

#if !defined(__AARCH64EL__)
#include <linux/sched/clock.h>  /* sched_clock is declared in clock.h file. */
#endif

/****************************************************************************
* Typedefs and Constants
****************************************************************************/
#define DEBUG_BUF_SIZE       (1 << 14) /* Must be a power of 2 */

struct debug_chan_cfg
{
   struct dentry     *fp;
   unsigned int      started;
   wait_queue_head_t queue;
   spinlock_t        lock;
   struct med_buf    buf;

   uint64_t          num_copies;
   uint32_t          bufslips;
};

struct debug_cfg
{
   unsigned int          enabled;
   struct dhchancfg      *chan_cfg;
   struct debug_chan_cfg egress;
   struct debug_chan_cfg ingress;
};

struct debug_memcfg
{
   struct dentry  *fp;

   void           *mem;
   int            size;
   int            groupsize;

   struct list_head list;
};

struct debug_isr_impairment
{
    bool  impairment_enable;
    unsigned int impairment_interval;
};


/****************************************************************************
* Global defines
****************************************************************************/
/* #define BRCM_VOICE_DSPHAL_IMPAIRMENT 1 */

/****************************************************************************
* Global Variables
****************************************************************************/

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
static struct task_struct *debug_isr_distrub_task;
static struct task_struct *debug_imp_task;
struct semaphore isr_tsk_sched_sem;  /* Task scheduling semaphore */
struct debug_isr_impairment debug_imp = {};
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */
struct debug_stats debug_stats = {};
struct debug_time_pair debug_pairs[] = {
   { "HAL tick rate ", &debug_stats.hal_tick,  NULL , 0, 0 , 0},
   { "DSP tick rate ", &debug_stats.dsp_start, NULL , 0, 0 , 0},
   { "DSP run time  ", &debug_stats.dsp_start, &debug_stats.dsp_end  , 0, 0 , 0},
   { "ISR->DSP start", &debug_stats.hal_tick,  &debug_stats.dsp_start, 0, 0 , 0},
};


#ifdef CONFIG_DEBUG_FS
/****************************************************************************
* Local function declaration
****************************************************************************/
#ifdef BRCM_VOICE_DSPHAL_CAPTURE
static int  dh_debug_start_channel(struct debug_chan_cfg *dc);
static void dh_debug_stop_channel(struct debug_chan_cfg *dc);
static void dh_debug_copy_data(struct debug_chan_cfg *dc, char *buf,
                               size_t size);

static int          dh_debug_open(struct inode *inode, struct file *filp);
static int          dh_debug_release(struct inode *inode, struct file *filp);
static ssize_t      dh_debug_read(struct file *filp, char __user *buf,
                                  size_t count, loff_t *f_pos);
static ssize_t      dh_debug_write(struct file *filp, const char __user *buf,
                                   size_t count, loff_t *f_pos);
static unsigned int dh_debug_poll(struct file *filp,
                                  struct poll_table_struct *wait);
#endif /* BRCM_VOICE_DSPHAL_CAPTURE */
static loff_t       dh_debug_llseek(struct file *filp, loff_t offset,
                                    int origin);
static int     dh_memdebug_open(struct inode *inode, struct file *filp);
static ssize_t dh_memdebug_read(struct file *filp, char __user *buf,
                                size_t count, loff_t *fpos);
static ssize_t dh_memdebug_write(struct file *filp, const char __user *buf,
                                 size_t count, loff_t *f_pos);

static void debug_time_stats(struct debug_time_ringbuf *start,
                             struct debug_time_ringbuf *end,
                             uint64_t *max, uint64_t *min,
                             uint64_t *avg, unsigned long *stdev);

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
static int debug_imp_taskMain(void *unused);
static int debug_isr_disturbMain(void *unused);
static void term_taskMain( void );
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

/****************************************************************************
* Variables
****************************************************************************/
static struct dentry *dsphal_dir;
static struct dentry *mem_dir;
#if defined(CONFIG_PCM_V2)
static int timer_cs_used = -1;			/* for clock source */
#define TIMER_CNT_MAX           ((0x1 << 30) - 1)
#define PERIPH_TIMER_PERIOD_MAX	(TIMER_CNT_MAX/50)
#endif

static struct debug_cfg debug_cfg[VD_MAX_VOICE_CHAN];
static LIST_HEAD(debug_memcfg_head);
static const struct file_operations memdbg_fops = {
   .owner    = THIS_MODULE,
   .llseek   = dh_debug_llseek,
   .open     = dh_memdebug_open,
   .read     = dh_memdebug_read,
   .write    = dh_memdebug_write,
};
#ifdef BRCM_VOICE_DSPHAL_CAPTURE
static const struct file_operations debug_fops = {
   .owner    = THIS_MODULE,
   .llseek   = dh_debug_llseek,
   .open     = dh_debug_open,
   .release  = dh_debug_release,
   .read     = dh_debug_read,
   .poll     = dh_debug_poll,
   .write    = dh_debug_write,
};
#endif /* BRCM_VOICE_DSPHAL_CAPTURE */

static const char *tick_source_str_map[] = {
   "none", 
   "kernel timer",
   "iudma",
};
DEFINE_MUTEX(print_lock);
#define DEFINE_SIMPLE_STRING(__fops, __read, __write)  \
static const struct file_operations __fops = {         \
   .owner    = THIS_MODULE,                            \
   .llseek   = dh_debug_llseek,                        \
   .read     = __read,                                 \
   .write    = __write,                                \
};

#define RING_INDEX(x, buf) ((x) & (unsigned int)(ARRAY_SIZE(buf) - 1))

#define DBPRINTF_SETUP() \
   char tmp[256];        \
   size_t size;          \
   ssize_t ret = 0;      \
   if(*f_pos) return 0;  \
   mutex_lock(&print_lock)

#define DBPRINTF_END()        \
   *f_pos += ret;             \
   mutex_unlock(&print_lock); \
   return ret

#define DBPRINTF(fmt, ...)                                    \
   do {                                                       \
      size_t uncopied = 0;                                    \
      size = scnprintf(tmp, sizeof(tmp), fmt, ##__VA_ARGS__); \
      uncopied = copy_to_user(&buf[ret], tmp, size);          \
      ret += (size - uncopied);                               \
   } while(0)

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
#define TASK_NAME "debug_imp_tsk"
#define TASK_NAME_SPIN "debug_isr_disturb_tsk"
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

/****************************************************************************
* Function implementation
****************************************************************************/
#if defined(CONFIG_PCM_V2)
static void periph_timer_clocksource_init(void)
{
	if (timer_cs_used != -1)
		return;

	timer_cs_used = ext_timer_alloc(-1, PERIPH_TIMER_PERIOD_MAX, NULL, 0);

	/* cannot allocate timer, just quit.  Shouldn't happen! */
	if (timer_cs_used == -1)
   {
      DHLOG_ERR("%s: unable to allocate the clock\n", __func__);
		return;
   }

	ext_timer_start(timer_cs_used);
}

static unsigned long bcm63xx_read_timer_count(void)
{
	int ret;
	uint64_t count; /* u64 is 64 bit integer */


	if (timer_cs_used == -1)
		return 0;

	ret = ext_timer_read_count(timer_cs_used, &count);
	if (ret == 0)
		return (unsigned long)count;
	else
		return 0;
}
#endif

#ifdef BRCM_VOICE_DSPHAL_CAPTURE
void dh_debug_setup_channel(struct dhchancfg *cfg)
{
   char debug_name[50];

   debug_cfg[cfg->id].enabled  = 1;
   debug_cfg[cfg->id].chan_cfg = cfg;

   /* Create egress HALCAP file */
   debug_cfg[cfg->id].egress.buf.size = DEBUG_BUF_SIZE;
   if(cfg->rate == DSPHAL_RATE_16KHZ)
      debug_cfg[cfg->id].egress.buf.size *= 2;
   sprintf(debug_name, "egress%d", cfg->id);
   debug_cfg[cfg->id].egress.fp = debugfs_create_file(debug_name, S_IRUSR,
         dsphal_dir, &debug_cfg[cfg->id].egress, &debug_fops);

   /* Create ingress HALCAP file */
   debug_cfg[cfg->id].ingress.buf.size = DEBUG_BUF_SIZE;
   if(cfg->rate == DSPHAL_RATE_16KHZ)
      debug_cfg[cfg->id].ingress.buf.size *= 2;
   sprintf(debug_name, "ingress%d", cfg->id);
   debug_cfg[cfg->id].ingress.fp = debugfs_create_file(debug_name, S_IRUSR,
         dsphal_dir, &debug_cfg[cfg->id].ingress, &debug_fops);
}

void dh_debug_close_channel(struct dhchancfg *cfg)
{
   if (debug_cfg[cfg->id].enabled)  
   {
      /* Make sure the egress and ingress channels are stopped */
      dh_debug_stop_channel(&debug_cfg[cfg->id].egress);
      dh_debug_stop_channel(&debug_cfg[cfg->id].ingress);

      debugfs_remove(debug_cfg[cfg->id].egress.fp);
      debugfs_remove(debug_cfg[cfg->id].ingress.fp);
      debug_cfg[cfg->id].enabled = 0;
   }
}

void dh_debug_egress(struct dhchancfg *cfg, char *buf, size_t size)
{
   debug_cfg[cfg->id].egress.num_copies++;
   dh_debug_copy_data(&debug_cfg[cfg->id].egress, buf, size);
}

void dh_debug_ingress(struct dhchancfg *cfg, char *buf, size_t size)
{
   debug_cfg[cfg->id].ingress.num_copies++;
   dh_debug_copy_data(&debug_cfg[cfg->id].ingress, buf, size);
}
#else
void dh_debug_setup_channel(struct dhchancfg *cfg) { }
void dh_debug_close_channel(struct dhchancfg *cfg) { }
void dh_debug_egress(struct dhchancfg *cfg, char *buf, size_t size) { }
void dh_debug_ingress(struct dhchancfg *cfg, char *buf, size_t size) { }
#endif /* BRCM_VOICE_DSPHAL_CAPTURE */

void dh_debug_bufslip(struct dhchancfg *cfg, enum direction dir)
{
   if(dir == DH_EGRESS) {
      debug_cfg[cfg->id].egress.bufslips++;
      debug_stats.total_underruns++;
   }
   else {
      debug_cfg[cfg->id].ingress.bufslips++;
      debug_stats.total_overruns++;
   }
}

#ifdef __arm__
#define clock_mask        0x3fffffff
#else
#define clock_mask        (unsigned long)-1
#endif
static unsigned int       clock_rate_usec;

inline unsigned long read_cpu_counter(void)
{
   unsigned long time;
#if defined(__arm__)
#if defined(CONFIG_PCM_V2)
   time = bcm63xx_read_timer_count();
#else
   time = sched_clock();
#endif
#elif defined(__AARCH64EL__)
   asm volatile("MRS %0, CNTPCT_EL0" : "=r" (time));
#endif
   return time;
}

void dh_debug_record_time(struct debug_time_ringbuf *buf)
{
   int head, head_start, head_end, i;

   if(!debug_stats.enable_extended_stats)
      return;

   head = atomic_read(&buf->head);
   buf->time[head] = read_cpu_counter();
   atomic_set(&buf->head, RING_INDEX(head + 1, buf->time));

   for (i = 0; i < ARRAY_SIZE(debug_pairs); i++) 
   {
      struct debug_time_ringbuf *start = debug_pairs[i].start;
      int64_t diff;

      if (buf == debug_pairs[i].end)
      {
         if (debug_pairs[i].firstRun == 0)
         {
            debug_pairs[i].firstRun = 1;
            continue;
         }
         head_start = atomic_read(&start->head);
         head_start = RING_INDEX(head_start - 1, start->time);
   
         head_end = atomic_read(&debug_pairs[i].end->head);
         head_end = RING_INDEX(head_end - 1, debug_pairs[i].end->time);
      }
      else if (buf == debug_pairs[i].start && !debug_pairs[i].end)
      {
         if (debug_pairs[i].firstRun == 0)
         {
            debug_pairs[i].firstRun = 1;
            continue;
         }
         head_start = head;
         head_end = RING_INDEX(head_start - 1, start->time);
      }
      else
         continue;

      diff = buf->time[head_start] - start->time[head_end];
      diff &= clock_mask;
      if (diff > debug_pairs[i].max)
         debug_pairs[i].max = diff;
      if (diff < debug_pairs[i].min || !debug_pairs[i].min)
         debug_pairs[i].min = diff;
   }
}

void dh_debug_isr(enum ticksource src)
{
   debug_stats.isr_counts[src]++;
}

void dh_debug_reg_mem(void *mem, int size, int groupsize, char *namefmt, ...)
{
   struct list_head    *pos;
   struct debug_memcfg *entry = NULL;
   char name[128];
   va_list vargs;

   list_for_each(pos, &debug_memcfg_head)
   {
      entry = list_entry(pos, struct debug_memcfg, list);
      if(entry->mem == mem)
      {
         DHLOG_WARNING("%s: memory at 0x%p is already registered\n", __func__,
                       mem);
         return;
      }
   }

   /* Add the entry to the list */
   if(list_empty(&debug_memcfg_head))
      mem_dir = debugfs_create_dir("mem", dsphal_dir);
   entry = kmalloc(sizeof(*entry), GFP_KERNEL);
   entry->mem        = mem;
   entry->size       = size;
   entry->groupsize  = groupsize;
   INIT_LIST_HEAD(&entry->list);
   list_add(&entry->list, &debug_memcfg_head);

   va_start(vargs, namefmt);
   vsnprintf(name, sizeof(name), namefmt, vargs);
   va_end(vargs);

   /* Add the entry to debugfs */
   entry->fp = debugfs_create_file(name, S_IRUSR, mem_dir, entry,
                                   &memdbg_fops);
}

void dh_debug_unreg_mem(void *mem)
{
   struct list_head    *pos;
   struct debug_memcfg *entry = NULL;

   list_for_each(pos, &debug_memcfg_head)
   {
      entry = list_entry(pos, struct debug_memcfg, list);
      if(entry->mem == mem)
      {
         DHLOG_DEBUG("%s: memory debug at 0x%p unregistered\n", __func__, mem);
         list_del(&entry->list);
         kfree(entry);
         break;
      }
   }

   if(list_empty(&debug_memcfg_head))
      debugfs_remove(mem_dir);
}

#ifdef BRCM_VOICE_DSPHAL_CAPTURE
static int dh_debug_start_channel(struct debug_chan_cfg *dc)
{
   unsigned int started;
   unsigned long flags;

   spin_lock_irqsave(&dc->lock, flags);
   started = dc->started;
   spin_unlock_irqrestore(&dc->lock, flags);

   if(started)
      return -EBUSY;

   dc->buf.buf = kzalloc(dc->buf.size, GFP_KERNEL);
   if(!dc->buf.buf) {
      DHLOG_ERR("%s: unable to allocate memory\n", __func__);
      return -ENOMEM;
   }
   atomic_set(&dc->buf.head, 0);
   atomic_set(&dc->buf.tail, 0);

   /* Enable the debug channel */
   spin_lock_irqsave(&dc->lock, flags);
   dc->started = 1;
   spin_unlock_irqrestore(&dc->lock, flags);

   return 0;
}

static void dh_debug_stop_channel(struct debug_chan_cfg *dc)
{
   unsigned long flags;

   /* Disable the debug channel */
   spin_lock_irqsave(&dc->lock, flags);
   dc->started = 0;
   spin_unlock_irqrestore(&dc->lock, flags);

   if(dc->buf.buf)
      kfree(dc->buf.buf);

   dc->buf.buf = NULL;

   wake_up_interruptible(&dc->queue);
}

static void dh_debug_copy_data(struct debug_chan_cfg *dc, char *buf,
                               size_t size)
{
   struct med_buf *media = &dc->buf;
   unsigned long head, tail, flags;
   size_t copy_size, space;

   spin_lock_irqsave(&dc->lock, flags);
   if(!dc->started)
      goto out;

   head = atomic_read(&media->head);
   tail = atomic_read(&media->tail);
   space = CIRC_SPACE(head, tail, media->size);
   copy_size = min(size, space);

   /* Copy buffer. If the buffer does not wrap, we can do the copy in one go.
    * If the buffer does wrap, we need to do the copy in two parts */
   if(head + copy_size < media->size)
      memcpy(&media->buf[head], &buf[0], copy_size);
   else
   {
      memcpy(&media->buf[head], &buf[0], media->size - head);
      memcpy(&media->buf[0], &buf[media->size - head],
             copy_size - (media->size - head));
   }

   /* Update the head and notify any waiting threads */
   atomic_set(&media->head, (head + copy_size) & (media->size - 1));

out:
   wake_up_interruptible(&dc->queue);
   spin_unlock_irqrestore(&dc->lock, flags);
}

static int dh_debug_open(struct inode *inode, struct file *filp)
{
   struct debug_chan_cfg *dc = inode->i_private;

   if(!dc)
      return -ENOENT;
   filp->private_data = dc;

   return dh_debug_start_channel(dc);
}

static int dh_debug_release(struct inode *inode, struct file *filp)
{
   struct debug_chan_cfg *dc = filp->private_data;

   if(!dc)
      return -ENOENT;

   dh_debug_stop_channel(dc);
   return 0;
}

static ssize_t dh_debug_read(struct file *filp, char __user *buf,
                             size_t count, loff_t *f_pos)
{
   struct debug_chan_cfg *dc = filp->private_data;
   struct med_buf *media;
   unsigned long head, tail, flags;
   size_t size;
   int ret;

   if(!dc)
      return -EINVAL;
   media = &dc->buf;

   spin_lock_irqsave(&dc->lock, flags);
   if(!dc->started)
   {
      spin_unlock_irqrestore(&dc->lock, flags);
      return 0;
   }
   spin_unlock_irqrestore(&dc->lock, flags);

   /* Check if we need to wait for new data */
   tail = atomic_read(&media->tail);
   if(CIRC_CNT(atomic_read(&media->head), tail, media->size) == 0)
   {
      ret = wait_event_interruptible(dc->queue,
            CIRC_CNT(atomic_read(&media->head), tail, media->size) > 0 ||
            !dc->started);
      if(ret)
         return ret;
      /* If we were woken up because the channel was disabled, return 0 */
      if(!dc->started)
         return 0;
   }

   /* Read the head just once and calculate how much data we should copy */
   head = atomic_read(&media->head);
   size = CIRC_CNT(head, tail, media->size);
   size = min(size, count);

   /* Copy buffer to userspace. If the buffer does not wrap, we can do 
    * the copy in one go. If the buffer does wrap, we need to do the copy
    * in two parts */
   if( tail + size < media->size )
      ret = copy_to_user(&buf[0], &media->buf[tail], size);
   else
   {
      ret = copy_to_user(&buf[0], &media->buf[tail],
                         media->size - tail);
      ret += copy_to_user(&buf[media->size - tail], &media->buf[0],
                          size - (media->size - tail));
   }

   /* Update the tail */
   atomic_set(&media->tail, (tail + (size - ret)) & (media->size - 1));

   if(ret)
      DHLOG_NOTICE("%s: Unable to copy data (%d)\n", __func__, ret);

   /* Return the number of bytes copied. In the case of no errors,
    * ret will be 0 */
   *f_pos += (size - ret);
   return size - ret;
}

static ssize_t dh_debug_write(struct file *filp, const char __user *buf,
                              size_t count, loff_t *f_pos)
{
   return -EINVAL;
}

static unsigned int dh_debug_poll(struct file *filp,
                                  struct poll_table_struct *wait)
{
   struct debug_chan_cfg *dc = filp->private_data;
   unsigned int mask = 0;
   unsigned long flags;

   if(!dc)
      return -EINVAL;

   /* Return if the channel is not started */
   spin_lock_irqsave(&dc->lock, flags);
   if(!dc->started)
   {
      spin_unlock_irqrestore(&dc->lock, flags);
      return 0;
   }
   spin_unlock_irqrestore(&dc->lock, flags);

   poll_wait(filp, &dc->queue, wait);
   if(CIRC_CNT(atomic_read(&dc->buf.head), atomic_read(&dc->buf.tail),
               dc->buf.size) > 0)
      mask |= POLLIN | POLLRDNORM;

   return mask;
}
#endif /* BRCM_VOICE_DSPHAL_CAPTURE */

static loff_t dh_debug_llseek(struct file *filp, loff_t offset, int origin)
{
   return -ESPIPE;
}

static int dh_memdebug_open(struct inode *inode, struct file *filp)
{
   struct debug_memcfg *mem = inode->i_private;

   if(!mem)
      return -ENOENT;
   filp->private_data = mem;
   return 0;
}

static ssize_t dh_memdebug_read(struct file *filp, char __user *buf,
                                size_t count, loff_t *f_pos)
{
   struct debug_memcfg *mem = filp->private_data;
   char linebuf[128] = {0};
   int rowsize = 16;
   int i;
   DBPRINTF_SETUP();

   for(i = 0; i < mem->size; i += rowsize)
   {
      if(i + rowsize > mem->size)
         rowsize = (i + rowsize) - mem->size;
      if(rowsize <= 0)
         break;

      hex_dump_to_buffer(mem->mem + i, rowsize, rowsize, mem->groupsize,
                         linebuf, sizeof(linebuf), 0);
      DBPRINTF("[0x%p]:  %s\n", mem->mem + i, linebuf);
   }
   DBPRINTF("\n");
   DBPRINTF_END();
}
static ssize_t dh_memdebug_write(struct file *filp, const char __user *buf,
                                 size_t count, loff_t *f_pos)
{
   return -EINVAL;
}

static ssize_t dh_hal_stats_read(struct file *filp, char __user *buf,
                                 size_t count, loff_t *f_pos)
{
   int i;
   DBPRINTF_SETUP();

   DBPRINTF("\t HAL STATISTICS\n");
   DBPRINTF("\t----------------\n");
   DBPRINTF("dsp clock source    : %s\n", (tick_owner < DH_TICK_SOURCE_MAX) ?
            tick_source_str_map[tick_owner] : "unknown");
   DBPRINTF("iudma interrupts    : %llu\n",
            debug_stats.isr_counts[DH_TICK_SOURCE_IUDMA]);
   DBPRINTF("iudma realigns      : %llu\n",
            debug_stats.dma_realigns[DH_TICK_SOURCE_IUDMA]);
   DBPRINTF("iudma restarts      : %llu\n",
            debug_stats.dma_restarts[DH_TICK_SOURCE_IUDMA]);
   DBPRINTF("pcm tx underflow    : %d\n", debug_stats.tx_underflow_counter);
   DBPRINTF("pcm rx overflow     : %d\n", debug_stats.rx_overflow_counter);
   DBPRINTF("pcm reset counter   : %d\n", debug_stats.pcm_reset_counter);
   DBPRINTF("\n\t\t  Egress\t\t  Ingress\n");
   DBPRINTF("\t\t----------\t\t-----------\n");
   DBPRINTF("\t\tunderruns    : %llu", debug_stats.total_underruns);
   DBPRINTF("\toverruns     : %llu\n", debug_stats.total_overruns);
   for(i = 0; i < ARRAY_SIZE(debug_cfg); i++)
   {
      struct med_buf *eg, *in;
      if(!debug_cfg[i].enabled)
         continue;
      eg = &debug_cfg[i].chan_cfg->eg_buf;
      in = &debug_cfg[i].chan_cfg->ing_buf;

      DBPRINTF("\nchannel %d", i);

      DBPRINTF("\taudio copies : %llu", debug_cfg[i].egress.num_copies);
      DBPRINTF("\taudio copies : %llu\n", debug_cfg[i].ingress.num_copies);
      DBPRINTF("\t\tunderruns    : %u", debug_cfg[i].egress.bufslips);
      DBPRINTF("\toverruns     : %u\n", debug_cfg[i].ingress.bufslips);
      DBPRINTF("\t\tbuf size     : %u", CIRC_CNT(atomic_read(&eg->head),
                                                 atomic_read(&eg->tail),
                                                 eg->size));
      DBPRINTF("\tbuf size     : %u\n", CIRC_CNT(atomic_read(&in->head),
                                                 atomic_read(&in->tail),
                                                 in->size));
      DBPRINTF("\t\twatermark    : %u", eg->watermark);
      DBPRINTF("\twatermark    : %u\n", in->watermark);
   }

   DBPRINTF_END();
}

static ssize_t dh_hal_stats_write(struct file *file,
      const char __user *user_buf, size_t count, loff_t *ppos)
{
   int i;

   if (count) {
      debug_stats.total_underruns = 0;
      debug_stats.total_overruns = 0;
      debug_stats.tx_underflow_counter=0;
      debug_stats.rx_overflow_counter = 0;
      debug_stats.pcm_reset_counter=0;
      memset(&debug_stats.isr_counts, 0, sizeof(debug_stats.isr_counts));
      memset(&debug_stats.dma_realigns, 0, sizeof(debug_stats.dma_realigns));
      for (i = 0; i < ARRAY_SIZE(debug_cfg); i++) {
         debug_cfg[i].egress.num_copies = 0;
         debug_cfg[i].ingress.num_copies = 0;
         debug_cfg[i].egress.bufslips = 0;
         debug_cfg[i].ingress.bufslips = 0;
      }
      DHLOG_NOTICE("Cleared HAL stats\n");
   }
   return count;
}
DEFINE_SIMPLE_STRING(debug_hal_stats_fops, dh_hal_stats_read,
                     dh_hal_stats_write);

static ssize_t dh_dsp_stats_read(struct file *filp, char __user *buf,
                                 size_t count, loff_t *f_pos)
{
   DBPRINTF_SETUP();

   DBPRINTF("\t DSP STATISTICS\n");
   DBPRINTF("\t----------------\n");
   DBPRINTF("dsp rate           : %u msec\n", dsp_rate);
   DBPRINTF("clock source       : %s\n", (tick_owner < DH_TICK_SOURCE_MAX) ?
            tick_source_str_map[tick_owner] : "unknown");
   DBPRINTF("clock rate         : %u msec\n", tick_rate);
   DBPRINTF("tick_enabled       : %d\n", tick_enabled);
   DBPRINTF("hal ticks          : %llu\n", debug_stats.hal_tick_count);
   DBPRINTF("dsp ticks          : %llu\n", debug_stats.dsp_tick_count);
   DBPRINTF("dsp underruns      : %llu\n", debug_stats.dsp_underruns);
   DBPRINTF("peak dsp underruns : %llu\n", debug_stats.dsp_underruns_peak);

   DBPRINTF_END();
}

static ssize_t dh_dsp_stats_write(struct file *file,
      const char __user *user_buf, size_t count, loff_t *ppos)
{
   if (count) {
      debug_stats.hal_tick_count = 0;
      debug_stats.dsp_tick_count = 0;
      debug_stats.dsp_underruns = 0;
      debug_stats.dsp_underruns_peak = 0;
      DHLOG_NOTICE("Cleared DSP stats\n");
   }
   return count;
}
DEFINE_SIMPLE_STRING(debug_dsp_stats_fops, dh_dsp_stats_read,
                     dh_dsp_stats_write);

static void dh_debug_clear_extended_stats(void)
{
   int i;
#define clear_time_ringbuf(buf) do { \
      memset(&buf, 0, sizeof(buf));  \
      atomic_set(&buf.head, 0);      \
   } while(0)

   clear_time_ringbuf(debug_stats.hal_tick);
   clear_time_ringbuf(debug_stats.dsp_start);
   clear_time_ringbuf(debug_stats.dsp_end);
   atomic_set(&debug_stats.dsp_end.head, DEBUG_STATS_RINGBUF_SIZE - 1);

   for (i = 0; i < ARRAY_SIZE(debug_pairs); i++) {
      debug_pairs[i].max = 0;
      debug_pairs[i].min = 0;
      debug_pairs[i].firstRun = 0;
   }
}

static ssize_t dh_debug_enable_extended_read(struct file *file,
      char __user *user_buf, size_t count, loff_t *ppos)
{
   char buf[3];

   if (debug_stats.enable_extended_stats)
      buf[0] = 'Y';
   else
      buf[0] = 'N';
   buf[1] = '\n';
   buf[2] = 0x00;
   return simple_read_from_buffer(user_buf, count, ppos, buf, 2);
}

static ssize_t dh_debug_enable_extended_write(struct file *file,
      const char __user *user_buf, size_t count, loff_t *ppos)
{
   char buf[32];
   size_t buf_size;
   bool bv;

   buf_size = min(count, (sizeof(buf)-1));
   if (copy_from_user(buf, user_buf, buf_size))
      return -EFAULT;

   buf[buf_size] = '\0';

#if (LINUX_VERSION_CODE < KERNEL_VERSION(6, 2, 0))
   if (strtobool(buf, &bv) == 0 && bv != debug_stats.enable_extended_stats)
#else
   if (kstrtobool(buf, &bv) == 0 && bv != debug_stats.enable_extended_stats)
#endif
   {
      /* If we are enabling the stats, make sure all the buffers are cleared */
      if(bv)
         dh_debug_clear_extended_stats();

      DHLOG_NOTICE("%sabling extended statistics\n", bv ? "En" : "Dis");
      debug_stats.enable_extended_stats = bv;
   }

   return count;
}
DEFINE_SIMPLE_STRING(debug_enable_extended_fops, dh_debug_enable_extended_read,
                     dh_debug_enable_extended_write);

static ssize_t dh_dsp_ext_stats_read(struct file *filp, char __user *buf,
                                     size_t count, loff_t *f_pos)
{
   int i;
   uint64_t max, min, avg;
   unsigned long stdev;
   uint64_t ltmpmax=0, ltmpmin=0;

   DBPRINTF_SETUP();

   if (!debug_pairs[0].start->time[DEBUG_STATS_RINGBUF_SIZE-1])
   {
      DBPRINTF("Note: Stats are not accurate until 5 or 10 seconds after off-hook or receiving a call.\n");
   }

   DBPRINTF("\t EXTENDED DSP STATISTICS\n");
   DBPRINTF("\t-------------------------\n");
   DBPRINTF("      extended statistics : %s\n",
            debug_stats.enable_extended_stats ? "running" : "stopped");
   DBPRINTF("   num time samples saved : %d (%d msec)\n",
            DEBUG_STATS_RINGBUF_SIZE, DEBUG_STATS_RINGBUF_SIZE * dsp_rate);

   for (i = 0; i < ARRAY_SIZE(debug_pairs); i++) {
      debug_time_stats(debug_pairs[i].start, debug_pairs[i].end, &max, &min,
                       &avg, &stdev);
      ltmpmax = debug_pairs[i].max;
      ltmpmin = debug_pairs[i].min;
      do_div(ltmpmax, clock_rate_usec);
      do_div(ltmpmin, clock_rate_usec);
      DBPRINTF("\n");
      DBPRINTF("                           (times in usec)\n");
      DBPRINTF("%s", debug_pairs[i].name);
      DBPRINTF(              "        max : %llu\n", max);
      DBPRINTF("                  average : %llu\n", avg);
      DBPRINTF("                      min : %llu\n", min);
      DBPRINTF("                  std dev : %lu\n",  stdev);
      DBPRINTF("              overall max : %llu\n", ltmpmax);
      DBPRINTF("              overall min : %llu\n", ltmpmin);
   }

   DBPRINTF_END();
}

static ssize_t dh_dsp_ext_stats_write(struct file *file,
      const char __user *user_buf, size_t count, loff_t *ppos)
{
   if(count) {
      unsigned int enabled = debug_stats.enable_extended_stats;
      debug_stats.enable_extended_stats = 0;
      dh_debug_clear_extended_stats();
      DHLOG_NOTICE("Cleared extended statistics\n");
      debug_stats.enable_extended_stats = enabled;
   }
   return count;
}
DEFINE_SIMPLE_STRING(debug_dsp_ext_stats_fops, dh_dsp_ext_stats_read,
                     dh_dsp_ext_stats_write);

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
static ssize_t dh_debug_isr_impairment_read(struct file *filp, char __user *buf,
                                     size_t count, loff_t *f_pos)
{
   DBPRINTF_SETUP();

   DBPRINTF("\t ISR IMPAIRMENT STATUS\n");
   DBPRINTF("\t-------------------------\n");
   DBPRINTF("   Status: %s\n", debug_imp.impairment_enable ? "Enabled" : "Disabled");
   if( debug_imp.impairment_enable )
   {
      DBPRINTF("   Irq impairment interval: %u\n", debug_imp.impairment_interval);
   }

   DBPRINTF_END();
}

static ssize_t dh_debug_isr_impairment_write(struct file *file,
      const char __user *user_buf, size_t count, loff_t *ppos)
{

   char buf[32];
   size_t buf_size;
   unsigned int rate;

   buf_size = min(count, (sizeof(buf)-1));
   if (copy_from_user(buf, user_buf, buf_size))
      return -EFAULT;

   buf[buf_size] = '\0';

   if (kstrtouint(buf, 10, &rate) == 0 )
   {
      /* If we are enabling/disabling the impairment */
      if( rate > 0 )
      {
         debug_imp.impairment_enable = 1;
         debug_imp.impairment_interval = 100/rate;
      }
      else
      {
         debug_imp.impairment_enable = 0;
         debug_imp.impairment_interval = 0;
      }

      DHLOG_NOTICE("%sabling isr impairment\n", rate>0 ? "En" : "Dis");
   }

   return count;
}
DEFINE_SIMPLE_STRING(debug_enable_isr_impairment_fops, dh_debug_isr_impairment_read,
                     dh_debug_isr_impairment_write);
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

void __init dh_debug_init(void)
{
   struct dentry *stats_dir;
   unsigned int i;

#if defined(CONFIG_PCM_V2)
   periph_timer_clocksource_init();
#endif
   memset(&debug_cfg, 0, sizeof(debug_cfg));
   memset(&debug_stats, 0, sizeof(debug_stats));
   for(i = 0; i < ARRAY_SIZE(debug_cfg); i++)
   {
      spin_lock_init(&debug_cfg[i].egress.lock);
      init_waitqueue_head(&debug_cfg[i].egress.queue);
      spin_lock_init(&debug_cfg[i].ingress.lock);
      init_waitqueue_head(&debug_cfg[i].ingress.queue);
   }

   dsphal_dir = debugfs_create_dir("dsphal", NULL);
   stats_dir  = debugfs_create_dir("stats", dsphal_dir);

   debugfs_create_file("dsp-stats", S_IRUGO | S_IWUSR, stats_dir, NULL,
                       &debug_dsp_stats_fops);
   debugfs_create_file("dsp-extended-stats", S_IRUGO | S_IWUSR, stats_dir,
                       NULL, &debug_dsp_ext_stats_fops);
   debugfs_create_file("hal-stats", S_IRUGO | S_IWUSR, stats_dir, NULL,
                       &debug_hal_stats_fops);
   debugfs_create_file("enable-extended-stats", S_IRUGO | S_IWUSR, stats_dir,
                       NULL, &debug_enable_extended_fops);
#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
   debugfs_create_file("enable-isr-impairment", S_IRUGO | S_IWUSR, stats_dir,
                       NULL, &debug_enable_isr_impairment_fops);
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

#ifdef __arm__
#if defined(CONFIG_PCM_V2)
   clock_rate_usec = 50;
#else
   clock_rate_usec = 1000;
#endif
#elif defined(__AARCH64EL__)
   asm volatile("MRS %0, CNTFRQ_EL0" : "=r" (clock_rate_usec));
   clock_rate_usec = clock_rate_usec / 1000000;   
#endif

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
   sema_init(&isr_tsk_sched_sem, 0);
   /* create pcm_task and pcm_distrub_task thread */
   debug_imp_task = kthread_run(debug_imp_taskMain, NULL, TASK_NAME);
   if(IS_ERR(debug_imp_task))
   {
      DHLOG_ERR("%s: debug_impairment_task creation failed\n", __FUNCTION__);
      goto err_task_cleanup;
   }
   
   debug_isr_distrub_task = kthread_run(debug_isr_disturbMain, NULL, TASK_NAME_SPIN);
   if(IS_ERR(debug_isr_distrub_task))
   {
      DHLOG_ERR("%s: debug_isr_distrub_task creation failed\n", __FUNCTION__);
      goto err_task_cleanup;
   }
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

   return;

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
err_task_cleanup:
   term_taskMain();
   return;
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */
}

void dh_debug_deinit(void)
{
   struct list_head    *pos;
   struct debug_memcfg *entry;

   debugfs_remove_recursive(dsphal_dir);

list_del:
   list_for_each(pos, &debug_memcfg_head)
   {
      entry = list_entry(pos, struct debug_memcfg, list);
      list_del(&entry->list);
      kfree(entry);
      goto list_del;
   }

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
   term_taskMain();
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */
}

static void debug_time_stats(struct debug_time_ringbuf *start,
                             struct debug_time_ringbuf *end,
                             uint64_t *max, uint64_t *min,
                             uint64_t *avg, unsigned long *stdev)
{
   uint64_t lmax = 0, lmin, lavg = 0, lvar = 0, tmp;
   unsigned long head_start, head_end;
   unsigned int i, count = 0;

   lmin = (uint64_t)-1;
   head_start = atomic_read(&start->head);
   head_end = (end)? atomic_read(&end->head): head_start;

   /* Calculate min/max */
   i = max(head_start, head_end) + 2;
   do {
      if(end)
         tmp = end->time[i] - start->time[i];
      else
         tmp = start->time[i] - start->time[RING_INDEX(i - 1, start->time)];
      tmp &= clock_mask;

      if(tmp > lmax) lmax = tmp;
      if(tmp < lmin) lmin = tmp;
      lavg += tmp;
      count++;

      i = RING_INDEX(i + 1, end->time);
   } while(i != head_end);

   /* Calculate average */
   if(count)
      do_div(lavg, count * clock_rate_usec);

   /* Calculate variance */
   i = max(head_start, head_end) + 2;
   do {
      int64_t diff;

      if(end)
         tmp = end->time[i] - start->time[i];
      else
         tmp = start->time[i] - start->time[RING_INDEX(i - 1, start->time)];
      tmp &= clock_mask;
      do_div(tmp, clock_rate_usec);

      diff = (tmp - lavg) * (tmp - lavg);
      lvar += diff;

      i = RING_INDEX(i + 1, end->time);
   } while(i != head_end);
   if(count)
      do_div(lvar, count * clock_rate_usec);

   do_div(lmax, clock_rate_usec);
   do_div(lmin, clock_rate_usec);
   *max = lmax;
   *min = lmin;
   *avg = lavg;
   *stdev = int_sqrt(lvar);
}

#ifdef BRCM_VOICE_DSPHAL_IMPAIRMENT
/*****************************************************************************
*  FUNCTION:   debug_imp_taskMain
*
*  PURPOSE:    main loop to generate periodic impairment event based on setting
*              rate
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*****************************************************************************/
static int debug_imp_taskMain(void *unused)
{
   static int tmpCounter=0;

   DHLOG_DEBUG("%s:%d Started....\n", __FUNCTION__, __LINE__);

   while (!kthread_should_stop())
   {
      msleep(10);
      if(debug_imp.impairment_enable)
      {
         if (tmpCounter > 0)
         {
            tmpCounter--;
         }
         else
         {
            DHLOG_DEBUG(" wake up isr disturbor \n");
            up(&isr_tsk_sched_sem);
            tmpCounter = debug_imp.impairment_interval;
         }
      }
   }

   DHLOG_DEBUG("%s:%d Exiting kptsk.\n", __FUNCTION__, __LINE__);
   return 0;
}

/*****************************************************************************
*  FUNCTION:   term_taskMain
*
*  PURPOSE:    stop all kernel tasks created for impairment generation
*
*  PARAMETERS: none
*
*  RETURNS:    none
*
*****************************************************************************/
static void term_taskMain(void)
{
   if (debug_imp_task)
   { 
      DHLOG_DEBUG("%s: Terminating pcm_task thread.\n", __FUNCTION__);
      kthread_stop(debug_imp_task);
      debug_imp_task = NULL;
   }
   if (debug_isr_distrub_task)
   { 
      DHLOG_DEBUG("%s: Terminating pcm_distrub_task thread.\n", __FUNCTION__);
      up(&isr_tsk_sched_sem);
      kthread_stop(debug_isr_distrub_task);
      debug_isr_distrub_task = NULL;
   }
}

/*****************************************************************************
*  FUNCTION:   debug_isr_disturbMain
*
*  PURPOSE:    Disturb the PCM by disable iudma irq
*
*  PARAMETERS: none
*
*  RETURNS:    0 on success, error code otherwise
*
*  Note:       disable iudma irq for 8ms, then enable again. assume
*              that isr running at 5ms rate.
*
*****************************************************************************/
static int debug_isr_disturbMain(void *unused)
{
   uint64_t start, end, period;
   DHLOG_DEBUG("%s:%d Started....\n", __FUNCTION__, __LINE__);

   while (!kthread_should_stop())
   {
      down(&isr_tsk_sched_sem);
      start = read_cpu_counter();

      disable_irq( iudma_get_irq_num());
      msleep(8);
      enable_irq( iudma_get_irq_num());

      end = read_cpu_counter();
      period = end - start;
      do_div(period , clock_rate_usec);

      DHLOG_DEBUG("Disturbance period=%llu usec\n", period);
   }

   DHLOG_DEBUG("%s:%d Exiting kptsk.\n", __FUNCTION__, __LINE__);
   return 0;
}
#endif /* BRCM_VOICE_DSPHAL_IMPAIRMENT */

#else /* !CONFIG_DEBUG_FS */

void dh_debug_init(void) { }
void dh_debug_deinit(void) { }
void dh_debug_setup_channel(struct dhchancfg *cfg) { }
void dh_debug_close_channel(struct dhchancfg *cfg) { }
void dh_debug_egress(struct dhchancfg *cfg, char *buf, size_t size) { }
void dh_debug_ingress(struct dhchancfg *cfg, char *buf, size_t size) { }
void dh_debug_bufslip(struct dhchancfg *cfg, enum direction dir) { }
void dh_debug_record_time(struct debug_time_ringbuf *buf) { }
void dh_debug_isr(enum ticksource src) { }
void dh_debug_reg_mem(void *mem, int size, int groupsize, char *namefmt, ...) { }
void dh_debug_unreg_mem(void *mem) { }
#endif
