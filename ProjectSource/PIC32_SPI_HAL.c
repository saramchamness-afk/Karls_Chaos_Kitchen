/****************************************************************************
 Module
     PIC32_SPI_HAL.c
 Description
     Source file for the PIC32 SPI Hardware Abstraction Layer used in ME218
 Notes
     This is the prototype. Students will re-create this functionality
 History
 When           Who     What/Why
 -------------- ---     --------
  10/14/25 00:00 klg    added SPIOperate_HasSS1_Risen code
  10/03/21 12:32 jec    started coding
*****************************************************************************/
/*----------------------------- Include Files -----------------------------*/
#include <xc.h>
#include <stdbool.h> 
#include "PIC32_SPI_HAL.h"

/*--------------------------- External Variables --------------------------*/

/*----------------------------- Module Defines ----------------------------*/
// this is based on a 13 bit (max=8191) BRG register and 20MHz (50ns) PBCLK
#define MAX_SPI_PERIOD  ((8191+1)*2*50)
#define MAP_SS1 0b0011
#define MAP_SS2 0b0100
#define MAP_SDO1 0b0011
#define MAP_SDO2 0b0100

/*------------------------------ Module Types -----------------------------*/

/*---------------------------- Module Functions ---------------------------*/
static void selectModuleRegisters(SPI_Module_t WhichModule);
static bool isSPI_ModuleLegal( SPI_Module_t WhichModule);
static bool isSS_OutputPinLegal(SPI_Module_t WhichModule, 
                                SPI_PinMap_t WhichPin);
static bool isSDOPinLegal( SPI_PinMap_t WhichPin);

/*---------------------------- Module Variables ---------------------------*/
  // these will allow us to reference both SPI1 & SPI2 through these pointers
static volatile __SPI1CONbits_t * pSPICON;
static volatile __SPI1CON2bits_t * pSPICON2;
static volatile uint32_t * pSPIBRG;
static volatile uint32_t * pSPIBUF;

// these are the output mapping registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const outputMapRegisters[] = { &RPA0R, &RPA1R, 
                      &RPA2R, &RPA3R, &RPA4R, 
                      &RPB0R, &RPB1R, &RPB2R, &RPB3R, &RPB4R, &RPB5R, 
                      &RPB6R, &RPB7R, &RPB8R, &RPB9R, &RPB10R, &RPB11R, &RPB12R,
                      &RPB13R, &RPB14R, &RPB15R 
};

// these are the TRISxSET registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const setTRISRegisters[] = { &TRISASET, &TRISASET,
            &TRISASET, &TRISASET, &TRISASET,
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET,
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET, 
            &TRISBSET, &TRISBSET, &TRISBSET, &TRISBSET
};

// these are the TRISxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrTRISRegisters[] = { &TRISACLR, &TRISACLR,
            &TRISACLR, &TRISACLR, &TRISACLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR,
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR, 
            &TRISBCLR, &TRISBCLR, &TRISBCLR, &TRISBCLR
};

// these are the ANSELxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrANSELRegisters[] = { &ANSELACLR, &ANSELACLR,
         &ANSELACLR, &ANSELACLR, &ANSELACLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR,
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, 
         &ANSELBCLR, &ANSELBCLR, &ANSELBCLR, &ANSELBCLR
};

// these are the LATxSET registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const setLATRegisters[] = { &LATASET, &LATASET,
            &LATASET, &LATASET, &LATASET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET, &LATBSET,
            &LATBSET, &LATBSET, &LATBSET, &LATBSET
};

// these are the LATxCLR registers indexed by the SPI_PinMap_t value
static volatile uint32_t * const clrLATRegisters[] = { &LATACLR, &LATACLR,
            &LATACLR, &LATACLR, &LATACLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR,
            &LATBCLR, &LATBCLR, &LATBCLR, &LATBCLR
};

