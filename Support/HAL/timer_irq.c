/******************************************************************************
	timer_irq.c
Author:   <sergio.salazar.santos@gmail.com>
License:  GNU General Public License
Hardware: STM32GXXX
*******************************************************************************/
#include "stm32x_irq.h"
#include <stm32g4xx.h>

/********************************************************************
 * TIM1 (ADVANCED TIMER)
 ********************************************************************/
void TIM1_BRK_TIM15_IRQHandler(void)
{
    uint32_t sr, dier;

    /****************************************************************
     * TIM1
     ****************************************************************/
    sr   = TIM1->SR;
    dier = TIM1->DIER;

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM1->SR = ~TIM_SR_BIF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->break_event != NULL)
            irq()->timer->tim1->break_event();
        else
            tim1_brk_callback();
    }

    /* Break 2 (STM32G4) */
    if ((sr & TIM_SR_B2IF) && (dier & TIM_DIER_BIE))
    {
        TIM1->SR = ~TIM_SR_B2IF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->break2_event != NULL)
            irq()->timer->tim1->break2_event();
        else
            tim1_brk2_callback();
    }

    /****************************************************************
     * TIM15
     ****************************************************************/
    sr   = TIM15->SR;
    dier = TIM15->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM15->SR = ~TIM_SR_UIF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->update != NULL)
            irq()->timer->tim15->update();
        else
            tim15_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM15->SR = ~TIM_SR_CC1IF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->cc1 != NULL)
            irq()->timer->tim15->cc1();
        else
            tim15_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM15->SR = ~TIM_SR_CC2IF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->cc2 != NULL)
            irq()->timer->tim15->cc2();
        else
            tim15_cc2_callback();
    }

    /* Trigger */
    if ((sr & TIM_SR_TIF) && (dier & TIM_DIER_TIE))
    {
        TIM15->SR = ~TIM_SR_TIF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->trigger != NULL)
            irq()->timer->tim15->trigger();
        else
            tim15_trg_callback();
    }

    /* Commutation */
    if ((sr & TIM_SR_COMIF) && (dier & TIM_DIER_COMIE))
    {
        TIM15->SR = ~TIM_SR_COMIF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->commutation != NULL)
            irq()->timer->tim15->commutation();
        else
            tim15_com_callback();
    }

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM15->SR = ~TIM_SR_BIF;
        (void)TIM15->SR;

        if (irq()->timer->tim15->break_event != NULL)
            irq()->timer->tim15->break_event();
        else
            tim15_brk_callback();
    }
}

void TIM1_UP_TIM16_IRQHandler(void)
{
    uint32_t sr, dier;

    /****************************************************************
     * TIM1
     ****************************************************************/
    sr   = TIM1->SR;
    dier = TIM1->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM1->SR = ~TIM_SR_UIF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->update != NULL)
            irq()->timer->tim1->update();
        else
            tim1_u_callback();
    }

    /****************************************************************
     * TIM16
     ****************************************************************/
    sr   = TIM16->SR;
    dier = TIM16->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM16->SR = ~TIM_SR_UIF;
        (void)TIM16->SR;

        if (irq()->timer->tim16->update != NULL)
            irq()->timer->tim16->update();
        else
            tim16_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM16->SR = ~TIM_SR_CC1IF;
        (void)TIM16->SR;

        if (irq()->timer->tim16->cc1 != NULL)
            irq()->timer->tim16->cc1();
        else
            tim16_cc1_callback();
    }

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM16->SR = ~TIM_SR_BIF;
        (void)TIM16->SR;

        if (irq()->timer->tim16->break_event != NULL)
            irq()->timer->tim16->break_event();
        else
            tim16_brk_callback();
    }
}

void TIM1_TRG_COM_IRQHandler(void)
{
    uint32_t sr, dier;

    /****************************************************************
     * TIM1
     ****************************************************************/
    sr   = TIM1->SR;
    dier = TIM1->DIER;

    /* Trigger */
    if ((sr & TIM_SR_TIF) && (dier & TIM_DIER_TIE))
    {
        TIM1->SR = ~TIM_SR_TIF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->trigger != NULL)
            irq()->timer->tim1->trigger();
        else
            tim1_trg_callback();
    }

    /* Commutation */
    if ((sr & TIM_SR_COMIF) && (dier & TIM_DIER_COMIE))
    {
        TIM1->SR = ~TIM_SR_COMIF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->commutation != NULL)
            irq()->timer->tim1->commutation();
        else
            tim1_com_callback();
    }

    /****************************************************************
     * TIM17
     ****************************************************************/
    sr   = TIM17->SR;
    dier = TIM17->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM17->SR = ~TIM_SR_UIF;
        (void)TIM17->SR;

        if (irq()->timer->tim17->update != NULL)
            irq()->timer->tim17->update();
        else
            tim17_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM17->SR = ~TIM_SR_CC1IF;
        (void)TIM17->SR;

        if (irq()->timer->tim17->cc1 != NULL)
            irq()->timer->tim17->cc1();
        else
            tim17_cc1_callback();
    }

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM17->SR = ~TIM_SR_BIF;
        (void)TIM17->SR;

        if (irq()->timer->tim17->break_event != NULL)
            irq()->timer->tim17->break_event();
        else
            tim17_brk_callback();
    }
}

