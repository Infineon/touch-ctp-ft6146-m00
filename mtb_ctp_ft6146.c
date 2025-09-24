/*******************************************************************************
* \file mtb_ctp_ft6146.c
*
* \brief
* Provides implementation of the FT6146-M00 touch panel driver library.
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

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "mtb_ctp_ft6146.h"

/*******************************************************************************
* Macros
*******************************************************************************/

/* I2C slave address */
#define MTB_CTP_FT6146_I2C_SLAVE_ADDR      (0x38)

#define RST_PIN_LOW_HOLD_TIME_MS           (10U)

#define POWER_ON_DELAY_MS                  (70U)

#define RETRY_COUNT                        (5U)

#define I2C_TIMEOUT                        (5U)

#define I2C_DELAY_MS                       (1U)

#define TP_INTERRUPT_PRIORITY              (3U)

#define NUM_CMD                            (3U)

#define TOUCH_BUFFER_SIZE                  (31U)

#define SINGLE_TOUCH_SIZE                  (2U)

#define BYTE_SHIFT                         (8U)

#define RESET_VAL                          (0U)

#define SET_VAL                            (1U)

#define DISP_VERTICAL_MAX                  (465U)

#define DISP_HORIZONTAL_MAX                (465U)

#define GPIO_LOW                           (0U)

#define GPIO_HIGH                          (1U)

#define GPIO_HSIOM_NUM                     (0U)

#define ERROR_STATUS                       (0U)

#define XL_MASK                            (0x0F)

#define XH_MASK                            (0xFF)

#define YL_MASK                            (0x0F)

#define YH_MASK                            (0xFF)
/*******************************************************************************
* Global Variables
*******************************************************************************/
static uint8_t ft6146_param_map[NUM_CMD] = { MTB_CTP_VAL_CHIP_ID,
                                             MTB_CTP_VAL_CHIP_ID2,
                                             MTB_CTP_VAL_VENDOR_ID };

static mtb_ctp_ft6146_config_t* ft6146_config;

static uint32_t max_tp_val_x;
static uint32_t max_tp_val_y;


/*******************************************************************************
* Function Name: mtb_ctp_i2c_write_packet
********************************************************************************
* This function performs I2C master write operation
*
* \param *write_buffer
* Pointer to I2C write buffer
*
* \param buff_size
* I2C write buffer size
*
* \return cy_en_scb_i2c_status_t
* I2C error status
*
*******************************************************************************/
static cy_en_scb_i2c_status_t mtb_ctp_i2c_write_packet(uint8_t* write_buffer, int buff_size)
{
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
    cy_stc_scb_i2c_master_xfer_config_t transfer;
    uint8_t retry_count = RETRY_COUNT;
    uint8_t timeout_count  = I2C_TIMEOUT;

    /* Configure write transaction */
    transfer.slaveAddress = MTB_CTP_FT6146_I2C_SLAVE_ADDR;
    transfer.buffer       = write_buffer;
    transfer.bufferSize   = buff_size;

    /* Generate Stop condition the end of transaction */
    transfer.xferPending  = false;

    do
    {
        /* Initiate write transaction. */
        /* The Start condition is generated to begin this transaction */
        i2c_status = Cy_SCB_I2C_MasterWrite(ft6146_config->scb_inst, &transfer,
                                            ft6146_config->i2c_context);

        i2c_status =  (cy_en_scb_i2c_status_t)Cy_SCB_I2C_MasterGetStatus(ft6146_config->scb_inst,
                                                                         ft6146_config->i2c_context);

        /* Wait for transaction completion */
        while ((CY_SCB_I2C_MASTER_BUSY & i2c_status) && (RESET_VAL != timeout_count))
        {
            Cy_SysLib_Delay(I2C_DELAY_MS);
            timeout_count--;
            i2c_status =  (cy_en_scb_i2c_status_t)Cy_SCB_I2C_MasterGetStatus(
                ft6146_config->scb_inst,
                ft6146_config->i2c_context);
        }

        /* Check of the I2C master write is a success */
        if (CY_SCB_I2C_MASTER_WR_CMPLT_EVENT != i2c_status)
        {
            retry_count--;
            timeout_count = I2C_TIMEOUT;
        }
        else
        {
            retry_count = RESET_VAL;
        }
    } while (retry_count);

    return i2c_status;
}