// these are the bit positions indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2BitPosn[] = { 1<<0, 1<<1,
         1<<2, 1<<3, 1<<4,
         1<<0, 1<<1, 1<<2, 1<<3, 1<<4, 1<<5,
         1<<6, 1<<7, 1<<8, 1<<9, 1<<10, 1<<11, 
         1<<12, 1<<13, 1<<14, 1<<15
};

// these are the INT pin mapping constants indexed by the SPI_PinMap_t value
static uint32_t const mapPinMap2INTConst[] = { 0b0000/*RA0*/, 0b0000/*RA1*/,
         0b0000/*RA2*/, 0b0000/*RA3*/, 0b0010/*RA4*/,
         0b0010/*RB0*/,0b0010/*RB1*/, 0b0100/*RB2*/, 0b0001/*RB3*/, 
         0b0010/*RB4*/, 0b0001/*RB5*/, 0b0001/*RB6*/, 0b0100/*RB7*/, 
         0b0100/*RB8*/, 0b0100/*RB9*/, 0b0011/*RB10*/, 0b0011/*RB11*/, 
         0/*RB12*/, 0b0011/*RB13*/, 0b0001/*RB14*/, 0b0011/*RB15*/
};

static SPI_PinMap_t const LegalSSOutPins[][5] = {{ SPI_RPA0, SPI_RPB3, SPI_RPB4, 
                                             SPI_RPB7,SPI_RPB15 },
                                             { SPI_RPA3, SPI_RPB0, SPI_RPB9, 
                                             SPI_RPB10,SPI_RPB14 }
};

static SPI_PinMap_t const LegalSDOxPins[] = { SPI_NO_PIN, SPI_RPA1, SPI_RPA2, 
                                              SPI_RPA4, SPI_RPB1, SPI_RPB2, 
                                              SPI_RPB5, SPI_RPB6, SPI_RPB8, 
                                              SPI_RPB11, SPI_RPB13
};

// software chip-select pin for each device, indexed by SPI_Device_t.
// Every entry defaults to SPI_NO_PIN (no CS driven). SPI_DEVICE_NONE is never
// reassigned; other devices get their pin from SPISetup_AssignDeviceCSPin.
static SPI_PinMap_t DeviceCSPin[SPI_NUM_DEVICES] = {
  [SPI_DEVICE_NONE]    = SPI_NO_PIN,
  [SPI_DEVICE_DISPLAY_1] = SPI_NO_PIN,
  [SPI_DEVICE_DISPLAY_2] = SPI_NO_PIN
};

/*------------------------------ Module Code ------------------------------*/


/****************************************************************************
 Function
    SPISetup_BasicConfig

 Description
   Should be the first function called when setting up an SPI module.
   1) Disables the selected SPI Module
   2) Configures the SPI clock to be based on PBCLK
   3) Disables the Framed mode
   4) Disables the Audio mode
   Further function calls from the SPI HAL will be necessary to complete 
   the module setup.
****************************************************************************/
bool SPISetup_BasicConfig(SPI_Module_t WhichModule)
{
  bool ReturnVal = true;
   
  // Make sure that we have a legal module specified
  if ( false == isSPI_ModuleLegal(WhichModule))
  {
      ReturnVal = false;
  }else // Legal module so set it up
  {
     selectModuleRegisters(WhichModule); 
  
    pSPICON->ON = 0;        // Disable the selected SPI Module
    pSPICON->MCLKSEL = 0;   // Configure the SPI clock to be based on PBCLK
    pSPICON->FRMEN = 0;     // Disable the Framed mode
    pSPICON2->AUDEN = 0;    // Disable the Audio mode
  }   
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetFollower

 Description
   Sets the selected SPI Module to Follower mode and configures the SPI CLK 
   pin as an input. NOTE: 
   1) Either this function or the SPISetup_SetLeader function 
   should be called immediately after the call to SPISetup_BasicConfig. 
   2) the PIC32 documentation refers to this mode as slave mode.
