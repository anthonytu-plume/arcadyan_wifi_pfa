#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#ifndef NLA_TYPE_MASK
#define NLA_TYPE_MASK ~(NLA_F_NESTED | NLA_F_NET_BYTEORDER)
#endif
#include <linux/rtnetlink.h>
#include <linux/pkt_sched.h>
#include <linux/gen_stats.h>
#include <net/if.h>
#include <errno.h>

#include "os_defs.h"
#include "tmctl_api.h"
#include "tmctl_tc_commands.h"
#include "tmctl_tc_netlink.h"

static int addattr_l(struct nlmsghdr *n, int maxlen, int type, const void *data, int alen)
{
   int len = RTA_LENGTH(alen);
   struct rtattr *rta;

   if (NLMSG_ALIGN(n->nlmsg_len) + RTA_ALIGN(len) > maxlen) {
      tmctl_error("addattr_l ERROR: message exceeded bound of %d", maxlen);
      return -1;
   }
   rta = (struct rtattr *)(((char *)n) + NLMSG_ALIGN(n->nlmsg_len));
   rta->rta_type = type;
   rta->rta_len = len;
   if (alen)
      memcpy(RTA_DATA(rta), data, alen);
   n->nlmsg_len = NLMSG_ALIGN(n->nlmsg_len) + RTA_ALIGN(len);
   return 0;
}

static struct rtattr *addattr_nest(struct nlmsghdr *n, int maxlen, int type)
{
   struct rtattr *nest = (struct rtattr *)(((char *)n) + NLMSG_ALIGN(n->nlmsg_len));

   addattr_l(n, maxlen, type, NULL, 0);
   return nest;
}

static int addattr_nest_end(struct nlmsghdr *n, struct rtattr *nest)
{
   nest->rta_len = (char *)n + NLMSG_ALIGN(n->nlmsg_len) - (char *)nest;
   return n->nlmsg_len;
}

static double my_pow(double base, int exp) {
   double res = 1.0;
   while (exp > 0) {
      if (exp % 2 == 1) res *= base;
      base *= base;
      exp /= 2;
   }
   return res;
}

static double get_tick_in_usec(void)
{
   static double tick_in_usec = 0;
   if (tick_in_usec == 0) {
      FILE *fp = fopen("/proc/net/psched", "r");
      uint32_t t2us, us2t, clock_res, t2c;
      if (fp) {
         if (fscanf(fp, "%08x %08x %08x %08x", &t2us, &us2t, &clock_res, &t2c) == 4) {
            tick_in_usec = (double)t2us / us2t;
         }
         fclose(fp);
      }
      if (tick_in_usec == 0) tick_in_usec = 1.0;
   }
   return tick_in_usec;
}

/* The offloaded burst the kernel derives from an HTB class's buffer:
 * buffer * PSCHED_TICKS2NS(1) * rate / NSEC_PER_SEC, at ceil when rate is 0. */
static int tc_calc_htb_burst_bytes(unsigned int buffer, uint64_t rate64, uint64_t ceil64)
{
   uint64_t rate = rate64 ? rate64 : ceil64;
   uint64_t ns_per_tick = (uint64_t)(1000.0 / get_tick_in_usec() + 0.5);
   uint64_t bytes = (uint64_t)buffer * ns_per_tick * rate / 1000000000ULL;

   return (bytes > 0x7FFFFFFF) ? 0x7FFFFFFF : (int)bytes;
}

/* The inverse: the smallest buffer, in ticks, that tc_calc_htb_burst_bytes()
 * turns back into at least bytes at rate. It rounds up because the kernel rounds
 * down; truncating here as well lost a byte or more on every load/rebuild round,
 * where the round-up reproduces the same buffer. */
static unsigned int tc_calc_htb_buffer_ticks(unsigned int bytes, uint64_t rate)
{
   uint64_t ns_per_tick = (uint64_t)(1000.0 / get_tick_in_usec() + 0.5);
   uint64_t den = ns_per_tick * rate;
   uint64_t ticks;

   if (den == 0)
      return 0;
   ticks = ((uint64_t)bytes * 1000000000ULL + den - 1) / den;
   return (ticks > UINT32_MAX) ? UINT32_MAX : (unsigned int)ticks;
}

static double tc_calc_xmittime(uint64_t rate, unsigned int size)
{
   return 1000000.0 * ((double)size / (double)rate);
}

static int tc_red_eval_P(unsigned int qmin, unsigned int qmax, double prob)
{
   int i = qmax - qmin;
   if (!i) return 0;
   if (i < 0) return -1;
   prob /= i;
   for (i = 0; i < 32; i++) {
      if (prob > 1.0) break;
      prob *= 2;
   }
   if (i >= 32) return -1;
   return i;
}

static int tc_red_eval_ewma(unsigned int qmin, unsigned int burst, unsigned int avpkt)
{
   int wlog = 1;
   double W = 0.5;
   double a = (double)burst + 1.0 - (double)qmin/avpkt;
   if (a < 1.0) return -1;
   for (wlog = 1; wlog < 32; wlog++, W /= 2) {
      if (a <= (1.0 - my_pow(1.0 - W, burst))/W)
         return wlog;
   }
   return -1;
}

/* The kernel holds qth << Wlog in 32 bits, and red_check_params() rejects a Wlog
 * that would overflow it. The thresholds are bytes, so a queue of several MB with
 * a wide min..max span gets a weight from tc_red_eval_ewma() that does not fit.
 * The offload ignores Wlog - only min, max and max_P reach RDPA - so cap it at the
 * largest value the kernel accepts. A failed evaluation (-1) is passed on as is. */
static int tc_red_wlog(unsigned int qmin, unsigned int qmax, unsigned int burst, unsigned int avpkt)
{
   int wlog = tc_red_eval_ewma(qmin, burst, avpkt);
   int fls_max = qmax ? 32 - __builtin_clz(qmax) : 0;

   if (wlog > 31 - fls_max)
      wlog = 31 - fls_max;
   return wlog;
}

