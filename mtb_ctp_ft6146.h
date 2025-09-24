/*******************************************************************************
* \file mtb_ctp_ft6146.h
*
* \brief
* Provides constants, parameter values, and API prototypes for the FT6146-M00
* touch panel driver library.
*
********************************************************************************
* \copyright
* Copyright 2025 Cypress Semiconductor Corporation (an Infineon company)
*
* SPDX-License-Identifier: Apache-2.0
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*     http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*******************************************************************************/

#ifndef MTB_CTP_FT6146_H
#define MTB_CTP_FT6146_H

/*******************************************************************************
* Header Files
*******************************************************************************/

#include "cy_pdl.h"
#include "cybsp.h"

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

/*******************************************************************************
* Macros
*******************************************************************************/

/*! @brief Error code definition. */
#define CY_RSLT_FT6146_ERR_BASE          (0x9400U)

/* No touch detected by FT6146 */
#define CY_RSLT_FT6146_NO_TOUCH                            \
               CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, CY_RSLT_FT6146_ERR_BASE, 1)

/* FT6146 device error */
#define CY_RSLT_FT6146_DEV_ERR                            \
               CY_RSLT_CREATE(CY_RSLT_TYPE_ERROR, CY_RSLT_FT6146_ERR_BASE, 2)

/* Touch controller registers */
#define MTB_CTP_REG_CHIP_ID           (0xA3)

#define MTB_CTP_REG_CHIP_ID2          (0x9F)

#define MTB_CTP_REG_POWER_MODE        (0xA5)

#define MTB_CTP_REG_POWER_MODE_SLEEP  (0x03)

#define MTB_CTP_REG_FW_VER            (0xA6)

#define MTB_CTP_REG_VENDOR_ID         (0xA8)

#define MTB_CTP_REG_READ_TOUCH_DATA   (0x01)

/* FT6146 chip parameters */
#define MTB_CTP_VAL_CHIP_ID           (0x64)

#define MTB_CTP_VAL_CHIP_ID2          (0x56)

#define MTB_CTP_VAL_FW_VER1           (0x10)

#define MTB_CTP_VAL_FW_VER2           (0x05)

#define MTB_CTP_VAL_VENDOR_ID         (0x11)

#define MAX_VAL_FW_1                  (359U)

#define MAX_VAL_FW_2                  (239U)

/* Touch offset values */
typedef enum
{
    MTB_CTP_TOUCH_OFFSET_XH,
    MTB_CTP_TOUCH_OFFSET_XL,
    MTB_CTP_TOUCH_OFFSET_YH,
    MTB_CTP_TOUCH_OFFSET_YL
} mtb_ctp_touch_offset_t;

/* FT6146 touch controller configuration structure */
typedef struct
{
    CySCB_Type* scb_inst;
    cy_stc_scb_i2c_context_t* i2c_context;
    GPIO_PRT_Type* rst_port;
    GPIO_PRT_Type* int_port;
    uint32_t rst_pin;
    uint32_t int_pin;
    IRQn_Type int_num;
    volatile bool touch_event;
} mtb_ctp_ft6146_config_t;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
cy_rslt_t mtb_ctp_ft6146_init(mtb_ctp_ft6146_config_t* mtb_ctp_ft6146_config);
cy_en_scb_i2c_status_t mtb_ctp_ft6146_get_single_touch(int* touch_x, int* touch_y);
void mtb_ctp_ft6146_interrupt_handler(void);


#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* MTB_CTP_FT6146_H */

/* [] END OF FILE */
