#ifndef __TS_RNE_VERSION_H__
#define __TS_RNE_VERSION_H__

#include "ts_rne_type.h"

BEGIN_DECLS

typedef enum tsRNE_TYPE_NAME_E {
    RNE_TYPE_NAME_TX5368AV200 = 10,
    RNE_TYPE_NAME_TX5215DV300,
    RNE_TYPE_NAME_TX5215EV300,
    RNE_TYPE_NAME_TX5239DV200,
    RNE_TYPE_NAME_TX5239DV300,
    RNE_TYPE_NAME_TX5112CV300,
    RNE_TYPE_NAME_TX5112DV300,
    RNE_TYPE_NAME_TX5239DV201,
    RNE_TYPE_NAME_TX5336AV200,
    RNE_TYPE_NAME_TX5326DV500,//DT58
    RNE_TYPE_NAME_TX5326EV500,
    RNE_TYPE_NAME_TX5110CV206,//DT57B
    RNE_TYPE_NAME_TX5239EV300,
    RNE_TYPE_NAME_TX5329DV500,
    RNE_TYPE_NAME_TX5329EV500,
    RNE_TYPE_NAME_MAX
} RNE_TYPE_NAME_E;

/**
 * @brief Initialize resources based on product type
 *
 * @param type product type
 *
 * @return 0: successful  others: fails
 */
TS_S32 TS_MPI_TRP_RNE_InitResourceByType(RNE_TYPE_NAME_E type);

/**
 * @brief the interface of get sdk version
 *
 * @param none
 *
 * @return sdk version
 */
const TS_CHAR *TS_MPI_TRP_RNE_GetSdkVersion(TS_VOID);

END_DECLS

#endif /* __TS_RNE_VERSION_H__ */
