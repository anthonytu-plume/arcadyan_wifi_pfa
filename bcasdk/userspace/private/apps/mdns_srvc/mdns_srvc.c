/*
* <:copyright-BRCM:2024:proprietary:standard
*
*    Copyright (c) 2024 Broadcom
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
:>
*/

/* Codes are extracted and modified from mdns public library
 * in userspace/public/libs/mdns/mdns/mdns.c
 *
*/

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <sys/time.h>
#include <stdbool.h>
#include <unistd.h>
#include <strings.h>

#include <json-c/json.h>

#include "mdns.h"
#include "mdns_srvc.h"

#ifndef MDNS_SRVC_DEBUG
#define MDNS_SRVC_DEBUG 0
#endif

#if MDNS_SRVC_DEBUG
static char addrbuffer[LEN_64];
#endif
static char namebuffer[LEN_256];
static char sendbuffer[LEN_1024];

volatile sig_atomic_t running = 1;
static volatile sig_atomic_t reload_requested = 0;

typedef struct {
   char *key;
   char *value;
} txt_rcrd_t;

// Data for our service including the mDNS records
typedef struct {
   char *service_buf;
   char *hostname_buf;
   char *service_instance_buf;
   char *hostname_qualified_buf;
   mdns_string_t service;
   mdns_string_t hostname;
   mdns_string_t service_instance;
   mdns_string_t hostname_qualified;
   mdns_record_t record_ptr;
   mdns_record_t record_srv;
   mdns_record_t record_a;
   mdns_record_t record_aaaa;
   mdns_record_t *txt_record;
   struct sockaddr_in address_ipv4;
   struct sockaddr_in6 address_ipv6;
   int port;
   int num_txt_rcrds;
   txt_rcrd_t *txt_rcrd;
} service_t;

typedef struct {
   int  sock;
   int  sock6;
   int  num_services;
   char *interface;
   service_t *services;
} advertise_t;

typedef struct {
   int num_advertises;
   advertise_t *advertises;
} srvc_info_t;

static const char *conf_file = MDNS_SRVC_CONF_FILE;
static srvc_info_t srvc_info;

/* Strip an optional trailing '.', and then an optional trailing "local"
 * domain label, off a DNS/mDNS name. Some mDNS clients (e.g. the BBF
 * usp_conformance test tool) send queries for our service types without
 * the ".local" suffix that we always carry on our advertised records
 * (see mdns_service_record_setup()), so names must be compared with that
 * suffix ignored on either side. */
static size_t mdns_strip_local_suffix(const char *str, size_t len)
{
   static const char local_label[] = "local";
   size_t local_len = sizeof(local_label) - 1;

   if (len > 0 && str[len - 1] == '.')
      len--;

   if (len > local_len && str[len - local_len - 1] == '.' &&
       strncasecmp(str + len - local_len, local_label, local_len) == 0)
      len -= (local_len + 1);

   return len;
}

static bool mdns_name_match(const mdns_string_t *s1, const mdns_string_t *s2)
{
   if (!s1 || !s1->str || !s2 || !s2->str)
      return false;

   size_t len1 = mdns_strip_local_suffix(s1->str, s1->length);
   size_t len2 = mdns_strip_local_suffix(s2->str, s2->length);

   if (len1 != len2)
      return false;

   return (strncmp(s1->str, s2->str, len1) == 0);
}

#if MDNS_SRVC_DEBUG
static mdns_string_t
ipv4_address_to_string(char* buffer, size_t capacity, const struct sockaddr_in* addr,
                       size_t addrlen) {
   char host[NI_MAXHOST] = {0};
   char service[NI_MAXSERV] = {0};
   int ret = getnameinfo((const struct sockaddr*)addr, (socklen_t)addrlen, host, NI_MAXHOST,
                         service, NI_MAXSERV, NI_NUMERICSERV | NI_NUMERICHOST);
   int len = 0;
   if (ret == 0) {
      if (addr->sin_port != 0)
         len = snprintf(buffer, capacity, "%s:%s", host, service);
      else
         len = snprintf(buffer, capacity, "%s", host);
   }
   if (capacity == 0)
      len = 0;
   else if (len >= (int)capacity)
      len = (int)capacity - 1;
   mdns_string_t str;
   str.str = buffer;
   str.length = (size_t)len;
   return str;
}

static mdns_string_t
ipv6_address_to_string(char* buffer, size_t capacity, const struct sockaddr_in6* addr,
                       size_t addrlen) {
   char host[NI_MAXHOST] = {0};
   char service[NI_MAXSERV] = {0};
   int ret = getnameinfo((const struct sockaddr*)addr, (socklen_t)addrlen, host, NI_MAXHOST,
                         service, NI_MAXSERV, NI_NUMERICSERV | NI_NUMERICHOST);
   int len = 0;
   if (ret == 0) {
      if (addr->sin6_port != 0)
         len = snprintf(buffer, capacity, "[%s]:%s", host, service);
      else
         len = snprintf(buffer, capacity, "%s", host);
   }
   if (capacity == 0)
      len = 0;
   else if (len >= (int)capacity)
      len = (int)capacity - 1;
   mdns_string_t str;
   str.str = buffer;
   str.length = (size_t)len;
   return str;
}

static mdns_string_t
ip_address_to_string(char* buffer, size_t capacity, const struct sockaddr* addr, size_t addrlen) {
   if (addr->sa_family == AF_INET6)
      return ipv6_address_to_string(buffer, capacity, (const struct sockaddr_in6*)addr, addrlen);
   return ipv4_address_to_string(buffer, capacity, (const struct sockaddr_in*)addr, addrlen);
}

#endif