/*******************************************************************************
* Function Name: mtb_ctp_i2c_read_packet
********************************************************************************
* This function performs I2C master read operation
*
* \param *read_buffer
* Pointer to I2C read buffer
*
* \param buff_size
* I2C read buffer size
*
* \return cy_en_scb_i2c_status_t
* I2C error status
*
*******************************************************************************/
static cy_en_scb_i2c_status_t mtb_ctp_i2c_read_packet(uint8_t* read_buffer, int buff_size)
{
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
    cy_stc_scb_i2c_master_xfer_config_t transfer;
    uint8_t retry_count = RETRY_COUNT;
    uint8_t timeout_count = I2C_TIMEOUT;

    /* Configure read transaction */
    transfer.slaveAddress = MTB_CTP_FT6146_I2C_SLAVE_ADDR;
    transfer.buffer       = read_buffer;
    transfer.bufferSize   = buff_size;

    /* Generate Stop condition the end of transaction */
    transfer.xferPending  = false;

    do
    {
        /* Initiate read transaction. */
        i2c_status = Cy_SCB_I2C_MasterRead(ft6146_config->scb_inst, &transfer,
                                           ft6146_config->i2c_context);

        i2c_status =  (cy_en_scb_i2c_status_t)Cy_SCB_I2C_MasterGetStatus(ft6146_config->scb_inst,
                                                                         ft6146_config->i2c_context);

        /* Wait for transaction completion */
        while ((CY_SCB_I2C_MASTER_BUSY & i2c_status) && (RESET_VAL != timeout_count))
        {
            Cy_SysLib_Delay(I2C_DELAY_MS);
            timeout_count--;
            i2c_status =  (cy_en_scb_i2c_status_t)Cy_SCB_I2C_MasterGetStatus(
                ft6146_config->scb_inst,
                ft6146_config->i2c_context);
        }

        /* Check of the I2C master read is a success */
        if (CY_SCB_I2C_SUCCESS != i2c_status)
        {
            retry_count--;
            timeout_count = I2C_TIMEOUT;
        }
        else
        {
            retry_count = RESET_VAL;
        }
    } while (retry_count);

    return i2c_status;
}


/*******************************************************************************
* Function Name: mtb_ctp_ft6146_is_alive
********************************************************************************
* This function reads the chip and firmware details of ft6146-m00
*
* \param void
*
* \return cy_rslt_t
* Error status
*
*******************************************************************************/
static cy_rslt_t mtb_ctp_ft6146_is_alive(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
    uint8_t cmd[NUM_CMD] = { MTB_CTP_REG_CHIP_ID, MTB_CTP_REG_CHIP_ID2,
                             MTB_CTP_REG_VENDOR_ID };
    uint8_t idx;
    uint8_t init_data[NUM_CMD] = { 0 };

    uint8_t fw_ver_cmd = MTB_CTP_REG_FW_VER;
    uint8_t fw_ver_val;

    /* Verify chip information */
    for (idx = 0; idx < NUM_CMD; idx++)
    {
        i2c_status = mtb_ctp_i2c_write_packet(&cmd[idx], sizeof(cmd[0]));
        if (CY_SCB_I2C_MASTER_WR_CMPLT_EVENT == i2c_status)
        {
            i2c_status = mtb_ctp_i2c_read_packet(&init_data[idx], sizeof(cmd[0]));
            if ((CY_SCB_I2C_SUCCESS == i2c_status))
            {
                if (ft6146_param_map[idx] != init_data[idx])
                {
                    result =  CY_RSLT_FT6146_DEV_ERR;
                    break;
                }
            }
            else
            {
                result = (cy_rslt_t)i2c_status;
                break;
            }
        }
        else
        {
            result = (cy_rslt_t)i2c_status;
            break;
        }
    }

    /* Read firmware version */
    i2c_status = mtb_ctp_i2c_write_packet(&fw_ver_cmd, sizeof(fw_ver_cmd));
    if (CY_SCB_I2C_MASTER_WR_CMPLT_EVENT == i2c_status)
    {
        i2c_status = mtb_ctp_i2c_read_packet(&fw_ver_val, sizeof(fw_ver_val));
        if ((CY_SCB_I2C_SUCCESS == i2c_status))
        {
            if (MTB_CTP_VAL_FW_VER1 == fw_ver_val)
            {
                max_tp_val_x = MAX_VAL_FW_1;
                max_tp_val_y = MAX_VAL_FW_1;
            }
            else if (MTB_CTP_VAL_FW_VER2 == fw_ver_val)
            {
                max_tp_val_x = MAX_VAL_FW_2;
                max_tp_val_y = MAX_VAL_FW_2;
            }
            else
            {
                /* Unknwon firmware version */
                result = CY_RSLT_FT6146_DEV_ERR;
            }
        }
        else
        {
            result = (cy_rslt_t)i2c_status;
        }
    }
    else
    {
        result = (cy_rslt_t)i2c_status;
    }

    return result;
}