****************************************************************************/
bool SPISetup_SetFollower(SPI_Module_t WhichModule)
{
  bool ReturnVal = true;

  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // else set as follower
  else{
    selectModuleRegisters(WhichModule);
    pSPICON->MSTEN = 0; // set module to follower mode (master enable false)

    // assign pin based on module number
    SPI_PinMap_t SPI_ClockPin;
    if(WhichModule == SPI_SPI1){ // SCK is B14 for SPI1
      SPI_ClockPin = SPI_RPB14;
    }
    else{
      SPI_ClockPin = SPI_RPB15; // SCK is B15 for SPI2
    }

    // configure pin
    *setTRISRegisters[SPI_ClockPin] = mapPinMap2BitPosn[SPI_ClockPin]; // set pin as input (TRIS bit = 1)
    *clrANSELRegisters[SPI_ClockPin] = mapPinMap2BitPosn[SPI_ClockPin]; // set pin to digital (ANSEL bit = 0)
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetLeader

 Description
   Sets the selected SPI Module to leader mode, configures the SPI CLK 
   pin as an output, and sets the input sample phase. 
   NOTE: 1) Either this function or the SPISetup_SetFollower function should 
   be called immediately after the call to SPISetup_BasicConfig. 
   2) the PIC32 documentation refers to this mode as master mode.
****************************************************************************/
bool SPISetup_SetLeader(SPI_Module_t WhichModule, SPI_SamplePhase_t WhichPhase)
{
  bool ReturnVal = true;

  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if phase not legal
  else if((WhichPhase != SPI_SMP_MID) && (WhichPhase != SPI_SMP_END)){
    ReturnVal = false;
  }

  // else set as leader
  else{
    selectModuleRegisters(WhichModule);
    pSPICON->MSTEN = 1; // set module to leader mode (master enable true)

    // assign pin based on module number
    SPI_PinMap_t SPI_ClockPin;
    if(WhichModule == SPI_SPI1){ // SCK is B14 for SPI1
      SPI_ClockPin = SPI_RPB14;
    }
    else{
      SPI_ClockPin = SPI_RPB15; // SCK is B15 for SPI2
    }

    // configure pin
    *clrTRISRegisters[SPI_ClockPin] = mapPinMap2BitPosn[SPI_ClockPin]; // set pin as output (TRIS bit = 0)
    *clrANSELRegisters[SPI_ClockPin] = mapPinMap2BitPosn[SPI_ClockPin]; // set pin to digital (ANSEL bit = 0)

    // configure phase
    if (WhichPhase == SPI_SMP_END){
      pSPICON->SMP = 1; // set input sample phase to end
    }
    else{
      pSPICON->SMP = 0; // set input sample phase to middle
    }

  }

  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetBitTime

 Description
   Based on a 20MHz PBCLK, calculates and programs the SPIBRG register for the
   specified SPI module to achieve the requested bit time.
****************************************************************************/
bool SPISetup_SetBitTime(SPI_Module_t WhichModule, uint32_t SPI_ClkPeriodIn_ns)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if clock period invalid
  else if((SPI_ClkPeriodIn_ns < 100) || (SPI_ClkPeriodIn_ns > MAX_SPI_PERIOD)){
    ReturnVal = false;
  }

  // else configure clock
  else{
    selectModuleRegisters(WhichModule);
    *pSPIBRG = (SPI_ClkPeriodIn_ns/100)-1; // calculate BRG value from period and wrtie to register
  }

  return ReturnVal;
}
/****************************************************************************
 Function
    SPISetup_MapSSInput

 Description
   Sets the designated pin to be the SS input if the selected SPI Module
   is configured in Follower mode. 
   Legal port pins for the SS1 input are:
   SPI_RPA0, SPI_RPB3, SPI_RPB4, SPI_RPB7,SPI_RPB15.
   Legal port pins for the SS2 input are:
   SPI_RPA3, SPI_RPB0, SPI_RPB9, SPI_RPB10,SPI_RPB14.
****************************************************************************/
bool SPISetup_MapSSInput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPISetup_MapSSOutput

 Description
   Sets the designated pin to be the SS output if the selected SPI Module
   is configured in Leader mode. Clears TRIS and ANSEL to make pin an output.
   Also configures INT4/INT1 to monitor for rising edges on the SS output pin.
   Legal port pins for the SS1 output are:
   SPI_NO_PIN, SPI_RPA0, SPI_RPB3, SPI_RPB4, SPI_RPB7,SPI_RPB15.
   Legal port pins for the SS2 output are:
   SPI_NO_PIN, SPI_RPA3, SPI_RPB0, SPI_RPB9, SPI_RPB10,SPI_RPB14.
