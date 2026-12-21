

#ifndef __CONSTANTS__
#define __CONSTANTS__

#define MAX_PATH_LEN 512
#define MAX_PARAM_NAME_LEN 64
#define MAX_KEY_NUM 2

/* Specify the mapping direction. */
typedef enum {
	N2D,   /* map from NFM to DM. */
	D2N    /* map from DM to NFM. */
} DIRECTION;

/* Specify the domain of data. */
typedef enum {
	DOMAIN_NFM,
	DOMAIN_DM
} DataDomain;

/* The return value of the operation for a single fullpath.
 * This value may cause the tree traversal to skip the specified
 * node as pointed by the fullpath.
 */
typedef enum {
	MAPPING_SUCCESS,             /* Mapping is completed for a particular fullpath. */
	MAPPING_NOT_FOUND,           /* No corresponding mapped target is found for a particular fullpath. */
	MAPPING_INTERNAL_ERROR       /* Indicates a generic error occured during mapping. */
} MappingReturnCode;


#endif /* __CONSTANTS__ */
