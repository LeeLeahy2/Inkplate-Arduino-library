/**********************************************************************
  Parameters.h

  Declare the parameters and set default values
**********************************************************************/

#ifndef __PARAMETERS_H__
#define __PARAMETERS_H__

//****************************************
// NVM
//****************************************

const char * parameterFilePath;

//****************************************
// OTA
//****************************************

bool otaDebug;
bool otaDebugVerbose;
uint8_t firmwareVersionMajor;
uint8_t firmwareVersionMinor;

//****************************************
// Web_Frame
//****************************************

volatile const char * csvFileUrl;
volatile const char * firmwareUrl;

//****************************************
// WiFi Access Points
//****************************************

#define WIFI_SSID_ENTRIES       8
#define WIFI_PASSWORD_ENTRIES   WIFI_SSID_ENTRIES

// Public access point SSID and password
const char * ssid[WIFI_SSID_ENTRIES];
const char * password[WIFI_PASSWORD_ENTRIES];
uint32_t scanMsecPerChannel;

//****************************************
// NVM Parameters
//****************************************

const R4A_ESP32_NVM_PARAMETER nvmParameters[] =
{
    // NVM parameters
// Required    Type                  Minimum     Maximum        Address                     Name            Default Value
    {true,  R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &parameterFilePath,         "ParamFile",    R4A_ESP32_NVM_STRING("/Parameters.txt")},

    // OTA parameters
// Required    Type                  Minimum     Maximum        Address                     Name            Default Value
    {true, R4A_ESP32_NVM_PT_P_CHAR,  0,          0,             &firmwareUrl,               "firmwareUrl",  0},
    {true, R4A_ESP32_NVM_PT_UINT8,   0,          255,           &firmwareVersionMajor,      "MajorVer",     0},
    {true, R4A_ESP32_NVM_PT_UINT8,   0,          255,           &firmwareVersionMinor,      "MinorVer",     0},
    {true,  R4A_ESP32_NVM_PT_BOOL,   0,          1,             &otaDebug,                  "otaDebug",     0},
    {true,  R4A_ESP32_NVM_PT_BOOL,   0,          1,             &otaDebugVerbose,           "otaVerbose",   0},

    // Web_Frame parameters
// Required    Type                  Minimum     Maximum        Address                     Name            Default Value
    {true, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,              &csvFileUrl,                "csvFileUrl",   0},

    // WiFi: Public Access Points (APs)
// Required    Type                  Minimum     Maximum        Address                     Name            Default Value
    {false, R4A_ESP32_NVM_PT_UINT32, 10,         10000,         &scanMsecPerChannel,        "ScanMsec",     500},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[0],                   "WifiSsid1",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[0],               "WifiPass1",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[1],                   "WifiSsid2",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[1],               "WifiPass2",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[2],                   "WifiSsid3",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[2],               "WifiPass3",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[3],                   "WifiSsid4",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[3],               "WifiPass4",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[4],                   "WifiSsid5",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[4],               "WifiPass5",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[5],                   "WifiSsid6",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[5],               "WifiPass6",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[6],                   "WifiSsid7",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[6],               "WifiPass7",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &ssid[7],                   "WifiSsid8",    0},
    {false, R4A_ESP32_NVM_PT_P_CHAR, 0,          0,             &password[7],               "WifiPass8",    0},
};
const int nvmParameterCount = sizeof(nvmParameters) / sizeof(nvmParameters[0]);

#endif  // __PARAMETERS_H__