****************************************************************************/
bool SPISetup_MapSSOutput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{
  bool ReturnVal = true;
  
  // Make sure that we have a legal module specified & legal pin
  if ( (false == isSPI_ModuleLegal(WhichModule)) || 
       (false == isSS_OutputPinLegal(WhichModule, WhichPin)) )
  {
    ReturnVal = false;
  }else 
  { // Legal module  & pin so set try setting it up
    selectModuleRegisters(WhichModule);
    if (1 == pSPICON->MSTEN)  // configured in Leader mode?
    {
      if (SPI_NO_PIN == WhichPin)
      {
        pSPICON->MSSEN = 0; // disable SS
      }else //there is an SS pin so map it
      {
        pSPICON->MSSEN = 1; // enable SS
        // clear the TRIS bit to make it an output
        *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
        // clear the ANSEL bit to disable analog on the pin
        *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
            
        if (SPI_SPI1 == WhichModule)
        {
          *outputMapRegisters[WhichPin] = MAP_SS1; // Map SS to chosen pin
          // set up to use INT4 to capture the rising edge of SS
          INTCONbits.INT4EP = 1;            // set for rising edge sensitivity
          IFS0CLR = _IFS0_INT4IF_MASK;      // clear any pending flag
          INT4R = mapPinMap2INTConst[WhichPin];  // map INT4 to SS as well
        }else  
        {   // must be SPI2 so set up INT1
          *outputMapRegisters[WhichPin] = MAP_SS2; // Map SS to chosen pin
          // set up to use INT1 to capture the rising edge of SS
          INTCONbits.INT1EP = 1;            // set for rising edge sensitivity
          IFS0CLR = _IFS0_INT1IF_MASK;      // clear any pending flag
          INT1R = mapPinMap2INTConst[WhichPin];  // map INT1 to SS as well
        }
      }
    }else // not in Leader mode
    {
      ReturnVal = false; // then we can't config an SS output
    }
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_ConfigureSSpin

 Description
   Sets the designated pin as a digital output to be used as a software
   (GPIO) chip select. The pin is driven high (inactive) before it is made
   an output so the CS line does not glitch low.
   Any SPI_PinMap_t pin from SPI_RPA0 to SPI_RPB15 may be used. Avoid pins
   already in use for other functions (SCK1 = RB14, SDO, OSC = RA2/RA3,
   SOSC = RA4/RB4, and the PGEC/PGED programming pair).
   Returns false (and does nothing) for SPI_NO_PIN or an out-of-range pin.
****************************************************************************/
bool SPISetup_ConfigureSSpin(SPI_PinMap_t WhichPin)
{
  if (WhichPin >= SPI_NO_PIN)
  {
    return false;
  }
  // drive the pin high first so CS is inactive when it becomes an output
  *setLATRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
  // clear the ANSEL bit to disable analog on the pin
  *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
  // clear the TRIS bit to make it an output
  *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin];
  return true;
}

/****************************************************************************
 Function
    SPISetup_AssignDeviceCSPin

 Description
   Assigns a software chip-select pin to a device and configures that pin
   as a digital output, idling high. Call once per device that has a CS pin,
   during setup, before the first send to that device.
   SPI_DEVICE_NONE cannot be assigned: it never drives a CS pin.
   Returns false if the device or pin is not legal.
****************************************************************************/
bool SPISetup_AssignDeviceCSPin(SPI_Device_t WhichDevice, SPI_PinMap_t WhichPin)
{
  if ((WhichDevice == SPI_DEVICE_NONE) || (WhichDevice >= SPI_NUM_DEVICES))
  {
    return false;
  }
  if (false == SPISetup_ConfigureSSpin(WhichPin))
  {
    return false;
  }
  DeviceCSPin[WhichDevice] = WhichPin;
  return true;
}

/****************************************************************************
 Function
    SPISetup_MapSDInput

 Description
   Sets the designated pin to be the SD input.
   Legal port pins for the SDI1 input are:
   SPI_NO_PIN, SPI_RPA1, SPI_RPB1, SPI_RPB5, SPI_RPB8,SPI_RPB11.   
   Legal port pins for the SDI2 input are:
   SPI_NO_PIN, SPI_RPA2, SPI_RPA4, SPI_RPB2, SPI_RPB6,SPI_RPB13.   
****************************************************************************/
bool SPISetup_MapSDInput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{
  // not needed for ME218a Labs
}

/****************************************************************************
 Function
    SPISetup_MapSDOutput

 Description
   Sets the designated pin to be the SD output. 
****************************************************************************/
bool SPISetup_MapSDOutput(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if SDO pin not legat
  else if (!isSDOPinLegal(WhichPin)){
    ReturnVal = false;
  }

  // else configure pin for SDO
  else{
    selectModuleRegisters(WhichModule);

    // if SDO not used
    if(WhichPin == SPI_NO_PIN){
      pSPICON->DISSDO = 1; //  dissable SDO (set disable bit)
    }

    // else enable SDO and configure pin
    else{
      *clrTRISRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin]; // set pin as output (clr TRIS)
      *clrANSELRegisters[WhichPin] = mapPinMap2BitPosn[WhichPin]; // set pin to digital (clr ANSEL)

      // choose RPnR value based on WhichModule
      uint32_t RPnR_val;
      if (WhichModule == SPI_SPI1){
        RPnR_val = MAP_SDO1;
      }
      else{
        RPnR_val = MAP_SDO2;
      }

      // write RPnR_val to RPnR register
      *outputMapRegisters[WhichPin] = RPnR_val;
      pSPICON->DISSDO = 0; // enable SDO (clr disable bit)
    }
  }

  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_SetClockIdleState

 Description
   Sets the idle state of the SPI clock. 
****************************************************************************/
bool SPISetup_SetClockIdleState(SPI_Module_t WhichModule, 
                                SPI_Clock_t WhichState)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if state not legal
  else if ((WhichState != SPI_CLK_HI) && (WhichState != SPI_CLK_LO)){
    ReturnVal = false;
  }

  // else set clock idle state
  else{
    selectModuleRegisters(WhichModule);

    // ensure module is disabled
    if (pSPICON->ON != 0){
      ReturnVal = false;
    }

    // else set CKP bit
    else{
      pSPICON->CKP = WhichState;
    }
  }

  return ReturnVal;
  
}
/****************************************************************************
 Function
    SPISetup_SetActiveEdge

 Description
   Sets the active edge of the SPI clock. 
****************************************************************************/
bool SPISetup_SetActiveEdge(SPI_Module_t WhichModule, 
                            SPI_ActiveEdge_t WhichEdge)
{
  bool ReturnVal = true;

  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if clock edge not legal
  else if ((WhichEdge != SPI_FIRST_EDGE) && (WhichEdge != SPI_SECOND_EDGE)){
    ReturnVal = false;
  }

  // else set edge
  else{
    selectModuleRegisters(WhichModule);

    // ensure module is disabled
    if (pSPICON->ON != 0){
      ReturnVal = false;
    }

    // set active clock edge (CKE bit)
    else{
      pSPICON->CKE = WhichEdge;
    }
  }

  return ReturnVal;
  
}