/*******************************************************************************
* Function Name: mtb_ctp_ft6146_interrupt_handler
********************************************************************************
* Touch panel GPIO interrupt handler to detect touch events on the sensor.
* When a finger touches on the sensor surface, the INT pin will be pulled high
* by FT6146 and we set the touch_event flag true.
*
* \param void
*
* \return void
*
*******************************************************************************/
__WEAK void mtb_ctp_ft6146_interrupt_handler(void)
{
    if (Cy_GPIO_GetInterruptStatus(ft6146_config->int_port, ft6146_config->int_pin))
    {
        ft6146_config->touch_event = true;
        Cy_GPIO_ClearInterrupt(ft6146_config->int_port, ft6146_config->int_pin);
    }
}


/*******************************************************************************
* Function Name: mtb_ctp_ft6146_init
********************************************************************************
* Performs FT6146-M00 Touch panel driver initialization using I2C interface.
*
* \param *mtb_ft6146_config
* Pointer to FT6146 configuration structure
*
* \return cy_rslt_t
* Initialization status.
*
* \funcusage
* \snippet snippet/main.c snippet_mtb_ft6146_init
*
*******************************************************************************/
cy_rslt_t mtb_ctp_ft6146_init(mtb_ctp_ft6146_config_t* mtb_ft6146_config)
{
    cy_rslt_t result;
    ft6146_config = mtb_ft6146_config;

    cy_stc_sysint_t tp_int_cfg =
    {
        .intrSrc          = ft6146_config->int_num,
        .intrPriority     = TP_INTERRUPT_PRIORITY
    };

    /* Initialize reset pin gpio */
    Cy_GPIO_Pin_FastInit(ft6146_config->rst_port, ft6146_config->rst_pin,
                         CY_GPIO_DM_STRONG, GPIO_HIGH, HSIOM_SEL_GPIO);

    /* Initialize interrupt pin gpio */
    Cy_GPIO_Pin_FastInit(ft6146_config->int_port, ft6146_config->int_pin, CY_GPIO_DM_PULLUP,
                         GPIO_HIGH, HSIOM_SEL_GPIO);
    Cy_GPIO_SetInterruptEdge(ft6146_config->int_port, ft6146_config->int_pin,
                             CY_GPIO_INTR_FALLING);
    Cy_GPIO_SetInterruptMask(ft6146_config->int_port, ft6146_config->int_pin, SET_VAL);
    Cy_SysInt_Init(&tp_int_cfg, &mtb_ctp_ft6146_interrupt_handler);
    NVIC_EnableIRQ((IRQn_Type)tp_int_cfg.intrSrc);

    /* RST - LOW */
    Cy_GPIO_Write(ft6146_config->rst_port, ft6146_config->rst_pin, GPIO_LOW);
    Cy_SysLib_Delay(RST_PIN_LOW_HOLD_TIME_MS);

    /* RST - HIGH */
    Cy_GPIO_Write(ft6146_config->rst_port, ft6146_config->rst_pin, GPIO_HIGH);
    Cy_SysLib_Delay(POWER_ON_DELAY_MS);

    /* To check whether the FT6146 touch IC is alive or not */
    result = mtb_ctp_ft6146_is_alive();

    return result;
}