// Callback handling questions incoming on service sockets
static int
service_callback(int sock, const struct sockaddr* from, size_t addrlen, mdns_entry_type_t entry,
                 uint16_t query_id, uint16_t rtype, uint16_t rclass, uint32_t ttl, const void* data,
                 size_t size, size_t name_offset, size_t name_length, size_t record_offset,
                 size_t record_length, void* user_data) {
   (void)sizeof(ttl);

   if (entry != MDNS_ENTRYTYPE_QUESTION)
      return MDNS_SRVC_RET_OK;

   const char dns_sd[] = "_services._dns-sd._udp.local.";
   const service_t* service = (const service_t*)user_data;

   size_t offset = name_offset;
   mdns_string_t name = mdns_string_extract(data, size, &offset, namebuffer, sizeof(namebuffer));
   if (rtype != MDNS_RECORDTYPE_PTR && rtype != MDNS_RECORDTYPE_SRV &&
       rtype != MDNS_RECORDTYPE_A && rtype != MDNS_RECORDTYPE_AAAA &&
       rtype != MDNS_RECORDTYPE_TXT && rtype != MDNS_RECORDTYPE_ANY)
      return MDNS_SRVC_RET_OK;

#if MDNS_SRVC_DEBUG
   mdns_string_t addrstr = ip_address_to_string(
      addrbuffer, sizeof(addrbuffer), from, sizeof(struct sockaddr));

   const char* record_name = 0;
   if (rtype == MDNS_RECORDTYPE_PTR)
      record_name = "PTR";
   else if (rtype == MDNS_RECORDTYPE_SRV)
      record_name = "SRV";
   else if (rtype == MDNS_RECORDTYPE_A)
      record_name = "A";
   else if (rtype == MDNS_RECORDTYPE_AAAA)
      record_name = "AAAA";
   else if (rtype == MDNS_RECORDTYPE_TXT)
      record_name = "TXT";
   else if (rtype == MDNS_RECORDTYPE_ANY)
      record_name = "ANY";
#endif

   /* remove the last '.' in name that is added by mdns_string_extract() */
   if ((name.length > 0) && (namebuffer[name.length-1] == '.'))
   {
      namebuffer[name.length-1] = '\0';
      name = (mdns_string_t){namebuffer, name.length-1};
   }
#if MDNS_SRVC_DEBUG
   printf("%s: from address '%s', name.str '%s', service.str '%s'\n",
          __FUNCTION__, addrbuffer, name.str, service->service.str);
#endif

   mdns_string_t dns_sd_str = (mdns_string_t){dns_sd, sizeof(dns_sd) - 1};
   if (mdns_name_match(&name, &dns_sd_str)) {
      if ((rtype == MDNS_RECORDTYPE_PTR) || (rtype == MDNS_RECORDTYPE_ANY)) {
         // The PTR query was for the DNS-SD domain, send answer with a PTR record for the
         // service name we advertise, typically on the "<_service-name>._tcp.local." format

         // Answer PTR record reverse mapping "<_service-name>._tcp.local." to
         // "<hostname>.<_service-name>._tcp.local."
         mdns_record_t answer = {
            .name = name, .type = MDNS_RECORDTYPE_PTR, .data.ptr.name = service->service_instance};

         // Send the answer, unicast or multicast depending on flag in query
         uint16_t unicast = (rclass & MDNS_UNICAST_RESPONSE);
#if MDNS_SRVC_DEBUG
         printf("Query %s %.*s from address %s\n",
                record_name, MDNS_STRING_FORMAT(name), addrstr.str);
         printf("  --> answer %.*s (%s)\n", MDNS_STRING_FORMAT(answer.data.ptr.name),
                (unicast ? "unicast" : "multicast"));
#endif
         if (unicast) {
            mdns_query_answer_unicast(sock, from, addrlen, sendbuffer, sizeof(sendbuffer),
                                      query_id, rtype, name.str, name.length, answer, 0, 0, 0,
                                      0);
         } else {
            mdns_query_answer_multicast(sock, sendbuffer, sizeof(sendbuffer), answer, 0, 0, 0,
                                      0);
         }
      }
   } else if (mdns_name_match(&name, &(service->service))) {
      if ((rtype == MDNS_RECORDTYPE_PTR) || (rtype == MDNS_RECORDTYPE_ANY)) {
         // The PTR query was for our service (usually "<_service-name._tcp.local"), answer a PTR
         // record reverse mapping the queried service name to our service instance name
         // (typically on the "<hostname>.<_service-name>._tcp.local." format), and add
         // additional records containing the SRV record mapping the service instance name to our
         // qualified hostname (typically "<hostname>.local.") and port, as well as any IPv4/IPv6
         // address for the hostname as A/AAAA records, and two test TXT records

         // Answer PTR record reverse mapping "<_service-name>._tcp.local." to
         // "<hostname>.<_service-name>._tcp.local."
         mdns_record_t answer = service->record_ptr;

         int num_records = service->num_txt_rcrds + 1;
         if (service->address_ipv4.sin_family == AF_INET)
            num_records++;
         if (service->address_ipv6.sin6_family == AF_INET6)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            return MDNS_SRVC_RET_ERROR;
         }

         size_t additional_count = 0;

         // SRV record mapping "<hostname>.<_service-name>._tcp.local." to
         // "<hostname>.local." with port. Set weight & priority to 0.
         additional[additional_count++] = service->record_srv;

         // A/AAAA records mapping "<hostname>.local." to IPv4/IPv6 addresses
         if (service->address_ipv4.sin_family == AF_INET)
            additional[additional_count++] = service->record_a;
         if (service->address_ipv6.sin6_family == AF_INET6)
            additional[additional_count++] = service->record_aaaa;

         // Add TXT records for our service instance name, will be coalesced into
         // one record with both key-value pair strings by the library
         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         // Send the answer, unicast or multicast depending on flag in query
         uint16_t unicast = (rclass & MDNS_UNICAST_RESPONSE);
#if MDNS_SRVC_DEBUG
         printf("Query %s %.*s from address %s\n",
                record_name, MDNS_STRING_FORMAT(name), addrstr.str);
         printf("  --> answer %.*s (%s)\n",
                MDNS_STRING_FORMAT(service->record_ptr.data.ptr.name),
                (unicast ? "unicast" : "multicast"));
#endif

         if (unicast) {
            mdns_query_answer_unicast(sock, from, addrlen, sendbuffer, sizeof(sendbuffer),
                                      query_id, rtype, name.str, name.length, answer, 0, 0,
                                      additional, additional_count);
         } else {
            mdns_query_answer_multicast(sock, sendbuffer, sizeof(sendbuffer), answer, 0, 0,
                                        additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
		}
   } else if (mdns_name_match(&name, &(service->service_instance))) {
      if ((rtype == MDNS_RECORDTYPE_SRV) || (rtype == MDNS_RECORDTYPE_ANY)) {
         // The SRV query was for our service instance (usually
         // "<hostname>.<_service-name._tcp.local"), answer a SRV record mapping the service
         // instance name to our qualified hostname (typically "<hostname>.local.") and port, as
         // well as any IPv4/IPv6 address for the hostname as A/AAAA records, and two test TXT
         // records

         // Answer PTR record reverse mapping "<_service-name>._tcp.local." to
         // "<hostname>.<_service-name>._tcp.local."
         mdns_record_t answer = service->record_srv;

         int num_records = service->num_txt_rcrds;
         if (service->address_ipv4.sin_family == AF_INET)
            num_records++;
         if (service->address_ipv6.sin6_family == AF_INET6)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            return MDNS_SRVC_RET_ERROR;
         }

         size_t additional_count = 0;

         // A/AAAA records mapping "<hostname>.local." to IPv4/IPv6 addresses
         if (service->address_ipv4.sin_family == AF_INET)
             additional[additional_count++] = service->record_a;
         if (service->address_ipv6.sin6_family == AF_INET6)
             additional[additional_count++] = service->record_aaaa;

         // Add TXT records for our service instance name, will be coalesced into
         // one record with both key-value pair strings by the library
         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         // Send the answer, unicast or multicast depending on flag in query
         uint16_t unicast = (rclass & MDNS_UNICAST_RESPONSE);
#if MDNS_SRVC_DEBUG
         printf("Query %s %.*s from address %s\n",
                record_name, MDNS_STRING_FORMAT(name), addrstr.str);
         printf("  --> answer %.*s (%s)\n",
                MDNS_STRING_FORMAT(service->record_srv.data.srv.name),
                (unicast ? "unicast" : "multicast"));
#endif

         if (unicast) {
            mdns_query_answer_unicast(sock, from, addrlen, sendbuffer, sizeof(sendbuffer),
                                      query_id, rtype, name.str, name.length, answer, 0, 0,
                                      additional, additional_count);
         } else {
            mdns_query_answer_multicast(sock, sendbuffer, sizeof(sendbuffer), answer, 0, 0,
                                        additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
      }
   } else if (mdns_name_match(&name, &(service->hostname_qualified))) {
      if (((rtype == MDNS_RECORDTYPE_A) || (rtype == MDNS_RECORDTYPE_ANY)) &&
          (service->address_ipv4.sin_family == AF_INET)) {
         // The A query was for our qualified hostname (typically "<hostname>.local.") and we
         // have an IPv4 address, answer with an A record mappiing the hostname to an IPv4
         // address, as well as any IPv6 address for the hostname, and two test TXT records

         // Answer A records mapping "<hostname>.local." to IPv4 address
         mdns_record_t answer = service->record_a;

         int num_records = service->num_txt_rcrds;
         if (service->address_ipv6.sin6_family == AF_INET6)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            return MDNS_SRVC_RET_ERROR;
         }

         size_t additional_count = 0;

         // AAAA record mapping "<hostname>.local." to IPv6 addresses
         if (service->address_ipv6.sin6_family == AF_INET6)
            additional[additional_count++] = service->record_aaaa;

         // Add TXT records for our service instance name, will be coalesced into
         // one record with both key-value pair strings by the library
         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         // Send the answer, unicast or multicast depending on flag in query
         uint16_t unicast = (rclass & MDNS_UNICAST_RESPONSE);
#if MDNS_SRVC_DEBUG
         mdns_string_t addrstr = ip_address_to_string(
            addrbuffer, sizeof(addrbuffer), (struct sockaddr*)&service->record_a.data.a.addr,
            sizeof(service->record_a.data.a.addr));
         printf("Query %s %.*s from address %s\n",
                record_name, MDNS_STRING_FORMAT(name), addrstr.str);
         printf("  --> answer %.*s IPv4 %.*s (%s)\n", MDNS_STRING_FORMAT(service->record_a.name),
                MDNS_STRING_FORMAT(addrstr), (unicast ? "unicast" : "multicast"));
#endif

         if (unicast) {
            mdns_query_answer_unicast(sock, from, addrlen, sendbuffer, sizeof(sendbuffer),
                                      query_id, rtype, name.str, name.length, answer, 0, 0,
                                      additional, additional_count);
         } else {
            mdns_query_answer_multicast(sock, sendbuffer, sizeof(sendbuffer), answer, 0, 0,
                                        additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
      } else if (((rtype == MDNS_RECORDTYPE_AAAA) || (rtype == MDNS_RECORDTYPE_ANY)) &&
                 (service->address_ipv6.sin6_family == AF_INET6)) {
         // The AAAA query was for our qualified hostname (typically "<hostname>.local.") and we
         // have an IPv6 address, answer with an AAAA record mappiing the hostname to an IPv6
         // address, as well as any IPv4 address for the hostname, and two test TXT records

         // Answer AAAA records mapping "<hostname>.local." to IPv6 address
         mdns_record_t answer = service->record_aaaa;

         int num_records = service->num_txt_rcrds;
         if (service->address_ipv4.sin_family == AF_INET)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            return MDNS_SRVC_RET_ERROR;
         }

         size_t additional_count = 0;

         // A record mapping "<hostname>.local." to IPv4 addresses
         if (service->address_ipv4.sin_family == AF_INET)
            additional[additional_count++] = service->record_a;

         // Add TXT records for our service instance name, will be coalesced into
         // one record with both key-value pair strings by the library
         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         // Send the answer, unicast or multicast depending on flag in query
         uint16_t unicast = (rclass & MDNS_UNICAST_RESPONSE);
#if MDNS_SRVC_DEBUG
         mdns_string_t addrstr =
            ip_address_to_string(addrbuffer, sizeof(addrbuffer),
                                 (struct sockaddr*)&service->record_aaaa.data.aaaa.addr,
                                 sizeof(service->record_aaaa.data.aaaa.addr));
         printf("Query %s %.*s from address %s\n",
                record_name, MDNS_STRING_FORMAT(name), addrstr.str);
         printf("  --> answer %.*s IPv6 %.*s (%s)\n",
                MDNS_STRING_FORMAT(service->record_aaaa.name), MDNS_STRING_FORMAT(addrstr),
                (unicast ? "unicast" : "multicast"));
#endif

         if (unicast) {
            mdns_query_answer_unicast(sock, from, addrlen, sendbuffer, sizeof(sendbuffer),
                                      query_id, rtype, name.str, name.length, answer, 0, 0,
                                      additional, additional_count);
         } else {
            mdns_query_answer_multicast(sock, sendbuffer, sizeof(sendbuffer), answer, 0, 0,
                                        additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
      }
   }

   return MDNS_SRVC_RET_OK;
}

// Open socket to listen to incoming mDNS queries on port 5353
static int
open_advertise_socket
   (advertise_t *advertise,
    struct sockaddr_in *saddr,
    struct sockaddr_in6 *saddr6)
{
   int ret = MDNS_SRVC_RET_ERROR;
   struct ifaddrs* ifaddr = 0;
   struct ifaddrs* ifa = 0;

   if (getifaddrs(&ifaddr) < 0)
   {
      printf("Unable to get interface addresses\n");
      return ret;
   }

   for (ifa = ifaddr;
        ifa && ret == MDNS_SRVC_RET_ERROR;
        ifa = ifa->ifa_next)
   {
      if (!ifa->ifa_addr)
         continue;
      if (!(ifa->ifa_flags & IFF_UP) || !(ifa->ifa_flags & IFF_MULTICAST))
         continue;
      if ((ifa->ifa_flags & IFF_LOOPBACK) || (ifa->ifa_flags & IFF_POINTOPOINT))
         continue;

      if (strncmp(advertise->interface,
                  ifa->ifa_name,
                  strlen(advertise->interface)) != 0)
         continue;

      if (ifa->ifa_addr->sa_family == AF_INET)
      {
         struct sockaddr_in* addr = (struct sockaddr_in*)ifa->ifa_addr;
#if MDNS_SRVC_DEBUG
         char buffer[LEN_128] = {0};
         mdns_string_t addr_str = ipv4_address_to_string
            (buffer, sizeof(buffer), addr, sizeof(struct sockaddr_in));
         printf("Local IPv4 address: %.*s, interface %s\n",
                MDNS_STRING_FORMAT(addr_str), advertise->interface);
#endif

         memset(saddr, 0, sizeof(struct sockaddr_in));
         saddr->sin_family = AF_INET;
         saddr->sin_addr.s_addr = addr->sin_addr.s_addr;
         saddr->sin_port = htons(MDNS_PORT);
         int sock = mdns_socket_open_ipv4(saddr);
         if (sock >= 0)   // FIXED CID 85012
         {
            advertise->sock = sock;
         }
      }
      else if (ifa->ifa_addr->sa_family == AF_INET6)
      {
         struct sockaddr_in6* addr = (struct sockaddr_in6*)ifa->ifa_addr;
         // Ignore link-local addresses
         if (addr->sin6_scope_id)
            continue;
         static const unsigned char localhost[] = {0, 0, 0, 0, 0, 0, 0, 0,
                                                   0, 0, 0, 0, 0, 0, 0, 1};
         static const unsigned char localhost_mapped[] = {0, 0, 0,    0,    0,    0, 0, 0,
                                                          0, 0, 0xff, 0xff, 0x7f, 0, 0, 1};
         if (memcmp(addr->sin6_addr.s6_addr, localhost, 16) &&
             memcmp(addr->sin6_addr.s6_addr, localhost_mapped, 16))
         {
#if MDNS_SRVC_DEBUG
            char buffer[LEN_128];
            mdns_string_t addr_str = ipv6_address_to_string
               (buffer, sizeof(buffer), addr, sizeof(struct sockaddr_in6));
            printf("Local IPv6 address: %.*s, interface %s\n",
                   MDNS_STRING_FORMAT(addr_str), advertise->interface);
#endif

            memset(saddr6, 0, sizeof(struct sockaddr_in6));
            saddr6->sin6_family = AF_INET6;
            saddr6->sin6_addr = addr->sin6_addr;
            saddr6->sin6_port = htons(MDNS_PORT);
            int sock = mdns_socket_open_ipv6(saddr6);
            if (sock >= 0)   // FIXED CID 85012
            {
               advertise->sock6 = sock;
            }
         }
      }

      if (advertise->sock > 0 || advertise->sock6 > 0)
      {
         ret = MDNS_SRVC_RET_OK;
      }
   }

   freeifaddrs(ifaddr);

   return ret;
}

static void
mdns_service_info_free(void)
{
   mdns_string_t empty_string = (mdns_string_t){"", 0};

   for (int iadvrt = 0; iadvrt < srvc_info.num_advertises; iadvrt++)
   {
      advertise_t *advrt = &(srvc_info.advertises[iadvrt]);

      if (advrt->sock > 0)
         mdns_socket_close(advrt->sock);

      if (advrt->sock6 > 0)
         mdns_socket_close(advrt->sock6);

      for (int isrvc = 0; isrvc < advrt->num_services; isrvc++)
      {
         service_t *service = &(advrt->services[isrvc]);

         service->service = empty_string;
         service->service_instance = empty_string;
         service->hostname = empty_string;
         service->hostname_qualified = empty_string;

         service->record_ptr.name = empty_string;
         service->record_srv.name = empty_string;
         service->record_srv.data.srv.name = empty_string;
         service->record_a.name = empty_string;
         service->record_aaaa.name = empty_string;

         if (service->service_buf != NULL)
         {
            free(service->service_buf);
         }
         if (service->service_instance_buf != NULL)
         {
            free(service->service_instance_buf);
         }
         if (service->hostname_buf != NULL)
         {
            free(service->hostname_buf);
         }
         if (service->hostname_qualified_buf != NULL)
         {
            free(service->hostname_qualified_buf);
         }

         for (int itxt = 0; itxt < service->num_txt_rcrds; itxt++)
         {
            mdns_record_t *rcrd = &(service->txt_record[itxt]);

            if (rcrd != NULL)
            {
               rcrd->name = empty_string;
               rcrd->data.txt.key = empty_string;
               rcrd->data.txt.value = empty_string;
            }

            txt_rcrd_t *txt_rcrd = &(service->txt_rcrd[itxt]);

            if (txt_rcrd->key != NULL)
            {
               free(txt_rcrd->key);
            }
            if (txt_rcrd->value != NULL)
            {
               free(txt_rcrd->value);
            }
         }

         if (service->txt_record != NULL)
         {
            free(service->txt_record);
            service->txt_record = NULL;
         }
         if (service->txt_rcrd != NULL)
         {
            free(service->txt_rcrd);
            service->txt_rcrd = NULL;
         }
      }

      if (advrt->services != NULL)
      {
         free(advrt->services);
         advrt->services = NULL;
      }

      if (advrt->interface != NULL)
      {
         free(advrt->interface);
         advrt->interface = NULL;
      }
   }

   if (srvc_info.advertises != NULL)
   {
      free(srvc_info.advertises);
      srvc_info.advertises = NULL;
   }

   srvc_info.num_advertises = 0;
}

static int
mdns_service_init(void)
{
   size_t capacity = LEN_2048;
   void* buffer = malloc(capacity);

   for (int iadvrt = 0; iadvrt < srvc_info.num_advertises; iadvrt++)
   {
      advertise_t *advrt = &(srvc_info.advertises[iadvrt]);

      for (int isrvc = 0; isrvc < advrt->num_services; isrvc++)
      {
         service_t *service = &(advrt->services[isrvc]);

         int num_records = service->num_txt_rcrds + 1;
         if (service->address_ipv4.sin_family == AF_INET)
            num_records++;
         if (service->address_ipv6.sin6_family == AF_INET6)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            free(buffer);   // FIXED CID 85142
            return MDNS_SRVC_RET_ERROR;
         }

         int additional_count = 0;

         additional[additional_count++] = service->record_srv;
         if (service->address_ipv4.sin_family == AF_INET)
            additional[additional_count++] = service->record_a;
         if (service->address_ipv6.sin6_family == AF_INET6)
            additional[additional_count++] = service->record_aaaa;

         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         // Send announce for each service on each open socket

         if (service->address_ipv4.sin_family == AF_INET)
         {
#if MDNS_SRVC_DEBUG
            printf("Sending announce for advertise interface %s, socket %d, \
service name %s, service port %d\n",
                   advrt->interface, advrt->sock,
                   service->service.str, service->port);
#endif
            mdns_announce_multicast(advrt->sock, buffer, capacity,
                                    service->record_ptr, 0, 0,
                                    additional, additional_count);
         }

         if (service->address_ipv6.sin6_family == AF_INET6)
         {
#if MDNS_SRVC_DEBUG
            printf("Sending announce for advertise interface %s, socket %d, \
service name %s, service port %d\n",
                   advrt->interface, advrt->sock6,
                   service->service.str, service->port);
#endif
            mdns_announce_multicast(advrt->sock6, buffer, capacity,
                                    service->record_ptr, 0, 0,
                                    additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
      }
   }

   free(buffer);

   return MDNS_SRVC_RET_OK;
}

static void mdns_service_uninit(void)
{
   size_t capacity = LEN_2048;
   void* buffer = malloc(capacity);

   if (buffer == NULL)
   {
      printf("Cannot allocate memory for mDNS goodbye buffer\n");
      goto cleanup;
   }

   // Send a goodbye on end of service
   for (int iadvrt = 0; iadvrt < srvc_info.num_advertises; iadvrt++)
   {
      advertise_t *advrt = &(srvc_info.advertises[iadvrt]);

      for (int isrvc = 0; isrvc < advrt->num_services; isrvc++)
      {
         service_t *service = &(advrt->services[isrvc]);

         int num_records = service->num_txt_rcrds + 1;

         if (service->address_ipv4.sin_family == AF_INET)
            num_records++;
         if (service->address_ipv6.sin6_family == AF_INET6)
            num_records++;

         mdns_record_t *additional = calloc
            (num_records, sizeof(mdns_record_t));

         if (additional == NULL)
         {
            printf("Cannot allocate memory for %d additional records\n",
                   num_records);
            goto cleanup;
         }

         size_t additional_count = 0;

         additional[additional_count++] = service->record_srv;
         if (service->address_ipv4.sin_family == AF_INET)
            additional[additional_count++] = service->record_a;
         if (service->address_ipv6.sin6_family == AF_INET6)
            additional[additional_count++] = service->record_aaaa;
         for (int i = 0; i < service->num_txt_rcrds; i++, additional_count++)
         {
            additional[additional_count] = service->txt_record[i];
         }

         if (service->address_ipv4.sin_family == AF_INET)
         {
#if MDNS_SRVC_DEBUG
            printf("Sending goodbye for advertise interface %s, socket %d, \
service instance %s, service port %d\n",
                   advrt->interface, advrt->sock,
                   service->service_instance.str, service->port);
#endif
            mdns_goodbye_multicast(advrt->sock, buffer, capacity,
                                   service->record_ptr, 0, 0,
                                   additional, additional_count);
         }

         if (service->address_ipv6.sin6_family == AF_INET6)
         {
#if MDNS_SRVC_DEBUG
            printf("Sending goodbye for advertise interface %s, socket %d, \
service instance %s, service port %d\n",
                   advrt->interface, advrt->sock6,
                   service->service_instance.str, service->port);
#endif
            mdns_goodbye_multicast(advrt->sock6, buffer, capacity,
                                   service->record_ptr, 0, 0,
                                   additional, additional_count);
         }

         if (additional != NULL)
            free(additional);
      }
   }

cleanup:
   mdns_service_info_free();

   free(buffer);
}

// Provide a mDNS service, answering incoming DNS-SD and mDNS queries
static int
mdns_service(void)
{
   size_t capacity = LEN_2048;
   void* buffer = malloc(capacity);

   // This is a crude implementation that checks for incoming queries
   while (running)
   {
      int nfds = 0;
      fd_set readfs;
      FD_ZERO(&readfs);

      for (int iadvrt = 0; iadvrt < srvc_info.num_advertises; iadvrt++)
      {
         advertise_t *advrt = &(srvc_info.advertises[iadvrt]);

         if (advrt->sock >= nfds)
         {
            nfds = advrt->sock + 1;
            FD_SET(advrt->sock, &readfs);
         }
         if (advrt->sock6 >= nfds)
         {
            nfds = advrt->sock6 + 1;
            FD_SET(advrt->sock6, &readfs);
         }
      }

      struct timeval timeout;
      timeout.tv_sec = 0;
      timeout.tv_usec = MDNS_SRVC_SELECT_TIMEOUT;

      if (select(nfds, &readfs, 0, 0, &timeout) >= 0)
      {
         for (int iadvrt = 0; iadvrt < srvc_info.num_advertises; iadvrt++)
         {
            advertise_t *advrt = &(srvc_info.advertises[iadvrt]);

            if (FD_ISSET(advrt->sock, &readfs))
            {
               for (int isrvc = 0; isrvc < advrt->num_services; isrvc++)
               {
                  service_t *service = &(advrt->services[isrvc]);
#if MDNS_SRVC_DEBUG
                  mdns_string_t addrstr = ip_address_to_string(
                     addrbuffer, sizeof(addrbuffer),
                     (struct sockaddr*)&(service->address_ipv4),
                     sizeof(struct sockaddr));
                  printf("%s: before mdns_socket_listen, \
interface %s, socket %d, service instance %s, from %s\n",
                     __FUNCTION__, advrt->interface, advrt->sock,
                     service->service_instance.str, addrstr.str);
#endif
                  mdns_socket_listen(advrt->sock, buffer, capacity,
                                     service_callback, service);
               }
            }

            if (FD_ISSET(advrt->sock6, &readfs))
            {
               for (int isrvc = 0; isrvc < advrt->num_services; isrvc++)
               {
                  service_t *service = &(advrt->services[isrvc]);
#if MDNS_SRVC_DEBUG
                  mdns_string_t addrstr = ip_address_to_string(
                     addrbuffer, sizeof(addrbuffer),
                     (struct sockaddr*)&(service->address_ipv6),
                     sizeof(struct sockaddr));
                  printf("%s: before mdns_socket_listen, \
interface %s, socket %d, service instance %s, from %s\n",
                     __FUNCTION__, advrt->interface, advrt->sock6,
                     service->service_instance.str, addrstr.str);
#endif
                  mdns_socket_listen(advrt->sock6, buffer, capacity,
                                     service_callback, service);
               }
            }
         }
      }
   }

   free(buffer);

   return MDNS_SRVC_RET_OK;
}

static int
mdns_service_record_setup
   (service_t *service, int port,
    char *usp_id, char *service_name,
    struct sockaddr_in *saddr, struct sockaddr_in6 *saddr6)
{
   int ret = MDNS_SRVC_RET_OK;
   int id_len = strlen(usp_id);
   int name_len = strlen(service_name);
   int domain_len = strlen(DNS_LOCAL_DOMAIN);
   int len = 0;

   service->port = port;

   // Build the service string "<service_name>.local."
   if (name_len >= domain_len &&
       strcmp(service_name + name_len - domain_len, DNS_LOCAL_DOMAIN) == 0)
   {
      service->service_buf = strdup(service_name);
      if (service->service_buf == NULL)
      {
         printf("Cannot allocate memory for service name %s\n",
                service_name);
         return MDNS_SRVC_RET_ERROR;
      }
   }
   else
   {
      len = name_len + domain_len + 2;
      service->service_buf = calloc(len, 1);
      if (service->service_buf == NULL)
      {
         printf("Cannot allocate memory for service name %s\n",
                service_name);
         return MDNS_SRVC_RET_ERROR;
      }
      snprintf(service->service_buf, len, "%s.%s", service_name, DNS_LOCAL_DOMAIN);
   }
   mdns_string_t service_string =
      (mdns_string_t){service->service_buf, strlen(service->service_buf)};

   // Build the service instance "<usp-id>.<service_name>.local."
   int service_len = strlen(service->service_buf);
   len = id_len + 1 + service_len + 1;
   service->service_instance_buf = calloc(len, 1);
   if (service->service_instance_buf == NULL)
   {
      printf("Cannot allocate memory for service instance from \
usp id %s, service %s\n",
         usp_id, service->service_buf);
      return MDNS_SRVC_RET_ERROR;
   }
   snprintf(service->service_instance_buf, len,
            "%s.%s", usp_id, service->service_buf);

   mdns_string_t service_instance_string =
      (mdns_string_t){service->service_instance_buf,
                      strlen(service->service_instance_buf)};

   // Build the hostname "<usp-id>" string
   service->hostname_buf = calloc(id_len + 1, 1);
   if (service->hostname_buf == NULL)
   {
      printf("Cannot allocate memory for host name %s\n", usp_id);
      return MDNS_SRVC_RET_ERROR;
   }
   strncpy(service->hostname_buf, usp_id, id_len);
   mdns_string_t hostname_string =
      (mdns_string_t){service->hostname_buf, id_len};

   // Build the hostname qualified "<usp-id>.local." string
   len = id_len + domain_len + 2;
   service->hostname_qualified_buf = calloc(len, 1);
   if (service->hostname_qualified_buf == NULL)
   {
      printf("Cannot allocate memory for hostname qualified from \
usp id %s, domain %s\n", usp_id, DNS_LOCAL_DOMAIN);
      return MDNS_SRVC_RET_ERROR;
   }
   // FIXED CID 84248
   snprintf(service->hostname_qualified_buf,
            len, "%s.%s", usp_id, DNS_LOCAL_DOMAIN);

   mdns_string_t hostname_qualified_string =
      (mdns_string_t){service->hostname_qualified_buf,
	                  strlen(service->hostname_qualified_buf)};

   service->service = service_string;
   service->service_instance = service_instance_string;
   service->hostname = hostname_string;
   service->hostname_qualified = hostname_qualified_string;

   // Keep IP addresses to refer them later in service_callback
   memcpy(&(service->address_ipv4), saddr,
          sizeof(struct sockaddr_in));
   memcpy(&(service->address_ipv6), saddr6,
          sizeof(struct sockaddr_in6));

   // Setup our mDNS records

   // PTR record reverse mapping "<_service-name>.local." to
   // "<usp-id>.<_service-name>.local."
   service->record_ptr =
      (mdns_record_t){.name = service->service,
                      .type = MDNS_RECORDTYPE_PTR,
	                  .data.ptr.name = service->service_instance,
	                  .rclass = 0,
	                  .ttl = 0};

   // SRV record mapping "<usp-id>.<_service-name>.local." to
   // "<usp-id>.local." with port. Set weight & priority to 0.
   service->record_srv =
      (mdns_record_t){.name = service->service_instance,
                      .type = MDNS_RECORDTYPE_SRV,
                      .data.srv.name = service->hostname_qualified,
                      .data.srv.port = service->port,
                      .data.srv.priority = 0,
                      .data.srv.weight = 0,
                      .rclass = 0,
                      .ttl = 0};

   // A/AAAA records mapping "<usp-id>.local." to IPv4/IPv6 addresses
   service->record_a =
      (mdns_record_t){.name = service->hostname_qualified,
	                  .type = MDNS_RECORDTYPE_A,
	                  .data.a.addr = service->address_ipv4,
	                  .rclass = 0,
	                  .ttl = 0};

   service->record_aaaa =
      (mdns_record_t){.name = service->hostname_qualified,
	                  .type = MDNS_RECORDTYPE_AAAA,
	                  .data.aaaa.addr = service->address_ipv6,
	                  .rclass = 0,
	                  .ttl = 0};

   return ret;
}

static int
mdns_txt_record_setup(service_t *service)
{
   int ret = MDNS_SRVC_RET_OK;

   if (service->num_txt_rcrds < 1)
      return MDNS_SRVC_RET_OK;

   service->txt_record = calloc(service->num_txt_rcrds,
                                sizeof(mdns_record_t));
   if (service->txt_record == NULL)
   {
      printf("Cannot allocate memory for %d txt records.\n",
             service->num_txt_rcrds);
      return MDNS_SRVC_RET_ERROR;
   }

   // Add TXT records for our service instance name, will be coalesced into
   // one record with both key-value pair strings by the library
   for (int itxt = 0; itxt < service->num_txt_rcrds; itxt++)
   {
      txt_rcrd_t *txt_rcrd = &(service->txt_rcrd[itxt]);

      mdns_string_t key_string =
         (mdns_string_t){txt_rcrd->key, strlen(txt_rcrd->key)};
      mdns_string_t value_string = (mdns_string_t){txt_rcrd->value, 0};

      if (txt_rcrd->value != NULL)
      {
         value_string =
            (mdns_string_t){txt_rcrd->value, strlen(txt_rcrd->value)};
      }

      service->txt_record[itxt] =
         (mdns_record_t){.name = service->service_instance,
                         .type = MDNS_RECORDTYPE_TXT,
	                     .data.txt.key = key_string,
	                     .data.txt.value = value_string,
	                     .rclass = 0,
	                     .ttl = 0};
   }

   return ret;
}

static int mdns_service_parse_config(const char *config_file)
{
   int ret = MDNS_SRVC_RET_OK;
   int port = 0;
   long size = 0;
   char *buffer = NULL;
   char usp_id[LEN_64] = {0};
   char service_name[LEN_32] = {0};
   struct sockaddr_in saddr;
   struct sockaddr_in6 saddr6;
   FILE *fp = NULL;
   json_object *obj_conf = NULL, *obj = NULL;

   fp = fopen(config_file, "r");
   if (!fp)
   {
      if (strcmp(config_file, MDNS_SRVC_CONF_FILE) == 0)
      {
         config_file = MDNS_SRVC_USP_AGENT_CONF_FILE;
         fp = fopen(config_file, "r");
      }
      else if (strcmp(config_file, MDNS_SRVC_USP_AGENT_CONF_FILE) == 0)
      {
         config_file = MDNS_SRVC_CONF_FILE;
         fp = fopen(config_file, "r");
      }
   }
   if (!fp)
   {
      if (errno == ENOENT)
      {
         // Conf file is written later by SSK, once an MTP with EnableMDNS is configured.
         // Treat its absence (e.g. at boot, before that first write) as zero services advertised,
         // rather than an error, so this daemon stays resident and waits for the SIGUSR1 reload.
         printf("mdns config %s does not exist yet: advertising zero services until reloaded.\n", config_file);
         return MDNS_SRVC_RET_OK;
      }
      printf("Cannot open mdns config %s to read.\n", config_file);
      return MDNS_SRVC_RET_ERROR;
   }

   fseek(fp , 0L , SEEK_END);
   size = ftell(fp);
   if (size < 0)
   {
      fclose(fp);
      printf("Cannot calculated size of mdns config %s to read.\n", config_file);
      return MDNS_SRVC_RET_ERROR;
   }
   rewind(fp);

   /* Allocate memory for entire content */
   buffer = calloc(1, size + 1);
   if (buffer == NULL)
   {
      fclose(fp);
      printf("Cannot allocate memory for mdns config %s.\n", config_file);
      return MDNS_SRVC_RET_ERROR;
   }

   /* Copy the file into the buffer */
   if (fread(buffer , size, 1, fp) != 1)
   {
      free(buffer);
      fclose(fp);
      printf("Cannot copy mdns config %s to memory.\n", config_file);
      return MDNS_SRVC_RET_ERROR;
   }

   /* Parse JSON mdns config */
   obj_conf = json_tokener_parse(buffer);

   if (obj_conf == NULL)
   {
      free(buffer);
      fclose(fp);
      printf("Cannot parse mdns config %s. maybe invalid JSON format.\n",
             config_file);
      return MDNS_SRVC_RET_ERROR;
   }

   /* Handle standard parameters */
   obj = json_object_object_get(obj_conf, "usp-id");
   if (obj == NULL)
   {
      obj = json_object_object_get(obj_conf, "id");
   }
   if (obj != NULL)
   {
      if (strlen(json_object_get_string(obj)) < LEN_64)
      {
         strncpy(usp_id, json_object_get_string(obj), LEN_64-1);
      }
      else
      {
         printf("usp-id length cannot be longer than %d.\n", LEN_64-1);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }
   }
   else
   {
      /* Default ID when usp-id is not specified (e.g. DPP / generic mDNS) */
      strncpy(usp_id, "dpp", LEN_64-1);
   }

   /* Handle advertises array parameters */
   obj = json_object_object_get(obj_conf, "advertises");
   if (obj == NULL)
   {
      printf("Cannot find advertises in mdns config %s.\n", config_file);
      ret = MDNS_SRVC_RET_ERROR;
      goto out;
   }

   srvc_info.num_advertises = json_object_array_length(obj);
   if (srvc_info.num_advertises < 1)
   {
      printf("Number of advertises %d is less than 1.\n",
             srvc_info.num_advertises);
      ret = MDNS_SRVC_RET_ERROR;
      goto out;
   }

   srvc_info.advertises = calloc(srvc_info.num_advertises,
                                 sizeof(advertise_t));
   if (srvc_info.advertises == NULL)
   {
      printf("Cannot allocate memory for %d advertises.\n",
             srvc_info.num_advertises);
      ret = MDNS_SRVC_RET_ERROR;
      goto out;
   }

   for (int i = 0; i < srvc_info.num_advertises; i++)
   {
      json_object *col1 = NULL;
      json_object *row1 = json_object_array_get_idx(obj, i);
      advertise_t *advrt = &(srvc_info.advertises[i]);

      if (row1 == NULL)
      {
         printf("Cannot find advertise for advertise index %d in mdns config %s.\n",
                i, config_file);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }

      col1 = json_object_object_get(row1, "interface");
      if (col1 != NULL)
      {
         advrt->interface = strdup(json_object_get_string(col1));
      }
      else
      {
         printf("Cannot find interface for advertise index %d in mdns config %s.\n",
                i, config_file);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }

      ret = open_advertise_socket(advrt, &saddr, &saddr6);
      if (ret == MDNS_SRVC_RET_ERROR)
      {
         printf("Cannot open socket for interface %s of \
advertise index %d in mdns config %s.\n",
                advrt->interface, i, config_file);
         continue;
      }

      /* Handle services array parameters */
      col1 = json_object_object_get(row1, "services");
      if (col1 == NULL)
      {
         printf("Cannot find services for advertise interface %s \
in mdns config %s.\n",
                advrt->interface, config_file);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }

      advrt->num_services = json_object_array_length(col1);
      if (advrt->num_services < 1)
      {
         printf("Number of services %d is less than 1.\n",
                advrt->num_services);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }

      advrt->services = calloc(advrt->num_services, sizeof(service_t));
      if (advrt->services == NULL)
      {
         printf("Cannot allocate memory for %d services.\n",
                advrt->num_services);
         ret = MDNS_SRVC_RET_ERROR;
         goto out;
      }

      for (int j = 0; j < advrt->num_services; j++)
      {
         json_object *col2 = NULL;
         json_object *row2 = json_object_array_get_idx(col1, j);
         service_t *service = &(advrt->services[j]);

         col2 = json_object_object_get(row2, "port");
         if (col2 != NULL)
         {
            port = json_object_get_int(col2);
         }
         else
         {
            printf("Cannot find port for advertise interface %s, \
service index %d in mdns config %s.\n",
                   advrt->interface, j, config_file);
            ret = MDNS_SRVC_RET_ERROR;
            goto out;
         }

         col2 = json_object_object_get(row2, "service-name");
         if (col2 != NULL)
         {
            strncpy(service_name,
                    json_object_get_string(col2),
                    LEN_32-1);
         }
         else
         {
            printf("Cannot find service name for advertise interface %s, \
service index %d in mdns config %s.\n",
                   advrt->interface, j, config_file);
            ret = MDNS_SRVC_RET_ERROR;
            goto out;
         }

         int instance_string_len = strlen(usp_id) +
                                   strlen(service_name) +
                                   strlen(DNS_LOCAL_DOMAIN) + 2;

         if (instance_string_len >= LEN_256)
         {
            printf("Instance host name length %d from usp id %s and \
service name %s is greater than limit %d in mdns config %s.\n",
                   instance_string_len, usp_id,
                   service_name, LEN_256-1, config_file);
            ret = MDNS_SRVC_RET_ERROR;
            goto out;
         }

         ret = mdns_service_record_setup
            (service, port, usp_id, service_name, &saddr, &saddr6);
         if (ret != MDNS_SRVC_RET_OK)
         {
            printf("Cannot setup service record with usp id %s, \
service name %s, port %d in mdns config %s.\n",
                   usp_id, service_name, port, config_file);
            goto out;
         }
         
         /* Handle text records array parameters */
         col2 = json_object_object_get(row2, "text-records");
         if (col2 == NULL)
         {
#if MDNS_SRVC_DEBUG
            printf("Cannot find text records for advertise interface %s \
in mdns config %s.\n", advrt->interface, config_file);
#endif
            service->num_txt_rcrds = 0;
            service->txt_rcrd = NULL;
         }
         else
         {
            service->num_txt_rcrds = json_object_array_length(col2);

            if (service->num_txt_rcrds < 1)
            {
               service->num_txt_rcrds = 0;
               service->txt_rcrd = NULL;
            }
            else
            {
               service->txt_rcrd = calloc(service->num_txt_rcrds, sizeof(txt_rcrd_t));
               if (service->txt_rcrd == NULL)
               {
                  printf("Cannot allocate memory for %d txt records.\n",
                         service->num_txt_rcrds);
                  ret = MDNS_SRVC_RET_ERROR;
                  goto out;
               }

               for (int k = 0; k < service->num_txt_rcrds; k++)
               {
                  json_object *col3 = NULL;
                  json_object *row3 = json_object_array_get_idx(col2, k);
                  txt_rcrd_t *txt_rcrd = &(service->txt_rcrd[k]);

                  col3 = json_object_object_get(row3, "key");
                  if (col3 != NULL)
                  {
                     txt_rcrd->key = strdup(json_object_get_string(col3));
                  }
                  else
                  {
                     printf("Cannot find key for advertise interface %s, \
service index %d, txt record index %d in mdns config %s.\n",
                            advrt->interface, j, k, config_file);
                     ret = MDNS_SRVC_RET_ERROR;
                     goto out;
                  }

                  col3 = json_object_object_get(row3, "value");
                  if (col3 != NULL)
                  {
                     txt_rcrd->value = strdup(json_object_get_string(col3));
                  }
                  else
                  {
#if MDNS_SRVC_DEBUG
                     printf("Cannot find value for advertise interface %s, \
service index %d, txt record index %d in mdns config %s.\n",
                            advrt->interface, j, k, config_file);
#endif
                     txt_rcrd->value = NULL;
                  }
               }
            }
         }

         if (service->num_txt_rcrds > 0)
         {
            ret = mdns_txt_record_setup(service);
            if (ret != MDNS_SRVC_RET_OK)
            {
               printf("Cannot setup additional records with usp id %s, \
service name %s, port %d in mdns config %s.\n",
                      usp_id, service_name, port, config_file);
               goto out;
            }
         }
      }
   }

out:
   if (ret == MDNS_SRVC_RET_ERROR)
   {
      mdns_service_info_free();
   }

   json_object_put(obj_conf);
   free(buffer);
   fclose(fp);

   return ret;
}

static void mdns_write_pid_file(void)
{
   FILE *fp = fopen(MDNS_SRVC_PID_FILE, "w");

   if (fp == NULL)
   {
      printf("Cannot open %s to write pid.\n", MDNS_SRVC_PID_FILE);
      return;
   }

   fprintf(fp, "%d\n", getpid());
   fclose(fp);
}

static void mdns_service_sig_handler(int sig)
{
   if (sig == SIGUSR1)
   {
      reload_requested = 1;
      running = 0;
   }
   else
   {
      running = 0;
   }
}

/* mdns_srvc can be run with the following argument
 *    -- conf: the path and file name of mdns srvc for usp agent.
 * when the configuration file is not specified, it is assumed to be
 * MDNS_SRVC_USP_AGENT_CONF_FILE (/var/mdns_usp_agent.conf).
 *
 * The configuration file contains info modeling from TR181's
 * Device.DNS.SD.Advertise.{i}. In BDK, the info is read from this
 * MDM object and the config file is written in the following json format.
 *  
 * When mdns_srvc receives SIGUSR1 signal, it will reload information
 * in configuration file, and running with new information.
 *
 * Example:
 *    /bin/mdns_srvc --conf /var/mdns_usp_agent.conf &
 * 
 * mdns config example:
 * {
 *   "usp-id": "os::021018-021018000001",
 *   "advertises":
 *   [
 *     {
 *       "interface": "br0",
 *       "services":
 *       [
 *         {
 *           "port": 61613,
 *           "service-name": "_usp-agt-stomp._tcp",
 *           "text-records":
 *           [
 *             {
 *               "key": "path",
 *               "value": "/agent-path"
 *             },
 *             {
 *               "key": "name",
 *               "value": "Broadcom CPE"
 *             },
 *             {
 *               "key": "encrypt"
 *             },
 *             {
 *               "key": "code",
 *               "value": "abcdefgh"
 *             }
 *           ]
 *         },
 *         {
 *           "port": 1883,
 *           "service-name": "_usp-agt-mqtt._tcp",
 *           "text-records":
 *           [
 *             {
 *               "key": "path",
 *               "value": "/agent-path"
 *             },
 *             {
 *               "key": "name",
 *               "value": "Broadcom CPE"
 *             },
 *             {
 *               "key": "encrypt"
 *             }
 *           ]
 *         },
 *         {
 *           "port": 5683,
 *           "service-name": "_usp-agt-ws._tcp",
 *           "text-records":
 *           [
 *             {
 *               "key": "encrypt"
 *             },
 *             {
 *               "key": "path",
 *               "value": "/agent-path"
 *             },
 *             {
 *               "key": "name",
 *               "value": "Broadcom CPE"
 *             },
 *             {
 *               "key": "retry-min",
 *               "value": 5
 *             },
 *             {
 *               "key": "retry-mult",
 *               "value": 2000
 *             }
 *           ]
 *         }
 *       ]
 *     }
 *   ]
 * }
 */

int
main(int argc, const char* const* argv) {
   int ret = 0;

   // Signal Handler Init
   struct sigaction sig_handler;
   sig_handler.sa_handler = mdns_service_sig_handler;
   sigemptyset(&sig_handler.sa_mask);
   sig_handler.sa_flags = 0;

   sigaction(SIGINT, &sig_handler, NULL);
   sigaction(SIGQUIT, &sig_handler, NULL);
   sigaction(SIGTERM, &sig_handler, NULL);
   sigaction(SIGUSR1, &sig_handler, NULL);

   mdns_write_pid_file();

   for (int iarg = 0; iarg < argc; ++iarg) {
      if (strncmp(argv[iarg], "--conf", strlen(argv[iarg])) == 0) {   // FIXED CID 84833
         ++iarg;
         if (iarg < argc)
            conf_file = argv[iarg];
      }
   }

   memset(&srvc_info, 0, sizeof(srvc_info));

   ret = mdns_service_parse_config(conf_file);

   if (ret == MDNS_SRVC_RET_OK)
   {
      ret = mdns_service_init();
   }

   while (ret == MDNS_SRVC_RET_OK && running)
   {
      ret = mdns_service();
      if (reload_requested)
      {
         reload_requested = 0;
         running = 1;
         mdns_service_uninit();
         memset(&srvc_info, 0, sizeof(srvc_info));
         ret = mdns_service_parse_config(conf_file);
         if (ret == MDNS_SRVC_RET_OK)
         {
            ret = mdns_service_init();
         }
      }
      else
      {
         break;
      }
   }

   mdns_service_uninit();

   return ret;
}
