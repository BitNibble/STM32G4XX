/******************************************************************************
	rtc_irq.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32GXXX
*******************************************************************************/
#include "stm32x_irq.h"
#include <stm32g4xx.h>

void RTC_ALARM_IRQHandler(void)
{
    uint32_t sr = RTC->SR;
    uint32_t cr = RTC->CR;

    /* Alarm A / Alarm B */
    if (((sr & RTC_SR_ALRAF) && (cr & RTC_CR_ALRAIE)) ||
        ((sr & RTC_SR_ALRBF) && (cr & RTC_CR_ALRBIE)))
    {
        uint32_t clear_mask = 0;
        if ((sr & RTC_SR_ALRAF) && (cr & RTC_CR_ALRAIE))
        {
            clear_mask |= RTC_SCR_CALRAF;
        }
        if ((sr & RTC_SR_ALRBF) && (cr & RTC_CR_ALRBIE))
        {
            clear_mask |= RTC_SCR_CALRBF;
        }

        RTC->SCR = clear_mask;
        (void)RTC->SR;

        if (irq()->rtc->Alarm != NULL)
        {
            irq()->rtc->Alarm();
        }
        else
        {
            rtc_alarm_callback();
        }
    }
}

void RTC_WKUP_IRQHandler(void)
{
    if ((RTC->SR & RTC_SR_WUTF) && (RTC->CR & RTC_CR_WUTIE))
    {
        RTC->SCR = RTC_SCR_CWUTF;
        (void)RTC->SR;

        if (irq()->rtc->WakeUp != NULL)
        {
            irq()->rtc->WakeUp();
        }
        else
        {
            rtc_wakeup_callback();
        }
    }
}

void RTC_TAMP_CSS_LSE_IRQHandler(void)
{
    uint32_t rtc_sr  = RTC->SR;
    uint32_t rtc_cr  = RTC->CR;
    uint32_t tamp_sr = TAMP->SR;
    uint32_t tamp_ier = TAMP->IER;

    /* TimeStamp Overrun (check before clearing TSF) */
    if ((rtc_sr & RTC_SR_TSOVF) && (rtc_cr & RTC_CR_TSIE))
    {
        RTC->SCR = RTC_SCR_CTSOVF;
        (void)RTC->SR;

        if (irq()->rtc->Overrun != NULL)
        {
            irq()->rtc->Overrun();
        }
        else
        {
            rtc_overrun_callback();
        }
    }

    /* TimeStamp */
    if ((rtc_sr & RTC_SR_TSF) && (rtc_cr & RTC_CR_TSIE))
    {
        RTC->SCR = RTC_SCR_CTSF;
        (void)RTC->SR;

        if (irq()->rtc->TimeStamp != NULL)
        {
            irq()->rtc->TimeStamp();
        }
        else
        {
            rtc_timestamp_callback();
        }
    }

    /* Tamper (TAMP1 / TAMP2 / TAMP3) */
    uint32_t tamp_active = tamp_sr & tamp_ier & (TAMP_SR_TAMP1F | TAMP_SR_TAMP2F | TAMP_SR_TAMP3F);
    if (tamp_active)
    {
        TAMP->SCR = tamp_active;
        (void)TAMP->SR;

        if (irq()->rtc->Tamper != NULL)
        {
            irq()->rtc->Tamper();
        }
        else
        {
            rtc_tamper_callback();
        }
    }
}

/*** EOF ***/
