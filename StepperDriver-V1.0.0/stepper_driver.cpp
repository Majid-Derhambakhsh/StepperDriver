/*
------------------------------------------------------------------------------
~ File   : stepper_driver.cpp
~ Author : Majid Derhambakhsh
~ Version: V1.0.0
~ Created: Jun 12, 2021 12:13:43 AM
~ Brief  :
~ Support: 
           E-Mail : Majid.do16@gmail.com (subject : Embedded Library Support)
		   
           Github : https://github.com/Majid-Derhambakhsh
------------------------------------------------------------------------------
~ Description:    

~ Attention  :    

~ Changes    :
------------------------------------------------------------------------------
*/

/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Include ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
#include "stepper_driver.h"

/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Defines ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Variable ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Enum ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Struct ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Object ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ Function ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
/* :::::::::::::: Constructor ::::::::::::: */
Stepper::Stepper(){}

Stepper::Stepper(GPIO_TypeDef *enGPIO, uint32_t enPIN, GPIO_TypeDef *dirGPIO,
		uint32_t dirPIN, GPIO_TypeDef *clkGPIO, uint32_t clkPIN,
		uint32_t  numberOfSteps, uint16_t  rpm,
		uint32_t minDelay, uint32_t startDelay, uint8_t accelCoef):
				_isStop(false),minDelay(minDelay),
				startDelay(startDelay),accelCoef(accelCoef), CallBackFunk(nullptr)
{

	/* ~~~~~~~~~~~~~~~ Stepper param ~~~~~~~~~~~~~~~ */
	_numberOfSteps = numberOfSteps;
	_stepDelay     = ((60L * 1000L) / _numberOfSteps) / rpm;

	/* ~~~~~~~~~~~~~~~~ Calculation ~~~~~~~~~~~~~~~~ */
	_angRatio      = 360.0F / _numberOfSteps;

	/* ~~~~~~~~~~~~~~~~ Stepper GPIO ~~~~~~~~~~~~~~~ */
	_enGPIO        = enGPIO;
	_enPIN         = enPIN;
	_dirGPIO       = dirGPIO;
	_dirPIN        = dirPIN;
	_clkGPIO       = clkGPIO;
	_clkPIN        = clkPIN;

}

/* ::::::::::::::::: Init ::::::::::::::::: */
void Stepper::Init(GPIO_TypeDef *enGPIO, uint32_t enPIN, GPIO_TypeDef *dirGPIO,
		uint32_t dirPIN, GPIO_TypeDef *clkGPIO, uint32_t clkPIN,
		uint32_t  numberOfSteps, uint16_t  rpm,
		uint32_t minDelay, uint32_t startDelay, uint8_t accelCoef)
{

	this->minDelay = minDelay;
	this->startDelay = startDelay;
	this->accelCoef = accelCoef;

	/* ~~~~~~~~~~~~~~~ Stepper param ~~~~~~~~~~~~~~~ */
	_numberOfSteps = numberOfSteps;
	_stepDelay     = ((60L * 1000L) / _numberOfSteps) / rpm;

	/* ~~~~~~~~~~~~~~~~ Calculation ~~~~~~~~~~~~~~~~ */
	_angRatio      = 360.0F / _numberOfSteps;

	/* ~~~~~~~~~~~~~~~~ Stepper GPIO ~~~~~~~~~~~~~~~ */
	_enGPIO        = enGPIO;
	_enPIN         = enPIN;
	_dirGPIO       = dirGPIO;
	_dirPIN        = dirPIN;
	_clkGPIO       = clkGPIO;
	_clkPIN        = clkPIN;

}
void Stepper::SetSpeed(uint16_t rpm)
{
	_stepDelay = ((60L * 1000L) / _numberOfSteps) / rpm;
}