void TIM1_CC_IRQHandler(void)
{
    uint32_t sr   = TIM1->SR;
    uint32_t dier = TIM1->DIER;

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM1->SR = ~TIM_SR_CC1IF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->cc1 != NULL)
            irq()->timer->tim1->cc1();
        else
            tim1_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM1->SR = ~TIM_SR_CC2IF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->cc2 != NULL)
            irq()->timer->tim1->cc2();
        else
            tim1_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM1->SR = ~TIM_SR_CC3IF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->cc3 != NULL)
            irq()->timer->tim1->cc3();
        else
            tim1_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM1->SR = ~TIM_SR_CC4IF;
        (void)TIM1->SR;

        if (irq()->timer->tim1->cc4 != NULL)
            irq()->timer->tim1->cc4();
        else
            tim1_cc4_callback();
    }
}

/********************************************************************
 * TIM8 (ADVANCED TIMER)
 ********************************************************************/
void TIM8_BRK_IRQHandler(void)
{
    uint32_t sr   = TIM8->SR;
    uint32_t dier = TIM8->DIER;

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM8->SR = ~TIM_SR_BIF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->break_event != NULL)
            irq()->timer->tim8->break_event();
        else
            tim8_brk_callback();
    }

    /* Break 2 (STM32G4) */
    if ((sr & TIM_SR_B2IF) && (dier & TIM_DIER_BIE))
    {
        TIM8->SR = ~TIM_SR_B2IF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->break2_event != NULL)
            irq()->timer->tim8->break2_event();
        else
            tim8_brk2_callback();
    }
}

void TIM8_UP_IRQHandler(void)
{
    uint32_t sr   = TIM8->SR;
    uint32_t dier = TIM8->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM8->SR = ~TIM_SR_UIF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->update != NULL)
            irq()->timer->tim8->update();
        else
            tim8_u_callback();
    }
}

void TIM8_TRG_COM_IRQHandler(void)
{
    uint32_t sr   = TIM8->SR;
    uint32_t dier = TIM8->DIER;

    /* Trigger */
    if ((sr & TIM_SR_TIF) && (dier & TIM_DIER_TIE))
    {
        TIM8->SR = ~TIM_SR_TIF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->trigger != NULL)
            irq()->timer->tim8->trigger();
        else
            tim8_trg_callback();
    }

    /* Commutation */
    if ((sr & TIM_SR_COMIF) && (dier & TIM_DIER_COMIE))
    {
        TIM8->SR = ~TIM_SR_COMIF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->commutation != NULL)
            irq()->timer->tim8->commutation();
        else
            tim8_com_callback();
    }
}

void TIM8_CC_IRQHandler(void)
{
    uint32_t sr   = TIM8->SR;
    uint32_t dier = TIM8->DIER;

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM8->SR = ~TIM_SR_CC1IF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->cc1 != NULL)
            irq()->timer->tim8->cc1();
        else
            tim8_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM8->SR = ~TIM_SR_CC2IF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->cc2 != NULL)
            irq()->timer->tim8->cc2();
        else
            tim8_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM8->SR = ~TIM_SR_CC3IF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->cc3 != NULL)
            irq()->timer->tim8->cc3();
        else
            tim8_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM8->SR = ~TIM_SR_CC4IF;
        (void)TIM8->SR;

        if (irq()->timer->tim8->cc4 != NULL)
            irq()->timer->tim8->cc4();
        else
            tim8_cc4_callback();
    }
}

/********************************************************************
 * TIM2–TIM5 (GENERAL PURPOSE TIMERS)
 ********************************************************************/