static int tc_red_eval_idle_damping(int Wlog, unsigned int avpkt, unsigned int bps, uint8_t *sbuf)
{
   double xmit_time = tc_calc_xmittime(bps, avpkt);
   double lW = (1.0 / (1<<Wlog)) / xmit_time;
   double maxtime = 31.0 / lW;
   int clog;
   int i;
   for (clog = 0; clog < 32; clog++) {
      if (maxtime / (1<<clog) < 512.0)
         break;
   }
   if (clog >= 32) return -1;
   sbuf[0] = 0;
   for (i = 1; i < 255; i++) {
      sbuf[i] = (i << clog) * lW;
      if (sbuf[i] > 31) sbuf[i] = 31;
   }
   sbuf[255] = 31;
   return clog;
}

/* Equivalent to: tc -force -batch - */
int tc_netlink_batch_run(struct tc_command *cmds, int count) {
   int fd;
   struct sockaddr_nl sa;
   int i;
   int ret = 0;

   if (count == 0)
       return 0;

   memset(&sa, 0, sizeof(sa));
   sa.nl_family = AF_NETLINK;

   fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
   if (fd < 0) {
       tmctl_error("socket(AF_NETLINK) failed");
       return -1;
   }

   if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
       tmctl_error("bind(AF_NETLINK) failed");
       close(fd);
       return -1;
   }

   for (i = 0; i < count; i++) {
       struct tc_command *cmd = &cmds[i];
       struct {
           struct nlmsghdr n;
           struct tcmsg t;
           char buf[4096];
       } req;
       struct rtattr *opts;
       const char *kind = "";

       memset(&req, 0, sizeof(req));
       req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
       req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_ACK;
       req.n.nlmsg_seq = i + 1;

       if (cmd->act == TC_ACT_ADD) {
           req.n.nlmsg_flags |= NLM_F_EXCL | NLM_F_CREATE;
       } else if (cmd->act == TC_ACT_CHANGE) {
           req.n.nlmsg_flags |= NLM_F_REPLACE;
       }

       /* Equivalent to: tc qdisc/class add/change/del dev <dev> parent <parent> handle <handle> */
       if (cmd->is_qdisc) {
           req.n.nlmsg_type = (cmd->act == TC_ACT_DEL) ? RTM_DELQDISC : RTM_NEWQDISC;
       } else {
           req.n.nlmsg_type = (cmd->act == TC_ACT_DEL) ? RTM_DELTCLASS : RTM_NEWTCLASS;
       }

       req.t.tcm_family = AF_UNSPEC;
       req.t.tcm_ifindex = if_nametoindex(cmd->dev);
       req.t.tcm_parent = cmd->parent;
       req.t.tcm_handle = cmd->handle;

       if (cmd->act == TC_ACT_DEL) {
           tmctl_debug("tc_netlink_batch_run [%d/%d]: DEL %s dev=%s parent=%x handle=%x type=%d", 
                       i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle, cmd->type);
       } else {
           if (cmd->type == TC_TYPE_HTB) {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=HTB rate=%d kbps ceil=%d kbps burst=%d cburst=%d offload=%d", 
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle, 
                           cmd->u.htb.rate_kbit, cmd->u.htb.ceil_kbit, cmd->u.htb.burst_bytes, cmd->u.htb.cburst_bytes, cmd->u.htb.is_offload);
           } else if (cmd->type == TC_TYPE_ETS) {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=ETS strict=%d quanta_len=%d priomap_len=%d", 
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle,
                           cmd->u.ets.strict_q_num, cmd->u.ets.quanta_len, cmd->u.ets.priomap_len);
               for (int k=0; k<cmd->u.ets.quanta_len; k++) {
                   tmctl_debug("   ETS quanta[%d]=%d", k, cmd->u.ets.quanta[k]);
               }
               for (int k=0; k<cmd->u.ets.priomap_len; k++) {
                   tmctl_debug("   ETS priomap[%d]=%d", k, cmd->u.ets.priomap[k]);
               }
           } else if (cmd->type == TC_TYPE_RED) {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=RED limit=%d min=%u max=%u avpkt=%d", 
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle,
                           cmd->u.red.limit, cmd->u.red.min, cmd->u.red.max, cmd->u.red.avpkt);
           } else if (cmd->type == TC_TYPE_GRED) {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=GRED is_setup=%d vqs=%d default_vq=%d vq=%d limit=%d min=%u max=%u avpkt=%d", 
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle,
                           cmd->u.gred.is_setup, cmd->u.gred.vqs, cmd->u.gred.default_vq, cmd->u.gred.vq, cmd->u.gred.limit, cmd->u.gred.min, cmd->u.gred.max, cmd->u.gred.avpkt);
           } else if (cmd->type == TC_TYPE_PIE) {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=PIE",
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle);
           } else {
               tmctl_debug("tc_netlink_batch_run [%d/%d]: ADD/CHG %s dev=%s parent=%x handle=%x type=%d", 
                           i+1, count, cmd->is_qdisc ? "qdisc" : "class", cmd->dev, cmd->parent, cmd->handle, cmd->type);
           }
       }

       if (cmd->act != TC_ACT_DEL) {
           switch (cmd->type) {
               case TC_TYPE_HTB: kind = "htb"; break;
               case TC_TYPE_ETS: kind = "ets"; break;
               case TC_TYPE_RED: kind = "red"; break;
               case TC_TYPE_GRED: kind = "gred"; break;
               case TC_TYPE_PIE: kind = "pie"; break; /* Equivalent to: tc qdisc ... pie */
               case TC_TYPE_PON: kind = "pon"; break; /* Equivalent to: tc qdisc ... pon */
               default: break;
           }
           addattr_l(&req.n, sizeof(req), TCA_KIND, kind, strlen(kind) + 1);

           opts = addattr_nest(&req.n, sizeof(req), TCA_OPTIONS | NLA_F_NESTED);

           if (cmd->type == TC_TYPE_HTB) {
               if (cmd->u.htb.is_offload) {
                   /* Equivalent to: tc qdisc ... htb offload */
                   struct tc_htb_glob opt;
                   uint32_t direct_qlen = 0;

                   memset(&opt, 0, sizeof(opt));
                   opt.version = 3;
                   opt.rate2quantum = 10;

                   addattr_l(&req.n, sizeof(req), TCA_HTB_INIT, &opt, sizeof(opt));
                   addattr_l(&req.n, sizeof(req), TCA_HTB_DIRECT_QLEN, &direct_qlen, sizeof(direct_qlen));
                   addattr_l(&req.n, sizeof(req), TCA_HTB_OFFLOAD, NULL, 0);
               } else {
                   /* Equivalent to: tc class ... htb rate <rate_kbit>kbit ceil <ceil_kbit>kbit */
                   struct tc_htb_opt hopt;
                   uint32_t rtab[256];
                   uint32_t ctab[256];
                   uint64_t rate64 = (uint64_t)cmd->u.htb.rate_kbit * 1000 / 8;
                   uint64_t ceil64 = (uint64_t)cmd->u.htb.ceil_kbit * 1000 / 8;

                   memset(&hopt, 0, sizeof(hopt));
                   memset(rtab, 0, sizeof(rtab));
                   memset(ctab, 0, sizeof(ctab));

                   hopt.rate.cell_log = 3;
                   hopt.rate.cell_align = -1;
                   hopt.rate.linklayer = 1; /* TC_LINKLAYER_ETHERNET */
                   hopt.rate.rate = (rate64 > 0xFFFFFFFF) ? 0xFFFFFFFF : (uint32_t)rate64;
                   {
                       int j;
                       uint32_t bps = hopt.rate.rate ? hopt.rate.rate : 1;
                       for (j = 0; j < 256; j++) {
                           rtab[j] = (uint32_t)(1000000.0 * ((double)(j << 3) / (double)bps));
                       }
                   }

                   hopt.ceil.cell_log = 3;
                   hopt.ceil.cell_align = -1;
                   hopt.ceil.linklayer = 1; /* TC_LINKLAYER_ETHERNET */
                   hopt.ceil.rate = (ceil64 > 0xFFFFFFFF) ? 0xFFFFFFFF : (uint32_t)ceil64;
                   {
                       int j;
                       uint32_t bps = hopt.ceil.rate ? hopt.ceil.rate : 1;
                       for (j = 0; j < 256; j++) {
                           ctab[j] = (uint32_t)(1000000.0 * ((double)(j << 3) / (double)bps));
                       }
                   }

                   int burst = cmd->u.htb.burst_bytes;
                   int cburst = cmd->u.htb.cburst_bytes;
                   /* The kernel turns buffer back into the offloaded burst at
                    * rate, or at ceil when rate is 0, and the driver hands that
                    * to the RDPA rate limiter unchanged; the class is offloaded,
                    * so buffer feeds nothing else.
                    *
                    * No burst from the caller goes out as buffer 0, so RDPA gets
                    * burst_size 0 and sizes the bucket from the rates itself -
                    * what the runner backend asks for. The default synthesized
                    * here before was sized at rate, so a small minrate under a
                    * large ceil capped the shaper below the ceil: a 10 Mbit
                    * minrate under a 10 Gbit ceil came out as a 6535 byte bucket
                    * that held a 10G LAN queue near 8 Gbit. */
                   uint64_t burst_rate64 = rate64 ? rate64 : ceil64;

                   hopt.buffer = burst > 0 ? tc_calc_htb_buffer_ticks(burst, burst_rate64) : 0;
                   hopt.cbuffer = cburst > 0 ? tc_calc_htb_buffer_ticks(cburst, ceil64) : 0;

                   addattr_l(&req.n, sizeof(req), TCA_HTB_PARMS, &hopt, sizeof(hopt));
                   addattr_l(&req.n, sizeof(req), TCA_HTB_RTAB, rtab, sizeof(rtab));
                   addattr_l(&req.n, sizeof(req), TCA_HTB_CTAB, ctab, sizeof(ctab));
                   if (rate64 >= 0xFFFFFFFF)
                       addattr_l(&req.n, sizeof(req), TCA_HTB_RATE64, &rate64, sizeof(rate64));
                   if (ceil64 >= 0xFFFFFFFF)
                       addattr_l(&req.n, sizeof(req), TCA_HTB_CEIL64, &ceil64, sizeof(ceil64));
               }
           } else if (cmd->type == TC_TYPE_ETS) {
               /* Equivalent to: tc qdisc ... ets strict <strict_q_num> quanta <quanta[0]> ... priomap <priomap[0]> ... */
               uint8_t nbands = cmd->u.ets.strict_q_num + cmd->u.ets.quanta_len;
               uint8_t nstrict = cmd->u.ets.strict_q_num;
               int j;
               
               addattr_l(&req.n, sizeof(req), TCA_ETS_NBANDS, &nbands, sizeof(nbands));
               addattr_l(&req.n, sizeof(req), TCA_ETS_NSTRICT, &nstrict, sizeof(nstrict));
               
               if (cmd->u.ets.quanta_len > 0) {
                   struct rtattr *qnest = addattr_nest(&req.n, sizeof(req), TCA_ETS_QUANTA | NLA_F_NESTED);
                   for (j = 0; j < cmd->u.ets.quanta_len; j++) {
                       uint32_t quantum = cmd->u.ets.quanta[j];
                       addattr_l(&req.n, sizeof(req), TCA_ETS_QUANTA_BAND, &quantum, sizeof(quantum));
                   }
                   addattr_nest_end(&req.n, qnest);
               }
               
               if (cmd->u.ets.priomap_len > 0) {
                   struct rtattr *pnest = addattr_nest(&req.n, sizeof(req), TCA_ETS_PRIOMAP | NLA_F_NESTED);
                   for (j = 0; j < cmd->u.ets.priomap_len; j++) {
                       uint8_t band = cmd->u.ets.priomap[j];
                       addattr_l(&req.n, sizeof(req), TCA_ETS_PRIOMAP_BAND, &band, sizeof(band));
                   }
                   addattr_nest_end(&req.n, pnest);
               }
           } else if (cmd->type == TC_TYPE_RED) {
               /* Equivalent to: tc qdisc ... red limit <limit> min <min> max <max> avpkt <avpkt> */
               struct tc_red_qopt ropt;
               uint8_t sbuf[256];
               uint32_t burst = (2 * cmd->u.red.min + cmd->u.red.max) / (3 * cmd->u.red.avpkt);
               uint32_t max_P = (uint32_t)(0.02 * 0xFFFFFFFF);
               
               if (burst == 0) burst = 1;
               
               memset(&ropt, 0, sizeof(ropt));
               ropt.limit = cmd->u.red.limit;
               ropt.qth_min = cmd->u.red.min;
               ropt.qth_max = cmd->u.red.max;
               ropt.Wlog = tc_red_wlog(cmd->u.red.min, cmd->u.red.max, burst, cmd->u.red.avpkt);
               ropt.Plog = tc_red_eval_P(cmd->u.red.min, cmd->u.red.max, 0.02);
               ropt.Scell_log = tc_red_eval_idle_damping(ropt.Wlog, cmd->u.red.avpkt, 1000000000/8, sbuf);
               ropt.flags = 0;
               
               addattr_l(&req.n, sizeof(req), TCA_RED_PARMS, &ropt, sizeof(ropt));
               addattr_l(&req.n, sizeof(req), TCA_RED_STAB, sbuf, sizeof(sbuf));
               addattr_l(&req.n, sizeof(req), TCA_RED_MAX_P, &max_P, sizeof(max_P));
           } else if (cmd->type == TC_TYPE_GRED) {
               if (cmd->u.gred.is_setup) {
                   /* Equivalent to: tc qdisc ... gred setup vqs <vqs> default <default_vq> */
                   struct tc_gred_sopt sopt;
                   memset(&sopt, 0, sizeof(sopt));
                   sopt.DPs = cmd->u.gred.vqs;
                   sopt.def_DP = cmd->u.gred.default_vq;
                   addattr_l(&req.n, sizeof(req), TCA_GRED_DPS, &sopt, sizeof(sopt));
               } else {
                   /* Equivalent to: tc qdisc ... gred vq <vq> limit <limit> min <min> max <max> avpkt <avpkt> */
                   struct tc_gred_qopt qopt;
                   uint8_t sbuf[256];
                   uint32_t burst = (2 * cmd->u.gred.min + cmd->u.gred.max) / (3 * cmd->u.gred.avpkt);
                   uint32_t max_P = (uint32_t)(0.02 * 0xFFFFFFFF);
                   
                   if (burst == 0) burst = 1;
                   
                   memset(&qopt, 0, sizeof(qopt));
                   qopt.DP = cmd->u.gred.vq;
                   qopt.limit = cmd->u.gred.limit;
                   qopt.qth_min = cmd->u.gred.min;
                   qopt.qth_max = cmd->u.gred.max;
                   qopt.Wlog = tc_red_wlog(cmd->u.gred.min, cmd->u.gred.max, burst, cmd->u.gred.avpkt);
                   qopt.Plog = tc_red_eval_P(cmd->u.gred.min, cmd->u.gred.max, 0.02);
                   qopt.Scell_log = tc_red_eval_idle_damping(qopt.Wlog, cmd->u.gred.avpkt, 1000000000/8, sbuf);
                   
                   addattr_l(&req.n, sizeof(req), TCA_GRED_PARMS, &qopt, sizeof(qopt));
                   addattr_l(&req.n, sizeof(req), TCA_GRED_STAB, sbuf, sizeof(sbuf));
                   addattr_l(&req.n, sizeof(req), TCA_GRED_MAX_P, &max_P, sizeof(max_P));
               }
           }

           addattr_nest_end(&req.n, opts);
       }

       if (send(fd, &req.n, req.n.nlmsg_len, 0) < 0) {
           tmctl_error("send(AF_NETLINK) failed");
           ret = -1;
           break;
       }

       {
           struct {
               struct nlmsghdr n;
               struct nlmsgerr e;
               char buf[256];
           } ack;
           int len = recv(fd, &ack, sizeof(ack), 0);
           if (len < 0) {
               tmctl_error("recv(AF_NETLINK) failed");
               ret = -1;
               break;
           }
           if (ack.n.nlmsg_type == NLMSG_ERROR) {
               if (ack.e.error != 0) {
                   if (cmd->act == TC_ACT_DEL && (ack.e.error == -ENOENT || ack.e.error == -EINVAL)) {
                       /* Ignore ENOENT and EINVAL on delete, similar to tc -force */
                       continue;
                   }
                   if (cmd->act == TC_ACT_CHANGE && ack.e.error == -ENOENT) {
                       /* Suppress error print on change fallback, but still fail */
                       ret = -1;
                       break;
                   }
                   tmctl_error("netlink error on cmd %d (type=%d, act=%d, qdisc=%d, parent=%x, handle=%x): %s",
                               i, cmd->type, cmd->act, cmd->is_qdisc, cmd->parent, cmd->handle,
                               strerror(-ack.e.error));
                   ret = -1;
                   break;
               }
           }
       }
   }

   close(fd);
   return ret;
}