/****************************************************************************
 Function
    SPISetup_SetXferWidth

 Description
   Sets the width of the transfers that the SPI module will perform. 
****************************************************************************/
bool SPISetup_SetXferWidth(SPI_Module_t WhichModule, 
                            SPI_XferWidth_t DataWidth)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // return false if DataWidth not legal
  else if ((DataWidth != SPI_8BIT) && (DataWidth != SPI_16BIT) && (DataWidth != SPI_32BIT)){
    ReturnVal = false;
  }

  // else set DataWidth
  else{
    selectModuleRegisters(WhichModule);

    if(DataWidth == SPI_32BIT){ // configure for 32-bit transfer
      pSPICON->MODE32 = 1;
    }

    else if(DataWidth == SPI_16BIT){ // configure for 16-bit transfer
      pSPICON->MODE32 = 0;
      pSPICON->MODE16 = 1;
    }

    else{ // configure for 8-bit transfer
      pSPICON->MODE32 = 0;
      pSPICON->MODE16 = 0;
    }
  }

  return ReturnVal;  
}

/****************************************************************************
 Function
    SPISetEnhancedBuffer

 Description
   Enables/disables the enhanced buffer on a module based on the second param 
****************************************************************************/
bool SPISetEnhancedBuffer(SPI_Module_t WhichModule, bool IsEnhanced)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  else{
    selectModuleRegisters(WhichModule);

    // ensure module is disabled
    if (pSPICON->ON != 0){
      ReturnVal = false;
    }

    // enable/disable enhanced buffer according to input
    else{
      if(IsEnhanced==true){
        pSPICON->ENHBUF = 1;
      }
      else{
        pSPICON->ENHBUF = 0;
      }
    }
  }

  return ReturnVal;
}

