  #include "modbusSetup.h"
  
  void modbusSetup(){
    PORT_RS485.begin(MODBUS_BAUD, MODBUS_CONFIG); //RS485 

    RS485.begin(); //RS485 starten

    clientWP.begin(); //Modbus Client für Wärmepumpe starten
    clientZH.begin(); //Modbus Client für Zusatzheizung starten

    clientWP.setServerAddress(ADRESSE_WP); //Adresse des Zählers Wärmepumpe setzen
    clientZH.setServerAddress(ADRESSE_ZH); //Adresse des Zählers Zusatzheizung setzen 

    clientWP.receiveTimeout = RX_TIMEOUT_MS; //Timeout für den Empfang der Antwort setzen 
    clientZH.receiveTimeout = RX_TIMEOUT_MS; //Timeout für den Empfang der Antwort setzen

  CSE_ModbusRTU_Debug::disableDebugMessages(); //Debug Nachrichten deaktivieren
  }