void TIM2_IRQHandler(void)
{
    uint32_t sr   = TIM2->SR;
    uint32_t dier = TIM2->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM2->SR = ~TIM_SR_UIF;
        (void)TIM2->SR;

        if (irq()->timer->tim2->update != NULL)
            irq()->timer->tim2->update();
        else
            tim2_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM2->SR = ~TIM_SR_CC1IF;
        (void)TIM2->SR;

        if (irq()->timer->tim2->cc1 != NULL)
            irq()->timer->tim2->cc1();
        else
            tim2_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM2->SR = ~TIM_SR_CC2IF;
        (void)TIM2->SR;

        if (irq()->timer->tim2->cc2 != NULL)
            irq()->timer->tim2->cc2();
        else
            tim2_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM2->SR = ~TIM_SR_CC3IF;
        (void)TIM2->SR;

        if (irq()->timer->tim2->cc3 != NULL)
            irq()->timer->tim2->cc3();
        else
            tim2_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM2->SR = ~TIM_SR_CC4IF;
        (void)TIM2->SR;

        if (irq()->timer->tim2->cc4 != NULL)
            irq()->timer->tim2->cc4();
        else
            tim2_cc4_callback();
    }
}

void TIM3_IRQHandler(void)
{
    uint32_t sr   = TIM3->SR;
    uint32_t dier = TIM3->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM3->SR = ~TIM_SR_UIF;
        (void)TIM3->SR;

        if (irq()->timer->tim3->update != NULL)
            irq()->timer->tim3->update();
        else
            tim3_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM3->SR = ~TIM_SR_CC1IF;
        (void)TIM3->SR;

        if (irq()->timer->tim3->cc1 != NULL)
            irq()->timer->tim3->cc1();
        else
            tim3_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM3->SR = ~TIM_SR_CC2IF;
        (void)TIM3->SR;

        if (irq()->timer->tim3->cc2 != NULL)
            irq()->timer->tim3->cc2();
        else
            tim3_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM3->SR = ~TIM_SR_CC3IF;
        (void)TIM3->SR;

        if (irq()->timer->tim3->cc3 != NULL)
            irq()->timer->tim3->cc3();
        else
            tim3_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM3->SR = ~TIM_SR_CC4IF;
        (void)TIM3->SR;

        if (irq()->timer->tim3->cc4 != NULL)
            irq()->timer->tim3->cc4();
        else
            tim3_cc4_callback();
    }
}

void TIM4_IRQHandler(void)
{
    uint32_t sr   = TIM4->SR;
    uint32_t dier = TIM4->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM4->SR = ~TIM_SR_UIF;
        (void)TIM4->SR;

        if (irq()->timer->tim4->update != NULL)
            irq()->timer->tim4->update();
        else
            tim4_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM4->SR = ~TIM_SR_CC1IF;
        (void)TIM4->SR;

        if (irq()->timer->tim4->cc1 != NULL)
            irq()->timer->tim4->cc1();
        else
            tim4_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM4->SR = ~TIM_SR_CC2IF;
        (void)TIM4->SR;

        if (irq()->timer->tim4->cc2 != NULL)
            irq()->timer->tim4->cc2();
        else
            tim4_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM4->SR = ~TIM_SR_CC3IF;
        (void)TIM4->SR;

        if (irq()->timer->tim4->cc3 != NULL)
            irq()->timer->tim4->cc3();
        else
            tim4_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM4->SR = ~TIM_SR_CC4IF;
        (void)TIM4->SR;

        if (irq()->timer->tim4->cc4 != NULL)
            irq()->timer->tim4->cc4();
        else
            tim4_cc4_callback();
    }
}

void TIM5_IRQHandler(void)
{
    uint32_t sr   = TIM5->SR;
    uint32_t dier = TIM5->DIER;

    /* Update */
    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM5->SR = ~TIM_SR_UIF;
        (void)TIM5->SR;

        if (irq()->timer->tim5->update != NULL)
            irq()->timer->tim5->update();
        else
            tim5_u_callback();
    }

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM5->SR = ~TIM_SR_CC1IF;
        (void)TIM5->SR;

        if (irq()->timer->tim5->cc1 != NULL)
            irq()->timer->tim5->cc1();
        else
            tim5_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM5->SR = ~TIM_SR_CC2IF;
        (void)TIM5->SR;

        if (irq()->timer->tim5->cc2 != NULL)
            irq()->timer->tim5->cc2();
        else
            tim5_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM5->SR = ~TIM_SR_CC3IF;
        (void)TIM5->SR;

        if (irq()->timer->tim5->cc3 != NULL)
            irq()->timer->tim5->cc3();
        else
            tim5_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM5->SR = ~TIM_SR_CC4IF;
        (void)TIM5->SR;

        if (irq()->timer->tim5->cc4 != NULL)
            irq()->timer->tim5->cc4();
        else
            tim5_cc4_callback();
    }
}