/****************************************************************************
 Function
    SPISetup_DisableSPI

 Description
   Disables the selected SPI Module
****************************************************************************/
bool SPISetup_DisableSPI(SPI_Module_t WhichModule)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // disable SPI Module
  else{
    selectModuleRegisters(WhichModule);
    pSPICON->ON = 0;
  }

  return ReturnVal;
  
}
/****************************************************************************
 Function
    SPISetup_EnableSPI

 Description
   Enables the selected SPI Module
****************************************************************************/
bool SPISetup_EnableSPI(SPI_Module_t WhichModule)
{
  bool ReturnVal = true;
  
  // return false if module not legal
  if (!isSPI_ModuleLegal(WhichModule)){
    ReturnVal = false;
  }

  // enable SPI Module
  else{
    selectModuleRegisters(WhichModule);
    pSPICON->ON = 1;
  }

  return ReturnVal;
  
}
/****************************************************************************
 Software chip-select helpers for SPI1 sends.
   assertCS:  pulls the device's CS pin low (no-op for SPI_NO_PIN).
              Repeating it within a multi-word frame is harmless.
   finishSPI1Transfer: waits until the TX FIFO is empty and the last word
              has fully shifted out, then releases the device's CS pin
              (no-op for SPI_NO_PIN).
 Device is not range-checked, to keep the send path fast.
****************************************************************************/
static inline void assertCS(SPI_Device_t WhichDevice)
{
  SPI_PinMap_t Pin = DeviceCSPin[WhichDevice];
  if (Pin != SPI_NO_PIN)
  {
    *clrLATRegisters[Pin] = mapPinMap2BitPosn[Pin];
  }
}

static inline void finishSPI1Transfer(SPI_Device_t WhichDevice)
{
  SPI_PinMap_t Pin = DeviceCSPin[WhichDevice];
  while (!SPI1STATbits.SPITBE) {}   // wait for TX FIFO to drain
  while (SPI1STATbits.SPIBUSY) {}   // wait for last word to finish shifting
  if (Pin != SPI_NO_PIN)
  {
    *setLATRegisters[Pin] = mapPinMap2BitPosn[Pin];  // release CS
  }
}

