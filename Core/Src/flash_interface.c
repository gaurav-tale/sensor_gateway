/**
  ******************************************************************************
  * @file    EEPROM_Emul/Porting/STM32G0/flash_interface.c
  * @author  MCD Application Team
  * @brief   This file provides all the EEPROM emulation flash interface functions.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "flash_interface.h"

/** @addtogroup EEPROM_Emulation
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private constants ---------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
#ifdef FLASH_BANK_2
static uint32_t GetBankNumber(uint32_t Address);
#endif
EE_Status ReadVariable(uint32_t Address, uint32_t* pData);

/* Exported functions --------------------------------------------------------*/
/* Private functions ---------------------------------------------------------*/
/** @addtogroup EEPROM_Private_Functions
  * @{
  */

/**
  * @brief  Write a double word at the given address in Flash
  * @param  Address Where to write
  * @param  Data What to write
  * @retval EE_Status
  *           - EE_OK: on success
  *           - EE_WRITE_ERROR: if an error occurs
  */
HAL_StatusTypeDef FI_WriteDoubleWord(uint32_t Address, uint64_t Data)
{
	HAL_StatusTypeDef status = HAL_ERROR;

	if ((Address >= FLASH_BASE) && (Address <= (FLASH_END_ADDRESS - (uint32_t)sizeof(uint64_t))))
	{
		status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, Address, Data);
	}

	return status;
}

/**
  * @brief  Erase a page in polling mode
  * @param  Address of page that needs to be erased
  * @param  NbPages Number of pages to erase
  * @retval EE_Status
  *           - EE_OK: on success
  *           - EE error code: if an error occurs
  */
EE_Status FI_PageErase(uint32_t Address, uint16_t NbPages)
{
	EE_Status status = EE_OK;
	FLASH_EraseInitTypeDef s_eraseinit = {0};
	uint32_t page_error = 0U;

	if ((NbPages == 0U) || (Address < FLASH_BASE) || (Address >= FLASH_END_ADDRESS))
	{
		return EE_READ_OVER_LIMIT_ERROR;
	}

#ifdef FLASH_BANK_2
	uint32_t bank = GetBankNumber(Address);
	s_eraseinit.Banks       = bank;
#endif

	s_eraseinit.TypeErase   = FLASH_TYPEERASE_PAGES;
	s_eraseinit.NbPages     = NbPages;
	s_eraseinit.Page        = PAGE(Address);

	/* Erase the Page: Set Page status to ERASED status */
	if (HAL_FLASHEx_Erase(&s_eraseinit, &page_error) != HAL_OK)
	{
		status = EE_ERASE_ERROR;
	}
	return status;
}

/**
  * @brief  Erase a page with interrupt enabled
  * @param  Address of page that needs to be erased
  * @param  NbPages Number of pages to erase
  * @retval EE_Status
  *           - EE_OK: on success
  *           - EE error code: if an error occurs
  */
EE_Status FI_PageErase_IT(uint32_t Address, uint16_t NbPages)
{
	EE_Status status = EE_OK;
	FLASH_EraseInitTypeDef s_eraseinit = {0};

	if ((NbPages == 0U) || (Address < FLASH_BASE) || (Address >= FLASH_END_ADDRESS))
	{
		return EE_READ_OVER_LIMIT_ERROR;
	}

#ifdef FLASH_BANK_2
	uint32_t bank = GetBankNumber(Address);
	s_eraseinit.Banks       = bank;
#endif

	s_eraseinit.TypeErase   = FLASH_TYPEERASE_PAGES;
	s_eraseinit.NbPages     = NbPages;
	s_eraseinit.Page        = PAGE(Address);

	/* Erase the Page: Set Page status to ERASED status */
	if (HAL_FLASHEx_Erase_IT(&s_eraseinit) != HAL_OK)
	{
		status = EE_ERASE_ERROR;
	}
	return status;
}

#ifdef FLASH_BANK_2
/**
  * @brief  Gets the bank of a given address
  * @param  Address Address of the FLASH Memory
  * @retval Bank_Number The bank of a given address
  */
static uint32_t GetBankNumber(uint32_t Address)
{
	uint32_t bank = 0U;

	if (OB_USER_DUALBANK_SWAP_DISABLE)
	{
		/* No Bank swap */
		if (Address < (FLASH_BASE + FLASH_BANK_SIZE))
		{
			bank = FLASH_BANK_1;
		}
		else
		{
			bank = FLASH_BANK_2;
		}
	}
	else
	{
		/* Bank swap */
		if (Address < (FLASH_BASE + FLASH_BANK_SIZE))
		{
			bank = FLASH_BANK_2;
		}
		else
		{
			bank = FLASH_BANK_1;
		}
	}

	return bank;
}
#endif

/**
  * @brief  Returns the last stored variable data, if found, which correspond to
  *         the passed virtual address
  * @param VirtAddress Variable virtual address on 16 bits (can't be 0x0000 or 0xFFFF)
  * @param  pData Variable containing the EE_DATA_TYPE read variable value
  * @retval EE_Status
  *           - EE_OK: if variable was found
  *           - EE error code: if an error occurs
  */
EE_Status ReadVariable(uint32_t Address, uint32_t* pData)
{
	if ((Address >= FLASH_BASE) && (Address < FLASH_END_ADDRESS))
	{
		*pData = *(__IO uint32_t*)(Address);
		return EE_OK;
	}
	return EE_READ_OVER_LIMIT_ERROR;
}

/**
  * @}
  */

/**
  * @}
  */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
