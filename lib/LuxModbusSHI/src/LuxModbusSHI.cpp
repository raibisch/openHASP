#include "LuxModbusSHI.h"

//----------------------------------------------------public Functions----------------------------------------------------

bool LuxModbusSHI::init(const char* sIP)
{
  _ipInitok = _ipLux.fromString(sIP);
  setTimeout(1000);
  debug_printf("[SHI] LuxModbusSHI-IP: %s\r\n",sIP);
  return _ipInitok;
}

#ifdef DEBUG_PRINT
int16_t LuxModbusSHI::readRegister(SHI_MODBUS_REGISTER reg)
{
 int16_t ival =holdingRegisterRead(reg);
 debug_printf("[SHI] REG:%d, value:%d\r\n", reg, ival);  
 return ival;
}

int16_t LuxModbusSHI::readInput(SHI_MODBUS_INPUT reg)
{ 
 int16_t ival =inputRegisterRead(reg);
 debug_printf("[SHI] INP:%d, value:%d\r\n",reg, ival);  
 return ival;
}
#endif

/// @brief  read 
void LuxModbusSHI::readSHIValues()
{  // Input-Register (read)
   _temp_outdoor = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_OUTDOOR);
   _temp_ww      = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_WW);
   _temp_ww_soll = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_WW_SOLL);
   _power_out    = inputRegisterRead(SHI_MODBUS_INPUT::SHI_PWR_HEAT_OUT);
   _power_in     = inputRegisterRead(SHI_MODBUS_INPUT::SHI_PWR_ELECT_IN);
   _workingmode  = inputRegisterRead(SHI_MODBUS_INPUT::SHI_WORKINGMODE);
   _rl_ist       = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_RL);
   _rl_soll      = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_RL_SOLL);
   _vl_ist       = inputRegisterRead(SHI_MODBUS_INPUT::SHI_TEMP_VL);
   
   _sumenergy_out  = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_SUM_OUT) << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_SUM_OUT +1);
   _sumenergy_in   = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_SUM_IN)  << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_SUM_IN  +1);

   _heizenergy_out  = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_HEI_OUT) << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_HEI_OUT +1);
   _heizenergy_in   = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_HEI_IN)  << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_HEI_IN  +1);

   _wwenergy_out  = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_WW_OUT) << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_WW_OUT +1);
   _wwenergy_in   = inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_WW_IN)  << 16 | inputRegisterRead(SHI_MODBUS_INPUT::SHI_ENERGY_WW_IN  +1);


    // Holding-Register (read/write)
   _heat_mode   = holdingRegisterRead(SHI_MODBUS_REGISTER::SHI_HEAT_MODE);
   _heat_offset = holdingRegisterRead(SHI_MODBUS_REGISTER::SHI_HEAT_OFFSET);

   _pc_mode     = holdingRegisterRead(SHI_MODBUS_REGISTER::SHI_PC_MODE);
   _pc_setpoint = holdingRegisterRead(SHI_MODBUS_REGISTER::SHI_PC_SETPOINT);

   _ww_extra    = holdingRegisterRead(SHI_MODBUS_REGISTER::SHI_WW_EXTRA);
 
  // ... Add more functions or define in derivied class
  //debug_println("Warning: no LuxModbusSHI.getvalues()  defined, derivate class");
}

/// @brief  integrate in main loop() with a timer (don't call more than one sec. per loop)
/// @return connected() status
bool LuxModbusSHI::poll()
{
  if (!connected() ) 
  {
    if (!_ipInitok)
    {
      debug_println("[SHI] LuxModbusSHI: call init() before loop()");
      return false;
    }
    // client not connected: start the Modbus TCP client
    debug_println("[SHI] try to connect to Modbus TCP server");

    if (!this->begin(_ipLux))
    {
      debug_println("[SHI] Modbus TCP Client failed to connect!");
      delay(2000);
    
    } else {
      debug_println("[SHI] Modbus TCP Client connected");
    }
  }
  else
  {
    // client connected: write and read values
    if (_bSet_heat_mode)
    {
      writeHeatOffset(_heat_offset);
      _bSet_heat_mode = false;
    }
    if (_bSet_pc_mode)
    {
      writePCSetpoint(SHI_PCMODE::PC_HARD, _pc_setpoint);
      _bSet_pc_mode = false;
    }
    if (_bSet_wwextra)
    {
       int iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_WW_EXTRA,1);
       //debug_printf("[SHI] WriteWWExtra: 1\r\n");
       _bSet_wwextra = false;
    }
    readSHIValues();

  }
  return connected();
}

bool LuxModbusSHI::writeHeatOffset(int16_t tempx10)
{
  if (!_bSet_heat_mode)
  {
    return false;
  }
  _bSet_heat_mode = false;
  int iret = 0;
  iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_HEAT_OFFSET, tempx10);
  iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_HEAT_MODE, 2); //z.Z. fest implementiert
 
  //debug_printf("WriteHeatOffset: mode:%d val:%d\r\n", _heat_mode, tempx10);
  return bool(iret);
}

bool LuxModbusSHI::writePCSetpoint(uint16_t imode,  int16_t iVal)
{
  _bSet_pc_mode = false;
  if (iVal < 8)
  {
    iVal = 10;
  };
  
  if (iVal >= 20)
  { imode = 0;}
  else
  {imode = 2;}

  int iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_PC_SETPOINT, iVal);
  iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_PC_MODE,     imode);
  
  //debug_printf("WritePCSetpoint: val:%d\r\n", iVal);
  return bool(iret);
}

bool LuxModbusSHI::writeWWSetpoint(uint16_t tempx10)
{
  if (!_bSet_ww_mode)
  {
    return false;
  }
  _bSet_heat_mode = false;
  int iret = 0;
  iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_WW_SETPOINT, tempx10);
  iret = holdingRegisterWrite(SHI_MODBUS_REGISTER::SHI_WW_MODE, 1); //z.Z. fest implementiert
 
  return bool(iret);
}