/****************************************************************************
 Function
    SPIOperate_SPI1_Send8

 Description
   Asserts the device's chip select (if it has one) and writes the 8-bit data
   to the SPI1 Module data register. CS stays low until a ...Wait send
   finishes the frame.
   Note: the number of bits shifted is set by the module's transfer width,
   not by which Send function is called.
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send8(SPI_Device_t WhichDevice, uint8_t TheData)
{
  assertCS(WhichDevice);
  SPI1BUF = TheData;
}

/****************************************************************************
 Function
    SPIOperate_SPI1_Send16

 Description
   Asserts the device's chip select (if it has one) and writes the 16-bit data
   to the SPI1 Module data register. CS stays low until a ...Wait send
   finishes the frame.
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send16(SPI_Device_t WhichDevice, uint16_t TheData)
{
  assertCS(WhichDevice);
  SPI1BUF = TheData;
}
/****************************************************************************
 Function
    SPIOperate_SPI1_Send32

 Description
   Asserts the device's chip select (if it has one) and writes the 32-bit data
   to the SPI1 Module data register. CS stays low until a ...Wait send
   finishes the frame.
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send32(SPI_Device_t WhichDevice, uint32_t TheData)
{
  assertCS(WhichDevice);
  SPI1BUF = TheData;
}

/****************************************************************************
 Function
    SPIOperate_SPI1_Send8Wait

 Description
   Sends the 8-bit data to the device, waits for the transfer to complete
   (SPI1 status register), then releases the device's chip select.
   Works for SPI_DEVICE_NONE (no CS): returns once the last bit is out.
   NOTE: this is blocking code and should only be used when the bit-time on
   the SPI is sufficiently fast so as need to wait less than 200
   micro-seconds to complete.
   Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send8Wait(SPI_Device_t WhichDevice, uint8_t TheData)
{
  SPIOperate_SPI1_Send8(WhichDevice, TheData);
  finishSPI1Transfer(WhichDevice);
}

/****************************************************************************
  Function
    SPIOperate_SPI1_Send16Wait

  Description
    Sends the 16-bit data to the device, waits for the transfer to complete
    (SPI1 status register), then releases the device's chip select.
    Works for SPI_DEVICE_NONE (no CS): returns once the last bit is out.
    NOTE: this is blocking code and should only be used when the bit-time on
    the SPI is sufficiently fast so as need to wait less than 200
    micro-seconds to complete.
    Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send16Wait(SPI_Device_t WhichDevice, uint16_t TheData)
{
  SPIOperate_SPI1_Send16(WhichDevice, TheData);
  finishSPI1Transfer(WhichDevice);
}
/****************************************************************************
 Function
    SPIOperate_SPI1_Send32Wait

 Description
   Sends the 32-bit data to the device, waits for the transfer to complete
   (SPI1 status register), then releases the device's chip select.
   Works for SPI_DEVICE_NONE (no CS): returns once the last bit is out.
   NOTE: this is blocking code and should only be used when the bit-time on
   the SPI is sufficiently fast so as need to wait less than 200
   micro-seconds to complete.
  Does not check if there is room in the buffer.
  Note: separate functions provided for SPI1 & SPI2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
void SPIOperate_SPI1_Send32Wait(SPI_Device_t WhichDevice, uint32_t TheData)
{
  SPIOperate_SPI1_Send32(WhichDevice, TheData);
  finishSPI1Transfer(WhichDevice);
}
/****************************************************************************
 Function
    SPIOperate_ReadData

 Description
   Reads the data register for the selected SPI Module. Note: If the selected
   module is in 8-bit or 16-bit mode, then you should cast the result of this
   function to a uint8_t or uint16_t before assignment to a result variable.   
****************************************************************************/
uint32_t SPIOperate_ReadData(SPI_Module_t WhichModule)
{
  // not needed for ME218a Labs
}
/****************************************************************************
 Function
    SPIOperate_HasSS1_Risen
 Description
   Tests if the SS1 line has risen since the last time this
   function was called.
   Note: This is an event checking function, not a state test. If the SS line 
   is found to have risen, then the hardware will be reset until the next time
   that data is written to the SPI module. After a call to this function 
   returns true, subsequent calls will return false until new data is written
   and another rising edge on the SS line is detected.
  Note: separate functions provided for SS1 & SS2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
bool SPIOperate_HasSS1_Risen(void)
{
  bool ReturnVal = true;
  if(IFS0bits.INT4IF == true){  // INT4IF is asserted at end of a transmission
    IFS0CLR = _IFS0_INT4IF_MASK;   // clear INT4IF with special syntax
  } else {
    ReturnVal = false;
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    SPIOperate_HasSS2_Risen
 Description
   Tests if the SS2 line has gone low then back high since the last time this
   function was called.
   Note: This is an event checking function, not a state test. If the SS line 
   is found to have risen, then the hardware will be reset until the next time
   that data is written to the SPI module. After a call to this function 
   returns true, subsequent calls will return false until new data is written
   and another rising edge on the SS line is detected.
  Note: separate functions provided for SS1 & SS2 in order to speed operation
  and allow the SPI to be run at higher bit rates
****************************************************************************/
bool SPIOperate_HasSS2_Risen(void)
{
  // not needed for ME218a
}


