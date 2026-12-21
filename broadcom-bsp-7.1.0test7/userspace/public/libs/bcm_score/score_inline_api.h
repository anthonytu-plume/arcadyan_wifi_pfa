#include "assert.h"

struct score_data_iterator
{
    volatile void *data;
    int  entry_size;
};

inline score_report_header_t *score_report_get_header( score_report_t *report)
{
    return (score_report_header_t *) report;
}

#define __score_report_get_data1_region_ptr(collect, ptr) do { (ptr += sizeof(score_report_header_t)); } while (0)

#define __score_report_get_data2_region_ptr(collect, ptr)   \
    do {                                                    \
    __score_report_get_data1_region_ptr(collect, ptr);      \
    if (collect.include_data1) ptr += collect.data1.length; \
    } while (0)

#define __score_report_get_data3_region_ptr(collect, ptr)   \
    do {                                                    \
    __score_report_get_data2_region_ptr(collect, ptr);      \
    if (collect.include_data2) ptr += collect.data2.length; \
    } while (0)

#define __score_report_get_tcp_fields_ptr(collect, ptr)     \
    do {                                                    \
    __score_report_get_data3_region_ptr(collect, ptr);      \
    if (collect.include_data3) ptr += collect.data3.length; \
    } while (0)

#define __score_report_get_tos_ptr(collect, ptr)    \
    do {                                            \
    __score_report_get_tcp_fields_ptr(collect, ptr);        \
    if (collect.include_tcp_fields) ptr += sizeof(score_report_tcp_fields_t); \
    } while (0)

#define __score_report_get_ttl_ptr(collect, ptr)     \
    do {                                             \
    __score_report_get_tos_ptr(collect, ptr);        \
    if (collect.include_tos) ptr += sizeof(uint8_t); \
    } while (0)

inline uint8_t *score_report_get_data_1_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect)
{
    if (collect.include_data1 != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_data1_region_ptr(collect, position);
    return position;
}

inline uint8_t *score_report_get_data_2_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect)
{
    if (collect.include_data2 != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_data2_region_ptr(collect, position);
    return position;
}

inline uint8_t *score_report_get_data_3_region(score_report_t *report,
                                               const score_dcp_data_collection_t collect)
{
    if (collect.include_data3 != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_data3_region_ptr(collect, position);
    return position;
}

inline uint16_t score_report_get_length( score_report_t *report)
{
    return score_report_get_header(report)->length;

}

inline  
score_report_tcp_fields_t* score_report_get_tcp_fields( score_report_t *report,
                                                                       const score_dcp_data_collection_t collect)
{
    if (collect.include_tcp_fields != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_tcp_fields_ptr(collect, position);
    return ( score_report_tcp_fields_t*)position;
}

inline uint8_t score_report_get_tos( score_report_t *report, const score_dcp_data_collection_t collect)
{
    if (collect.include_tos != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_tos_ptr(collect, position);

    return *(uint8_t *)position;  
}

inline uint8_t score_report_get_ttl( score_report_t *report, const score_dcp_data_collection_t collect)
{
    if (collect.include_ttl != 1) assert(0);
     uint8_t *position = (uint8_t *)report;
    __score_report_get_ttl_ptr(collect, position);

    return *(uint8_t *)position;  
}

inline void score_get_next(score_data_iterator_t *it)
{
    it->data = (unsigned char *)it->data +it->entry_size;
}