/********************************************************************
 * TIM6–TIM7 (BASIC TIMERS)
 ********************************************************************/
void TIM6_DACUNDER_IRQHandler(void)
{
    uint32_t sr   = TIM6->SR;
    uint32_t dier = TIM6->DIER;

    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM6->SR = ~TIM_SR_UIF;
        (void)TIM6->SR;

        if (irq()->timer->tim6->update != NULL)
            irq()->timer->tim6->update();
        else
            tim6_u_callback();
    }
}

void TIM7_IRQHandler(void)
{
    uint32_t sr   = TIM7->SR;
    uint32_t dier = TIM7->DIER;

    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM7->SR = ~TIM_SR_UIF;
        (void)TIM7->SR;

        if (irq()->timer->tim7->update != NULL)
            irq()->timer->tim7->update();
        else
            tim7_u_callback();
    }
}

/********************************************************************
 * TIM20 (ADVANCED TIMER - G473)
 ********************************************************************/
void TIM20_UP_IRQHandler(void)
{
    uint32_t sr   = TIM20->SR;
    uint32_t dier = TIM20->DIER;

    if ((sr & TIM_SR_UIF) && (dier & TIM_DIER_UIE))
    {
        TIM20->SR = ~TIM_SR_UIF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->update != NULL)
            irq()->timer->tim20->update();
        else
            tim20_u_callback();
    }
}

void TIM20_CC_IRQHandler(void)
{
    uint32_t sr   = TIM20->SR;
    uint32_t dier = TIM20->DIER;

    /* Capture / Compare 1 */
    if ((sr & TIM_SR_CC1IF) && (dier & TIM_DIER_CC1IE))
    {
        TIM20->SR = ~TIM_SR_CC1IF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->cc1 != NULL)
            irq()->timer->tim20->cc1();
        else
            tim20_cc1_callback();
    }

    /* Capture / Compare 2 */
    if ((sr & TIM_SR_CC2IF) && (dier & TIM_DIER_CC2IE))
    {
        TIM20->SR = ~TIM_SR_CC2IF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->cc2 != NULL)
            irq()->timer->tim20->cc2();
        else
            tim20_cc2_callback();
    }

    /* Capture / Compare 3 */
    if ((sr & TIM_SR_CC3IF) && (dier & TIM_DIER_CC3IE))
    {
        TIM20->SR = ~TIM_SR_CC3IF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->cc3 != NULL)
            irq()->timer->tim20->cc3();
        else
            tim20_cc3_callback();
    }

    /* Capture / Compare 4 */
    if ((sr & TIM_SR_CC4IF) && (dier & TIM_DIER_CC4IE))
    {
        TIM20->SR = ~TIM_SR_CC4IF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->cc4 != NULL)
            irq()->timer->tim20->cc4();
        else
            tim20_cc4_callback();
    }
}

void TIM20_TRG_COM_IRQHandler(void)
{
    uint32_t sr   = TIM20->SR;
    uint32_t dier = TIM20->DIER;

    /* Trigger */
    if ((sr & TIM_SR_TIF) && (dier & TIM_DIER_TIE))
    {
        TIM20->SR = ~TIM_SR_TIF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->trigger != NULL)
            irq()->timer->tim20->trigger();
        else
            tim20_trg_callback();
    }

    /* Commutation */
    if ((sr & TIM_SR_COMIF) && (dier & TIM_DIER_COMIE))
    {
        TIM20->SR = ~TIM_SR_COMIF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->commutation != NULL)
            irq()->timer->tim20->commutation();
        else
            tim20_com_callback();
    }
}

void TIM20_BRK_IRQHandler(void)
{
    uint32_t sr   = TIM20->SR;
    uint32_t dier = TIM20->DIER;

    /* Break */
    if ((sr & TIM_SR_BIF) && (dier & TIM_DIER_BIE))
    {
        TIM20->SR = ~TIM_SR_BIF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->break_event != NULL)
            irq()->timer->tim20->break_event();
        else
            tim20_brk_callback();
    }

    /* Break 2 */
    if ((sr & TIM_SR_B2IF) && (dier & TIM_DIER_BIE))
    {
        TIM20->SR = ~TIM_SR_B2IF;
        (void)TIM20->SR;

        if (irq()->timer->tim20->break2_event != NULL)
            irq()->timer->tim20->break2_event();
        else
            tim20_brk2_callback();
    }
}
/*** EOF ***/