//*********************************
// private functions
//*********************************
/****************************************************************************
 Function
    selectModuleRegisters

 Description
   based in the requested module, initializes the pointers to the various
   SPI module registers.
****************************************************************************/
static void selectModuleRegisters(SPI_Module_t WhichModule)
{
  if (SPI_SPI1 == WhichModule)
  {
    pSPICON = (__SPI1CONbits_t *)&SPI1CON;
    pSPICON2 = (__SPI1CON2bits_t *)&SPI1CON2;
    pSPIBRG = &SPI1BRG;
    pSPIBUF = &SPI1BUF;
  }else if (SPI_SPI2 == WhichModule)
  {
    pSPICON = (__SPI1CONbits_t *)&SPI2CON;
    pSPICON2 = (__SPI1CON2bits_t *)&SPI2CON2;
    pSPIBRG = &SPI2BRG;
    pSPIBUF = &SPI2BUF;
  }
}

/****************************************************************************
 Function
    isSPI_ModuleLegal

 Description
   Compares the requested module to the legal modules.
   
****************************************************************************/
static bool isSPI_ModuleLegal( SPI_Module_t WhichModule)
{
  bool ReturnVal = false;

  // check for legal module
  if((WhichModule == SPI_SPI1) || (WhichModule == SPI_SPI2)){
    ReturnVal = true;
  }

  return ReturnVal;
}

/****************************************************************************
 Function
    isSS_OutputPinLegal

 Description
   Loops through the LegalSSOutPins array comparing the requested pin to each
   of the entries in the array. If a match is found, sets RetrnVal to true and 
   breaks out of the loop.
****************************************************************************/
static bool isSS_OutputPinLegal(SPI_Module_t WhichModule, SPI_PinMap_t WhichPin)
{
  bool ReturnVal = false;
  uint8_t index;

  // check for legal module
  if (!isSPI_ModuleLegal(WhichModule)){
   return false;
  }

  // accept SPI_NO_PIN
  if(WhichPin == SPI_NO_PIN){
    return true;
  }
  
  for( index = 0; 
       index <= ((sizeof(LegalSSOutPins[0])/sizeof(LegalSSOutPins[0][0]))-1);
       index++)
  {
    if (LegalSSOutPins[WhichModule][index] == WhichPin)
    {
      ReturnVal = true;
      break;
    }
  }
  return ReturnVal;
}

/****************************************************************************
 Function
    isSDOPinLegal

 Description
   Loops through the LegalSDOxPins array comparing the requested pin to each
   of the entries in the array. If a match is found, sets RetrnVal to true and 
   breaks out of the loop.
****************************************************************************/
static bool isSDOPinLegal( SPI_PinMap_t WhichPin)
{
  bool ReturnVal = false;
  uint8_t index;

  // iterate through the entries in LegalSDOxPins
for( index = 0; 
       index < (sizeof(LegalSDOxPins)/sizeof(LegalSDOxPins[0]));
       index++){

        if(WhichPin == LegalSDOxPins[index]){
          ReturnVal = true;
          break;
        }

       }

  return ReturnVal;
}