/* Equivalent to: tc -json qdisc show dev <ifname> */
int tc_netlink_has_root(const char *ifname, const char *root_handle,
                        const char *root_kind)
{
   int fd;
   struct sockaddr_nl sa;
   struct {
       struct nlmsghdr n;
       struct tcmsg t;
   } req;
   char *buf = malloc(131072);
   if (!buf) { free(buf); return -1; }
   struct iovec iov = { buf, 131072 };
   struct sockaddr_nl nladdr;
   struct msghdr msg = {
       .msg_name = &nladdr,
       .msg_namelen = sizeof(nladdr),
       .msg_iov = &iov,
       .msg_iovlen = 1,
   };
   int ifindex;
   int target = -1;
   int major, minor;
   int found = 0;

   if (!ifname || !root_handle || !root_kind)
       { free(buf); return -1; }

   if (sscanf(root_handle, "%x:%x", &major, &minor) == 2)
       target = (major << 16) | minor;
   else if (sscanf(root_handle, "%x:", &major) == 1)
       target = major << 16;
   else {
       free(buf); return -1;
   }

   ifindex = if_nametoindex(ifname);
   if (ifindex == 0)
       { free(buf); return -1; }

   fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
   if (fd < 0)
       { free(buf); return -1; }

   memset(&sa, 0, sizeof(sa));
   sa.nl_family = AF_NETLINK;
   if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   memset(&req, 0, sizeof(req));
   req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
   req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
   req.n.nlmsg_type = RTM_GETQDISC;
   req.t.tcm_family = AF_UNSPEC;
   req.t.tcm_ifindex = ifindex;

   if (send(fd, &req.n, req.n.nlmsg_len, 0) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   while (!found) {
       int status = recvmsg(fd, &msg, 0);
       struct nlmsghdr *h;

       if (status < 0) {
           if (errno == EINTR || errno == EAGAIN)
               continue;
           found = -1;
           break;
       }
       if (status == 0) {
           found = -1;
           break;
       }

       for (h = (struct nlmsghdr *)buf; NLMSG_OK(h, status); h = NLMSG_NEXT(h, status)) {
           if (h->nlmsg_type == NLMSG_ERROR) {
               found = -1;
               goto out;
           }
           if (h->nlmsg_type == NLMSG_DONE)
               goto out;
           if (h->nlmsg_type == RTM_NEWQDISC) {
               struct tcmsg *t = NLMSG_DATA(h);
               if (t->tcm_ifindex == ifindex && t->tcm_parent == TC_H_ROOT &&
                   t->tcm_handle != 0) {
                   struct rtattr *rta = TCA_RTA(t);
                   int attrlen = TCA_PAYLOAD(h);

                   found = -EEXIST;
                   for (; RTA_OK(rta, attrlen); rta = RTA_NEXT(rta, attrlen)) {
                       if ((rta->rta_type & NLA_TYPE_MASK) == TCA_KIND &&
                           (int)t->tcm_handle == target &&
                           RTA_PAYLOAD(rta) == strlen(root_kind) + 1 &&
                           memcmp(RTA_DATA(rta), root_kind, strlen(root_kind) + 1) == 0) {
                           found = 1;
                           break;
                       }
                   }
                   goto out;
               }
           }
       }
   }

out:
   close(fd);
   { free(buf); return found; }
}


/* Equivalent to: tc -s -j class show dev <ifname> classid <classid_maj>:<classid_min> */
int tc_netlink_get_stats(const char *ifname, uint32_t classid_maj, uint32_t classid_min
                     , tmctl_queueStats_t *stats_p)
{
   int fd;
   struct sockaddr_nl sa;
   struct {
       struct nlmsghdr n;
       struct tcmsg t;
   } req;
   char *buf = malloc(131072);
   if (!buf) { free(buf); return -1; }
   struct iovec iov = { buf, 131072 };
   struct sockaddr_nl nladdr;
   struct msghdr msg = {
       .msg_name = &nladdr,
       .msg_namelen = sizeof(nladdr),
       .msg_iov = &iov,
       .msg_iovlen = 1,
   };
   int ifindex;
   int target;
   int found = 0;

   if (!ifname || !stats_p)
       { free(buf); return -1; }

   target = (classid_maj << 16) | classid_min;

   ifindex = if_nametoindex(ifname);
   if (ifindex == 0)
       { free(buf); return -1; }

   fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
   if (fd < 0)
       { free(buf); return -1; }

   memset(&sa, 0, sizeof(sa));
   sa.nl_family = AF_NETLINK;
   if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   memset(&req, 0, sizeof(req));
   req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
   req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
   req.n.nlmsg_type = RTM_GETTCLASS;
   req.t.tcm_family = AF_UNSPEC;
   req.t.tcm_ifindex = ifindex;

   if (send(fd, &req.n, req.n.nlmsg_len, 0) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   memset(stats_p, 0, sizeof(*stats_p));

   while (!found) {
       int status = recvmsg(fd, &msg, 0);
       struct nlmsghdr *h;

       if (status < 0) {
           if (errno == EINTR || errno == EAGAIN)
               continue;
           break;
       }
       if (status == 0)
           break;

       for (h = (struct nlmsghdr *)buf; NLMSG_OK(h, status); h = NLMSG_NEXT(h, status)) {
           if (h->nlmsg_type == NLMSG_DONE || h->nlmsg_type == NLMSG_ERROR)
               goto out;
           if (h->nlmsg_type == RTM_NEWTCLASS) {
               struct tcmsg *t = NLMSG_DATA(h);
               if (t->tcm_ifindex == ifindex && (int)t->tcm_handle == target) {
                   struct rtattr *tb[TCA_MAX + 1];
                   struct rtattr *rta = TCA_RTA(t);
                   int len = h->nlmsg_len - NLMSG_LENGTH(sizeof(struct tcmsg));
                   
                   memset(tb, 0, sizeof(tb));
                   while (RTA_OK(rta, len)) {
                       if ((rta->rta_type & NLA_TYPE_MASK) <= TCA_MAX)
                           tb[rta->rta_type & NLA_TYPE_MASK] = rta;
                       rta = RTA_NEXT(rta, len);
                   }

                   if (tb[TCA_STATS2]) {
                       struct rtattr *stb[TCA_STATS_MAX + 1];
                       struct rtattr *srta = RTA_DATA(tb[TCA_STATS2]);
                       int slen = RTA_PAYLOAD(tb[TCA_STATS2]);
                       
                       memset(stb, 0, sizeof(stb));
                       while (RTA_OK(srta, slen)) {
                           if ((srta->rta_type & NLA_TYPE_MASK) <= TCA_STATS_MAX)
                               stb[srta->rta_type & NLA_TYPE_MASK] = srta;
                           srta = RTA_NEXT(srta, slen);
                       }
                       
                       if (stb[TCA_STATS_BASIC]) {
                           struct gnet_stats_basic *b = RTA_DATA(stb[TCA_STATS_BASIC]);
                           stats_p->txPackets = b->packets;
                           stats_p->txBytes = (uint32_t)b->bytes;
                       }
                       if (stb[TCA_STATS_QUEUE]) {
                           int qlen = RTA_PAYLOAD(stb[TCA_STATS_QUEUE]);
                           if (qlen >= 28) {
                               struct tmctl_gnet_stats_queue_bcm {
                                   uint32_t qlen;
                                   uint32_t backlog;
                                   uint64_t drops_bytes;
                                   uint32_t drops;
                                   uint32_t requeues;
                                   uint32_t overlimits;
                               } *q = RTA_DATA(stb[TCA_STATS_QUEUE]);
                               stats_p->droppedPackets = q->drops;
                               stats_p->droppedBytes = (uint32_t)q->drops_bytes;
                           } else {
                               struct tmctl_gnet_stats_queue_std {
                                   uint32_t qlen;
                                   uint32_t backlog;
                                   uint32_t drops;
                                   uint32_t requeues;
                                   uint32_t overlimits;
                               } *q = RTA_DATA(stb[TCA_STATS_QUEUE]);
                               stats_p->droppedPackets = q->drops;
                               stats_p->droppedBytes = 0;
                           }
                       }
                   } else if (tb[TCA_STATS]) {
                       struct tc_stats *s = RTA_DATA(tb[TCA_STATS]);
                       stats_p->txPackets = s->packets;
                       stats_p->txBytes = (uint32_t)s->bytes;
                       stats_p->droppedPackets = s->drops;
                       stats_p->droppedBytes = 0;
                   }
                   
                   found = 1;
                   break;
               }
           }
       }
   }

out:
   close(fd);
   { free(buf); return found ? 0 : -1; }
}

/* Equivalent to: echo -e "qdisc show dev <ifname>\nclass show dev <ifname>\n" | tc -force -json -batch -
 *
 * Serves both PON tconts/LLIDs and plain ETH ports; see
 * tc_netlink_config_load() above for the latter. gpon_idx selects the handle
 * block being matched, and is the only thing that varies apart from where the
 * port shaper lives - see the comment on that branch below. */
int tc_netlink_gpon_config_load(const char *ifname, int gpon_idx, tc_queueInfo_t *qinfo, int *qnum, tc_portShaper_t *port_shaper)
{
   int fd;
   struct sockaddr_nl sa;
   struct {
       struct nlmsghdr n;
       struct tcmsg t;
   } req;
   char *buf = malloc(131072);
   if (!buf) { free(buf); return -1; }
   struct iovec iov = { buf, 131072 };
   struct sockaddr_nl nladdr;
   struct msghdr msg = {
       .msg_name = &nladdr,
       .msg_namelen = sizeof(nladdr),
       .msg_iov = &iov,
       .msg_iovlen = 1,
   };
   int ifindex;
   int i;
   int us_sq_owner = -1;

   *qnum = 0;
   memset(qinfo, 0, sizeof(tc_queueInfo_t) * TC_MAX_QUEUES);
   if (port_shaper) {
       port_shaper->rate = 0;
       port_shaper->ceil = 0;
       port_shaper->burst = 0;
   }

   if (!ifname)
       { free(buf); return -1; }

   ifindex = if_nametoindex(ifname);
   if (ifindex == 0)
       { free(buf); return -1; }

   fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
   if (fd < 0)
       { free(buf); return -1; }

   memset(&sa, 0, sizeof(sa));
   sa.nl_family = AF_NETLINK;
   if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   /* Dump qdiscs */
   memset(&req, 0, sizeof(req));
   req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
   req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
   req.n.nlmsg_type = RTM_GETQDISC;
   req.t.tcm_family = AF_UNSPEC;
   req.t.tcm_ifindex = ifindex;

   if (send(fd, &req.n, req.n.nlmsg_len, 0) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   while (1) {
       int status = recvmsg(fd, &msg, 0);
       struct nlmsghdr *h;

       if (status < 0) {
           if (errno == EINTR || errno == EAGAIN)
               continue;
           break;
       }
       if (status == 0)
           break;

       int done = 0;
       for (h = (struct nlmsghdr *)buf; NLMSG_OK(h, status); h = NLMSG_NEXT(h, status)) {
           if (h->nlmsg_type == NLMSG_DONE || h->nlmsg_type == NLMSG_ERROR) {
               done = 1;
               break;
           }
           if (h->nlmsg_type == RTM_NEWQDISC) {
               struct tcmsg *t = NLMSG_DATA(h);
               if (t->tcm_ifindex == ifindex) {
                   struct rtattr *tb[TCA_MAX + 1];
                   struct rtattr *rta = TCA_RTA(t);
                   int len = h->nlmsg_len - NLMSG_LENGTH(sizeof(struct tcmsg));
                   
                   memset(tb, 0, sizeof(tb));
                   while (RTA_OK(rta, len)) {
                       if ((rta->rta_type & NLA_TYPE_MASK) <= TCA_MAX)
                           tb[rta->rta_type & NLA_TYPE_MASK] = rta;
                       rta = RTA_NEXT(rta, len);
                   }

                   if (tb[TCA_KIND]) {
                       const char *kind = RTA_DATA(tb[TCA_KIND]);
                       if (!strcmp(kind, "ets") &&
                           t->tcm_handle == tc_handle_get_us_sq(gpon_idx)) {
                           for (i = 0; i < TC_MAX_QUEUES; i++) {
                               if (t->tcm_parent ==
                                   (tc_handle_get_us_sq_parent(i, gpon_idx) | 1)) {
                                   us_sq_owner = i;
                                   break;
                               }
                           }
                       }
                       if (strcmp(kind, "ets") == 0 && tb[TCA_OPTIONS] && t->tcm_handle == tc_handle_get_ets_qdisc(gpon_idx)) {
                           struct rtattr *opt = tb[TCA_OPTIONS];
                           struct rtattr *etb[TCA_ETS_MAX + 1];
                           int optlen = RTA_PAYLOAD(opt);
                           struct rtattr *erta = RTA_DATA(opt);
                           
                           memset(etb, 0, sizeof(etb));
                           while (RTA_OK(erta, optlen)) {
                               if ((erta->rta_type & NLA_TYPE_MASK) <= TCA_ETS_MAX)
                                   etb[erta->rta_type & NLA_TYPE_MASK] = erta;
                               erta = RTA_NEXT(erta, optlen);
                           }
                           
                           uint8_t nstrict = 0;
                           if (etb[TCA_ETS_NSTRICT])
                               nstrict = *(uint8_t *)RTA_DATA(etb[TCA_ETS_NSTRICT]);
                               
                           for (i = 0; i < (int)nstrict && i < TC_MAX_QUEUES; i++) {
                               qinfo[i].qid = i;
                               qinfo[i].schedMode = TMCTL_SCHED_SP;
                               tc_qsize_get(ifname, i, &qinfo[i].qsize, gpon_idx);
                           }
                           
                           int wrr_count = 0;
                           if (etb[TCA_ETS_QUANTA]) {
                               struct rtattr *qopt = etb[TCA_ETS_QUANTA];
                               int qlen = RTA_PAYLOAD(qopt);
                               struct rtattr *qrta = RTA_DATA(qopt);
                               
                               while (RTA_OK(qrta, qlen)) {
                                   if ((qrta->rta_type & NLA_TYPE_MASK) == TCA_ETS_QUANTA_BAND) {
                                       int qid = nstrict + wrr_count;
                                       if (qid < TC_MAX_QUEUES) {
                                           qinfo[qid].qid = qid;
                                           qinfo[qid].schedMode = TMCTL_SCHED_WRR;
                                           qinfo[qid].weight = *(uint32_t *)RTA_DATA(qrta);
                                           tc_qsize_get(ifname, qid, &qinfo[qid].qsize, gpon_idx);
                                       }
                                       wrr_count++;
                                   }
                                   qrta = RTA_NEXT(qrta, qlen);
                               }
                           }
                           
                           if (etb[TCA_ETS_PRIOMAP]) {
                               struct rtattr *popt = etb[TCA_ETS_PRIOMAP];
                               int plen = RTA_PAYLOAD(popt);
                               struct rtattr *prta = RTA_DATA(popt);
                               int prio = 0;
                               
                               while (RTA_OK(prta, plen) && prio < 16) {
                                   if ((prta->rta_type & NLA_TYPE_MASK) == TCA_ETS_PRIOMAP_BAND) {
                                       uint8_t band = *(uint8_t *)RTA_DATA(prta);
                                       if (band < TC_MAX_QUEUES) {
                                           qinfo[band].priority = prio;
                                       }
                                       prio++;
                                   }
                                   prta = RTA_NEXT(prta, plen);
                               }
                           }
                           
                           *qnum = nstrict + wrr_count;
                           if (*qnum > TC_MAX_QUEUES) *qnum = TC_MAX_QUEUES;
                       } else if (strcmp(kind, "red") == 0 && tb[TCA_OPTIONS]) {
                           struct rtattr *opt = tb[TCA_OPTIONS];
                           struct rtattr *rtb[TCA_RED_MAX + 1];
                           int optlen = RTA_PAYLOAD(opt);
                           struct rtattr *rrta = RTA_DATA(opt);
                           
                           memset(rtb, 0, sizeof(rtb));
                           while (RTA_OK(rrta, optlen)) {
                               if ((rrta->rta_type & NLA_TYPE_MASK) <= TCA_RED_MAX)
                                   rtb[rrta->rta_type & NLA_TYPE_MASK] = rrta;
                               rrta = RTA_NEXT(rrta, optlen);
                           }
                           
                           if (rtb[TCA_RED_PARMS]) {
                               struct tc_red_qopt *ropt = RTA_DATA(rtb[TCA_RED_PARMS]);
                               int qid = -1;
                               for (i = 0; i < TC_MAX_QUEUES; i++) {
                                   if (t->tcm_parent == tc_handle_get_lv2(i, gpon_idx) || t->tcm_parent == tc_handle_get_ets_band(i, gpon_idx)) {
                                       qid = i;
                                       break;
                                   }
                               }
                               if (qid >= 0 && qid < TC_MAX_QUEUES) {
                                   qinfo[qid].drop.alg = TC_DROP_RED;
                                   /* Bytes in the kernel, buffers in qinfo - see tc_batch_add_drop(). */
                                   qinfo[qid].drop.loMin = ropt->qth_min / TC_QSIZE_FACTOR;
                                   qinfo[qid].drop.loMax = ropt->qth_max / TC_QSIZE_FACTOR;
                               }
                           }
                       } else if (strcmp(kind, "gred") == 0 && tb[TCA_OPTIONS]) {
                           struct rtattr *opt = tb[TCA_OPTIONS];
                           struct rtattr *gtb[TCA_GRED_MAX + 1];
                           int optlen = RTA_PAYLOAD(opt);
                           struct rtattr *grta = RTA_DATA(opt);
                           
                           memset(gtb, 0, sizeof(gtb));
                           while (RTA_OK(grta, optlen)) {
                               if ((grta->rta_type & NLA_TYPE_MASK) <= TCA_GRED_MAX)
                                   gtb[grta->rta_type & NLA_TYPE_MASK] = grta;
                               grta = RTA_NEXT(grta, optlen);
                           }
                           
                           if (gtb[TCA_GRED_PARMS]) {
                               /* gred_dump() sends TCA_GRED_PARMS as MAX_DPs tc_gred_qopt
                                * entries back to back, one per DP; an unused DP is reported
                                * as DP = MAX_DPs + slot. Reading only the first entry would
                                * lose vq1, and a rebuild would then send it as min = max = 0,
                                * which the kernel rejects with -EINVAL. The thresholds are
                                * bytes in the kernel, buffers in qinfo - see tc_batch_add_drop(). */
                               struct tc_gred_qopt *gopt = RTA_DATA(gtb[TCA_GRED_PARMS]);
                               int nopts = RTA_PAYLOAD(gtb[TCA_GRED_PARMS]) / sizeof(*gopt);
                               int qid = -1;
                               int k;
                               for (i = 0; i < TC_MAX_QUEUES; i++) {
                                   if (t->tcm_parent == tc_handle_get_lv2(i, gpon_idx) || t->tcm_parent == tc_handle_get_ets_band(i, gpon_idx)) {
                                       qid = i;
                                       break;
                                   }
                               }
                               if (qid >= 0 && qid < TC_MAX_QUEUES) {
                                   qinfo[qid].drop.alg = TC_DROP_WRED;
                                   for (k = 0; k < nopts; k++) {
                                       if (gopt[k].DP == 0) {
                                           qinfo[qid].drop.loMin = gopt[k].qth_min / TC_QSIZE_FACTOR;
                                           qinfo[qid].drop.loMax = gopt[k].qth_max / TC_QSIZE_FACTOR;
                                       } else if (gopt[k].DP == 1) {
                                           qinfo[qid].drop.hiMin = gopt[k].qth_min / TC_QSIZE_FACTOR;
                                           qinfo[qid].drop.hiMax = gopt[k].qth_max / TC_QSIZE_FACTOR;
                                       }
                                   }
                               }
                           }
                       } else if (strcmp(kind, "pie") == 0) {
                           /* PI2 has no thresholds; the kind alone identifies it. */
                           int qid = -1;
                           for (i = 0; i < TC_MAX_QUEUES; i++) {
                               if (t->tcm_parent == tc_handle_get_lv2(i, gpon_idx) || t->tcm_parent == tc_handle_get_ets_band(i, gpon_idx)) {
                                   qid = i;
                                   break;
                               }
                           }
                           if (qid >= 0 && qid < TC_MAX_QUEUES)
                               qinfo[qid].drop.alg = TC_DROP_PI2;
                       }
                   }
               }
           }
       }
       if (done) break;
   }

   /* The last band exists only to attach DPI; do not expose it as an API queue. */
   if (us_sq_owner >= 0 && us_sq_owner < *qnum - 1) {
       qinfo[us_sq_owner].bestEffort = 1;
       memset(&qinfo[--*qnum], 0, sizeof(*qinfo));
   }

   /* Dump classes */
   memset(&req, 0, sizeof(req));
   req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
   req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
   req.n.nlmsg_type = RTM_GETTCLASS;
   req.t.tcm_family = AF_UNSPEC;
   req.t.tcm_ifindex = ifindex;

   if (send(fd, &req.n, req.n.nlmsg_len, 0) < 0) {
       close(fd);
       { free(buf); return -1; }
   }

   while (1) {
       int status = recvmsg(fd, &msg, 0);
       struct nlmsghdr *h;

       if (status < 0) {
           if (errno == EINTR || errno == EAGAIN)
               continue;
           break;
       }
       if (status == 0)
           break;

       int done = 0;
       for (h = (struct nlmsghdr *)buf; NLMSG_OK(h, status); h = NLMSG_NEXT(h, status)) {
           if (h->nlmsg_type == NLMSG_DONE || h->nlmsg_type == NLMSG_ERROR) {
               done = 1;
               break;
           }
           if (h->nlmsg_type == RTM_NEWTCLASS) {
               struct tcmsg *t = NLMSG_DATA(h);
               if (t->tcm_ifindex == ifindex) {
                   struct rtattr *tb[TCA_MAX + 1];
                   struct rtattr *rta = TCA_RTA(t);
                   int len = h->nlmsg_len - NLMSG_LENGTH(sizeof(struct tcmsg));
                   
                   memset(tb, 0, sizeof(tb));
                   while (RTA_OK(rta, len)) {
                       if ((rta->rta_type & NLA_TYPE_MASK) <= TCA_MAX)
                           tb[rta->rta_type & NLA_TYPE_MASK] = rta;
                       rta = RTA_NEXT(rta, len);
                   }

                   if (tb[TCA_KIND]) {
                       const char *kind = RTA_DATA(tb[TCA_KIND]);
                       if (strcmp(kind, "htb") == 0 && tb[TCA_OPTIONS]) {
                           struct rtattr *opt = tb[TCA_OPTIONS];
                           struct rtattr *htb[TCA_HTB_MAX + 1];
                           int optlen = RTA_PAYLOAD(opt);
                           struct rtattr *hrta = RTA_DATA(opt);
                           
                           memset(htb, 0, sizeof(htb));
                           while (RTA_OK(hrta, optlen)) {
                               if ((hrta->rta_type & NLA_TYPE_MASK) <= TCA_HTB_MAX)
                                   htb[hrta->rta_type & NLA_TYPE_MASK] = hrta;
                               hrta = RTA_NEXT(hrta, optlen);
                           }
                           
                           uint64_t rate64 = 0, ceil64 = 0;
                           uint32_t buffer = 0;   /* ticks, not bytes */
                           
                           if (htb[TCA_HTB_RATE64])
                               rate64 = *(uint64_t *)RTA_DATA(htb[TCA_HTB_RATE64]);
                           if (htb[TCA_HTB_CEIL64])
                               ceil64 = *(uint64_t *)RTA_DATA(htb[TCA_HTB_CEIL64]);
                           if (htb[TCA_HTB_PARMS]) {
                               struct tc_htb_opt *hopt = RTA_DATA(htb[TCA_HTB_PARMS]);
                               if (!rate64) rate64 = hopt->rate.rate;
                               if (!ceil64) ceil64 = hopt->ceil.rate;
                               buffer = hopt->buffer;
                           }
                           
                           int qid = -1;
                           for (i = 0; i < TC_MAX_QUEUES; i++) {
                               if (t->tcm_handle == tc_handle_get_lv2(i, gpon_idx)) {
                                   qid = i;
                                   break;
                               }
                           }
                           if (qid >= 0 && qid < TC_MAX_QUEUES) {
                               qinfo[qid].shaper.minRate = (rate64 > ((uint64_t)UINT32_MAX)) ? 0 : (int)BPS_TO_KBPS(rate64 * 8);
                               qinfo[qid].shaper.shapingRate = (ceil64 > ((uint64_t)UINT32_MAX)) ? 0 : (int)BPS_TO_KBPS(ceil64 * 8);
                               qinfo[qid].shaper.burstSize = tc_calc_htb_burst_bytes(buffer, rate64, ceil64);
                           /* The port shaper is a different node on each side: on
                            * ETH it is the root HTB class itself, on a PON it is
                            * the per-tcont HTB class. This is the one place the
                            * two paths genuinely differ - everything else is the
                            * same lookup with gpon_idx threaded through. */
                           } else if (port_shaper && t->tcm_handle ==
                                      (gpon_idx == TC_GPON_IDX_NONE
                                       ? tc_handle_get_root()
                                       : tc_handle_get_htb_class_gpon(gpon_idx))) {
                               port_shaper->rate = (rate64 > ((uint64_t)UINT32_MAX)) ? 0 : (int)BPS_TO_KBPS(rate64 * 8);
                               port_shaper->ceil = (ceil64 > ((uint64_t)UINT32_MAX)) ? 0 : (int)BPS_TO_KBPS(ceil64 * 8);
                               /* An unlimited port shaper reads back as 0/0, so
                                * leave its burst at 0 (the default) as well. */
                               if (port_shaper->rate > 0 || port_shaper->ceil > 0)
                                   port_shaper->burst = tc_calc_htb_burst_bytes(buffer, rate64, ceil64);
                           }
                       }
                   }
               }
           }
       }
       if (done) break;
   }

   close(fd);
   { free(buf); return 0; }
}