/*******************************************************************************
* Function Name: mtb_ctp_ft6146_read_raw_touch_data
********************************************************************************
* This function reads the raw x, y coordinate data from the touch sensor.
*
* \param *touch_data
* Pointer to the buffer to store touch data.
*
* \param size
* Size of the buffer to store touch data.
*
* \return cy_en_scb_i2c_status_t
* I2C error status
*
*******************************************************************************/
static cy_en_scb_i2c_status_t mtb_ctp_ft6146_read_raw_touch_data(uint8_t* touch_data, int size)
{
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
    uint8_t get_touch_data = MTB_CTP_REG_READ_TOUCH_DATA;

    if (NULL != touch_data)
    {
        i2c_status = mtb_ctp_i2c_write_packet(&get_touch_data, sizeof(get_touch_data));
        if (CY_SCB_I2C_MASTER_WR_CMPLT_EVENT == i2c_status)
        {
            i2c_status = mtb_ctp_i2c_read_packet(touch_data, size);
        }
    }

    return i2c_status;
}


/*******************************************************************************
* Function Name: mtb_ctp_ft6146_get_single_touch
********************************************************************************
* Reads touch data from the FT6146-M00 touch panel driver using I2C interface.
*
* \param *touch_x
* Pointer to the variable of X touch co-ordinate.
*
* \param *touch_y
* Pointer to the variable of Y touch co-ordinate
*
* \return cy_en_scb_i2c_status_t
* I2C error status
*
*******************************************************************************/
cy_en_scb_i2c_status_t mtb_ctp_ft6146_get_single_touch(int* touch_x, int* touch_y)
{
    cy_en_scb_i2c_status_t i2c_status = CY_SCB_I2C_SUCCESS;
    static uint8_t touch_buff[TOUCH_BUFFER_SIZE];
    static uint32_t prev_touch_x = RESET_VAL;
    static uint32_t prev_touch_y = RESET_VAL;
    uint32_t x_raw = 0;
    uint32_t y_raw = 0;

    i2c_status = mtb_ctp_ft6146_read_raw_touch_data(touch_buff, sizeof(touch_buff));

    if (CY_SCB_I2C_SUCCESS == i2c_status)
    {
        x_raw = ((touch_buff[MTB_CTP_TOUCH_OFFSET_XH + SINGLE_TOUCH_SIZE] & XL_MASK) << BYTE_SHIFT)
                + (touch_buff[MTB_CTP_TOUCH_OFFSET_XL + SINGLE_TOUCH_SIZE] & XH_MASK);

        y_raw= ((touch_buff[MTB_CTP_TOUCH_OFFSET_YH + SINGLE_TOUCH_SIZE] & YL_MASK) << BYTE_SHIFT)
               + (touch_buff[MTB_CTP_TOUCH_OFFSET_YL + SINGLE_TOUCH_SIZE] & YH_MASK);

        if ((prev_touch_x != x_raw) || (prev_touch_y != y_raw))
        {
            prev_touch_x = x_raw;
            prev_touch_y = y_raw;

            *touch_x = (int)((x_raw * DISP_VERTICAL_MAX) / max_tp_val_x);
            *touch_y = (int)((y_raw * DISP_HORIZONTAL_MAX) / max_tp_val_y);
        }
    }

    return i2c_status;
}


/* [] END OF FILE */