/* ::::::::::::::: Position ::::::::::::::: */
void Stepper::Step(int32_t step)
{
    /* ~~~~~~~~~~~~~~~ Check direction ~~~~~~~~~~~~~~~ */
    if (step > 0)
    {
        HAL_GPIO_WritePin(_dirGPIO, _dirPIN, GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(_dirGPIO, _dirPIN, GPIO_PIN_SET);
    }

    /* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
    step = abs(step);

    // Параметры акселерации
    const uint32_t accelerationSteps = step / accelCoef; // Количество шагов для разгона
    const uint32_t decelerationSteps = step / accelCoef; // Количество шагов для торможения

    uint32_t currentDelay = startDelay;
    uint32_t stepCount = 0;

    while (step > 0 && !_isStop)
    {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
        // Расчет текущей задержки
        if (stepCount < accelerationSteps)
        {
            // Фаза разгона
            currentDelay = startDelay - (startDelay - minDelay) * stepCount / accelerationSteps;
        }
        else if (step > decelerationSteps)
        {

            // Фаза постоянной скорости
            currentDelay = minDelay;
        }

        else
        {
            // Фаза торможения
            currentDelay = minDelay + (startDelay - minDelay) * (decelerationSteps - step) / decelerationSteps;
        }
#pragma GCC diagnostic pop

        HAL_GPIO_WritePin(_clkGPIO, _clkPIN, GPIO_PIN_RESET);
        for(volatile uint32_t i = 0; i < currentDelay; i++){};
        HAL_GPIO_WritePin(_clkGPIO, _clkPIN, GPIO_PIN_SET);
        for(volatile uint32_t i = 0; i < currentDelay; i++){};

        step--;
        stepCount++;
    }

    if(CallBackFunk != nullptr && !_isStop)
        CallBackFunk();
    ResetStop();
}
void Stepper::Step(int32_t step, StepperRun_T func)
{
    /* ~~~~~~~~~~~~~~~ Check direction ~~~~~~~~~~~~~~~ */
    if (step > 0)
    {
        HAL_GPIO_WritePin(_dirGPIO, _dirPIN, GPIO_PIN_RESET);
    }
    else
    {
        HAL_GPIO_WritePin(_dirGPIO, _dirPIN, GPIO_PIN_SET);
    }

    /* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */
    step = abs(step);

    // Параметры акселерации

    const uint32_t accelerationSteps = step / accelCoef; // Количество шагов для разгона
    const uint32_t decelerationSteps = step / accelCoef; // Количество шагов для торможения

    uint32_t currentDelay = startDelay;
    uint32_t stepCount = 0;

    while (step > 0 && !_isStop)
    {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
        // Расчет текущей задержки
        if (stepCount < accelerationSteps)
        {
            // Фаза разгона
            currentDelay = startDelay - (startDelay - minDelay) * stepCount / accelerationSteps;
        }
        else if (step > decelerationSteps)
        {
            // Фаза постоянной скорости
            currentDelay = minDelay;
        }
        else
        {
            // Фаза торможения
            currentDelay = minDelay + (startDelay - minDelay) * (decelerationSteps - step) / decelerationSteps;
        }
#pragma GCC diagnostic pop

        HAL_GPIO_WritePin(_clkGPIO, _clkPIN, GPIO_PIN_RESET);
        for(volatile uint32_t i = 0; i < currentDelay; i++){};
        HAL_GPIO_WritePin(_clkGPIO, _clkPIN, GPIO_PIN_SET);
        for(volatile uint32_t i = 0; i < currentDelay; i++){};

        func(step);

        step--;
        stepCount++;
    }

    if(CallBackFunk != nullptr && !_isStop)
        CallBackFunk();
    ResetStop();
}
void Stepper::StepAngle(float ang)
{
	Stepper::Step((int32_t)(ang / _angRatio));
}

void Stepper::SetCallBackAfterMovement(void (*CallBackFunk)())
{
	this->CallBackFunk = CallBackFunk;
}

void Stepper::Stop()
{
	_isStop = true;
}

void Stepper::ResetStop()
{
	_isStop = false;
}

void Stepper::SetStartDelay(uint32_t startDelay)
{
	this->startDelay = startDelay;
}

void Stepper::SetMinDelay(uint32_t minDelay)
{
	this->minDelay = minDelay;
}

void Stepper::SetAccelerationCoefficient(uint8_t accelCoef)
{
	this->accelCoef = accelCoef;
}
/* ~~~~~~~~~~~~~~~~~~~~~~~~~~~ End of the program ~~~~~~~~~~~~~~~~~~~~~~~~~~ */
