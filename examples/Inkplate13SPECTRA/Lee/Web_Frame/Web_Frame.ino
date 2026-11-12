/**
 **************************************************
 * @file        Web_Frame.ino
 * @brief       Displays images from an SD card or the network.
 *
 * @details     Started from Inkplate13SPECTRA_Image_Frame_From_Web.ino.
 *              Loads a .CSV file listing the local file names and their
 *              URL to access on the network.  Loads the image from the
 *              SD card if possible and from the network if not.
 *
 *              Architecture
 *              Core 1:
 *                  Waits for configuration complete
 *                  Opens image file from SD card or network
 *                  Runs display update code
 *                  Waits for menus to exit
 *                  Waits for browsers to exit
 *                  Enters deep sleep
 *              Core 0:
 *                  if no SSID/Password pairs
 *                      Start AP webserver
 *                      Set SSID/Password info
 *                      Validate SSID/Password pair
 *                      Set CSV file link
 *                      Set firmware file link
 *                      Wait for reset
 *                  Runs serial menu system
 *                  Connects to network
 *                  if connect successful
 *                      On regular basis, updates SD card with image and text files
 *                  Signals configuration complete
 *                  if (network running)
 *                      Start telnet server
 *                      Start web server
 *                      Sends text out describing current image via MQTT
 *                      Runs telnet menu system
 *                      Runs web server
 *
 * Requirements:
 * - Board:      Soldered Inkplate 13SPECTRA
 * - Hardware:   Inkplate 13SPECTRA, USB cable
 * - Extra:      WiFi Internet connection
 *
 * How to use:
 * 1) In Boards Manager -> Inkplate Boards, select "Soldered Inkplate 13SPECTRA"
 *    from Tools -> Board.
 * 2) Enter your WiFi credentials in the sketch.
 * 3) Upload the sketch to Inkplate 13SPECTRA.
 * 4) A random picture is downloaded and shown on the display, refreshed
 *    periodically.
 *
 * @note        Quick start guide:
 *              https://docs.soldered.com/inkplate/13spectra/quick-start-guide/
 * @note        Want to learn more about Inkplate? Visit
 *              https://docs.soldered.com/inkplate/
 * @note        Looking to get support? Write on our community forum:
 *              https://community.soldered.com/
 *
 * @author      Lee Leahy
 * @date        2026-10-16
 **************************************************/

// Next 3 lines are a precaution, you can ignore those, and the example would also work without them
#ifndef ARDUINO_INKPLATE13SPECTRA
#error "Wrong board selection for this example, please select Soldered Inkplate 6COLOR in the boards menu."
#endif

#include <arpa/inet.h>
#include <LittleFS.h>           // Built-in, load and store files in flash
#include <HTTPClient.h>
#include <netdb.h>
#include <Network.h>
#include <NetworkClientSecure.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <Update.h>             //Built-in
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiMulti.h>

#include "Atomic.h"
#include "Inkplate.h"
#include "Menu.h"
#include "NVM.h"
#include "Parameters.h"
#include "Root_CA.h"

#define r4aDumpBuffer(offset, buffer, length, display)  dumpBuffer(offset, buffer, length, display)

#define r4aReportFatalError         reportFatalError
#define r4aStricmp                  strcasecmp
#define r4aStrincmp                 strncasecmp

#define r4aMalloc(bytes, description)   malloc(bytes)
#define r4aFree(addr, description)      free(addr)

//----------------------------------------
// Type declarations
//----------------------------------------

// Comma separated list information
typedef struct _CSV_ENTRY
{
    const char * _filePath;
    const char * _url;
} CSV_ENTRY;

// Context passed to processCsvLines routine
typedef struct _CSV_CONTEXT
{
    const CSV_ENTRY * _csvTable;
    uint32_t _lineCount;
} CSV_CONTEXT;

// Callback routine to process lines of the CSV file
typedef bool (* NETWORK_PROCESS_CSV_LINES)(const CSV_ENTRY * csvTable,
                                           uint32_t lineCount);

// File information
typedef struct _FILE_INFO
{
    struct _FILE_INFO * _next;
    const char * _filePath;
    size_t _fileBytes;
    bool _isDirectory;
} FILE_INFO;

// Callback routine to process files from directory listing
typedef bool (* SD_CARD_PROCESS_FILES)(const FILE_INFO ** fileTable,
                                       uint32_t fileCount,
                                       void * context);

// Callback routine to write the CSV file
typedef bool (*SD_CARD_WRITE_CSV_FILE)(const char * csvData,
                                       size_t fileBytes);

enum TYPE_OF_PARAMETER
{
    // Standard types
    TYPE_BOOL = 0,  //  0
    TYPE_INT,       //  1
    TYPE_INT8,      //  2
    TYPE_INT16,     //  3
    TYPE_INT32,     //  4
    TYPE_INT64,     //  5
    TYPE_UINT8,     //  6
    TYPE_UINT16,    //  7
    TYPE_UINT32,    //  8
    TYPE_UINT64,    //  9
    TYPE_STRING,    // 10

    // Special types
    TYPE_TENTHS,    // 11
};

typedef struct _CSV_PARAMETER_ENTRY
{
    const char * _parameterName;
    TYPE_OF_PARAMETER _parameterType;
    const char * _parameterValue;
    void * _parameterVariable;
} CSV_PARAMETER_ENTRY;

class SdFatStream : public Stream
{
  private:
    SdFile * _file;

  public:
    SdFatStream(SdFile * file)
    {
        _file = file;
    }

    int available()
    {
        return _file->available();
    }

    int read(uint8_t *buf, size_t size)
    {
        return _file->read((void *)buf, size);
    }

    int read()
    {
        uint8_t byte;
        ssize_t bytesRead;

        bytesRead = _file->read((void *)&byte, sizeof(byte));
        return (bytesRead = 1) ? byte : bytesRead;
    }

    virtual int peek() override { return _file->peek(); }
    virtual void flush() override {}
    virtual size_t write(uint8_t val) override { return 0; }
};

//----------------------------------------
// Globals
//----------------------------------------

char batteryVoltageString[64];
Print * debugPrint;
Inkplate display;
volatile bool endOfParameters;  // Indicates all parameter read from CSV file

volatile RTC_DATA_ATTR uint32_t imageNumber;        // Image number to display
RTC_DATA_ATTR float batteryVoltage;                 // Battery voltage

volatile RTC_DATA_ATTR uint16_t displayMinutes;     // Image display time in minutes
volatile RTC_DATA_ATTR uint16_t imagesBeforeCsvUpdate;  // Time between CSV file updates
                                                        // ~= displayMinutes * imagesBeforeCsvUpdate
volatile RTC_DATA_ATTR bool debuggingEnabled;       // Enable or disable debugging output
volatile RTC_DATA_ATTR bool displayFiles;           // Display files when true
volatile RTC_DATA_ATTR bool overlayBatteryVoltage;  // Display battery voltage overlay
volatile RTC_DATA_ATTR bool displayCsvFile;
volatile RTC_DATA_ATTR bool displayParameters;
volatile RTC_DATA_ATTR bool displayRawUrls;
volatile RTC_DATA_ATTR bool displaySdCardFiles;
volatile RTC_DATA_ATTR bool displaySortedUrls;
volatile RTC_DATA_ATTR bool displayUnsortedUrls;

volatile RTC_DATA_ATTR bool firmwareUpdateSkip; // Skip firmware updates when true

//----------------------------------------
// Constants
//----------------------------------------

#define CHARGE_VOLTAGE                  3.6

#define MICROSECONDS_IN_A_MILLISECOND   1000ull
#define MILLISECONDS_IN_A_SECOND        1000ull
#define SECONDS_IN_A_MINUTE             60ull

#define MICROSECONDS_IN_A_SECOND    (MICROSECONDS_IN_A_MILLISECOND * MILLISECONDS_IN_A_SECOND)
#define MICROSECONDS_IN_A_MINUTE    (MICROSECONDS_IN_A_SECOND * SECONDS_IN_A_MINUTE)

#define NETWORK_TIMEOUT             ((uint32_t)(15 * MICROSECONDS_IN_A_MINUTE))
#define DATA_TIMEOUT                (15 * MILLISECONDS_IN_A_SECOND)

#define DISPLAY_WIDTH       1600
#define DISPLAY_HEIGHT      1200

#define COMMENT_CHARACTER           '#'

#define CSV_FILE                    "Pictures.csv"
#define TEMPORARY_CSV_FILE          "Temp.csv"

const CSV_PARAMETER_ENTRY csvParameterTable[] =
{
    //      Name                       Type        Value              Variable
    {"batteryVoltageInTenths",      TYPE_TENTHS,    "36",   (void *)&batteryVoltage},
    {"debugEnable",                 TYPE_BOOL,      "0",    (void *)&debuggingEnabled},
    {"overlayBatteryVoltage",       TYPE_BOOL,      "0",    (void *)&overlayBatteryVoltage},
    {"displayCsvFile",              TYPE_BOOL,      "0",    (void *)&displayCsvFile},
    {"displayCsvAndSdCardFiles",    TYPE_BOOL,      "0",    (void *)&displayFiles},
    {"displayMinutes",              TYPE_UINT16,    "15",   (void *)&displayMinutes},
    {"displayParameters",           TYPE_BOOL,      "0",    (void *)&displayParameters},
    {"displayRawUrls",              TYPE_BOOL,      "0",    (void *)&displayRawUrls},
    {"displaySdCardFiles",          TYPE_BOOL,      "0",    (void *)&displaySdCardFiles},
    {"displaySortedUrls",           TYPE_BOOL,      "0",    (void *)&displaySortedUrls},
    {"displayUnsortedUrls",         TYPE_BOOL,      "0",    (void *)&displayUnsortedUrls},
    {"endOfParameters",             TYPE_BOOL,      "0",    (void *)&endOfParameters},
    {"imagesBeforeCsvUpdate",       TYPE_UINT16,    "4",    (void *)&imagesBeforeCsvUpdate},
};
const int csvParameterTableEntries = sizeof(csvParameterTable) / sizeof(csvParameterTable[0]);

// Adding a new parameter:
//
// 1)   Declare the variable for the parameter
// 2)   Is this a new variable type?  If yes:
//      a)  Define a new TYPE_* value
//      b)  Add the new type to the switch statement in parameterSetValue
// 3)   Use the parameter variable
// 4)   Add the parameter to Pictures.csv
// 5)   Update Pictures.csv on the website

typedef struct _URL_TO_CA_ENTRY
{
    const char * _server;
    const char * _rootCaCert;
} URL_TO_CA_ENTRY;

static const URL_TO_CA_ENTRY urlToRootCaCert[] =
{
    {"leahyjr.com",                 isrgrootx1Cert},    // Let's Encrypt
};
static const int urlToRootCaCertEntries = sizeof(urlToRootCaCert) / sizeof(urlToRootCaCert[0]);

//----------------------------------------
// Serial menu support
//----------------------------------------

R4A_MENU serialMenu;
volatile bool serialMenuRunning;

//----------------------------------------
// Starting point for the application
//----------------------------------------
void setup()
{
    BaseType_t status;
    bool success;

    Serial.begin(115200);

    // Display a sign-on message
    Serial.println("Web_Frame");

    // Get the parameters
    r4aEsp32NvmGetParameters(&parameterFilePath);

    // Display the firmware version
    Serial.printf("v%d.%02d\r\n", firmwareVersionMajor, firmwareVersionMinor);

    // Initialize the display
    display.begin();
    display.clearDisplay();
    display.setTextColor(INKPLATE_BLACK);

    // Get the battery voltage
    getBatteryVoltage();

    // Set the default values of the parameters
    if (displayMinutes == 0)
        for (int parameter = 0; parameter < csvParameterTableEntries; parameter++)
            parameterSetValue(parameter, csvParameterTable[parameter]._parameterValue);

    // Select the debug serial output
    debugPrint = debuggingEnabled ? &Serial : nullptr;

    // Start the core 0 task
    status = xTaskCreatePinnedToCore(
                  setupCore0,   // Function to implement the task
                  "Core 0",     // Name of the task
                  10000,        // Stack size in words
                  NULL,         // Task input parameter
                  0,            // Priority of the task
                  nullptr,      // Task handle.
                  0);           // Core where the task should run
    if (status != pdPASS)
        reportFatalError("Failed to create the core 0 task!");

    // Display an image from the SD card or the network
    success = sdCardDisplayImage(NETWORK_TIMEOUT);
    if (success == false)
        success = networkDisplayImage(NETWORK_TIMEOUT);

    // Display the image
    if (success == false)
    {
        Serial.println("ERROR: Failed to load the image");
        display.clearDisplay();
    }

    // Display the battery voltage at the bottom of the screen
    displayBatteryVoltageOverlay();

    // Display the image
    uint32_t startMsec = millis();
    display.display();

    // Display the time required to update the e-paper display
    uint32_t milliseconds = millis() - startMsec;
    uint32_t seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds to copy the frame buffer to e-paper\r\n",
                  seconds, milliseconds);

    // Sort the parameters
    uint16_t sortTable[csvParameterTableEntries];
    for (int i = 0; i < csvParameterTableEntries; i++)
        sortTable[i] = i;
    for (int i = 0; i < (csvParameterTableEntries - 1); i++)
    {
        for (int j = i + 1; j < csvParameterTableEntries; j++)
        {
            if (strcmp(csvParameterTable[sortTable[i]]._parameterName, csvParameterTable[sortTable[j]]._parameterName) > 0)
            {
                uint32_t temp = i;
                i = j;
                j = temp;
            }
        }
    }

    // Display the parameters
    if (displayParameters)
    {
        for (int i = 0; i < csvParameterTableEntries; i++)
        {
            const CSV_PARAMETER_ENTRY * entry = &csvParameterTable[sortTable[i]];
            if (entry->_parameterType == TYPE_BOOL)
                Serial.printf("%s: %d\r\n", entry->_parameterName, *(bool *)entry->_parameterVariable);
            else if (entry->_parameterType == TYPE_TENTHS)
                Serial.printf("%s: %f4.2\r\n", entry->_parameterName, *(float *)entry->_parameterVariable);
            else if (entry->_parameterType == TYPE_UINT16)
                Serial.printf("%s: %f4.2\r\n", entry->_parameterName, *(uint16_t *)entry->_parameterVariable);
        }
    }

    // Display the time to next CSV update
    uint32_t minutes = (uint32_t)displayMinutes
                     * (uint32_t)(imagesBeforeCsvUpdate - (imageNumber % imagesBeforeCsvUpdate));
    uint32_t hours = minutes / 60;
    minutes -= hours * 60;
    Serial.printf("Time before CVS update (h:mm): %d:%02d\r\n", hours, minutes);

    // Set the next image number
    imageNumber += 1;

    // Wait for the menu system to exit
    menuWaitExit();

    // Activate wakeup timer
    esp_sleep_enable_timer_wakeup((uint64_t)displayMinutes * 60ull * 1000ull * 1000ull);

    // Enter deep sleep
    deepSleep();
}

//----------------------------------------
// loop - Called multiple times, each time executes a single pass
//----------------------------------------
void loop()
{
    // Never here! If you are using deep sleep, the whole program should be in setup() because the board restarts each
    // time. loop() must be empty!
}

//*********************************************************************
// Setup for core 0
void setupCore0(void *parameter)
{
    // Initialize the menus
    r4aMenuBegin(&serialMenu, menuTable, menuTableEntries);
//    serialMenu._debug = true;

    //****************************************
    // Execute loopCore0 forever
    //****************************************

    while (1)
        loopCore0();
}

//*********************************************************************
// Idle loop for core 0 the application
void loopCore0()
{
    if (serialMenuRunning)
    {
        // Process serial commands
        r4aSerialMenu(&serialMenu);
        serialMenuRunning = (serialMenu._menu != nullptr);
    }
    else
        serialMenuRunning = Serial.available() ? true : false;
}

//----------------------------------------
// Enter deep sleep
//----------------------------------------
void deepSleep()
{
    // Enable push button wakup from deep sleep on gpio 18
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_18, 0);

    // Start deep sleep (this function does not return). Program stops here.
    Serial.print("Going to sleep\r\n\n\n");
    esp_deep_sleep_start();
}

//----------------------------------------
// Display the battery voltage at the bottom of the screen
//----------------------------------------
void displayBatteryVoltageOverlay()
{
    uint16_t h;
    int16_t hRect;
    size_t length;
    uint16_t w;
    int16_t wRect;
    int16_t x;
    int16_t x1;
    int16_t y;
    int16_t y1;

    // Determine the text size
    display.setTextSize(2);
    display.getTextBounds(batteryVoltageString, 0, 0, &x1, &y1, &w, &h);

    // Add the white background for the text
    length = strlen(batteryVoltageString);
    hRect = (6 * h) / 4;
    wRect = ((length + 1) * w) / length;
    x = (DISPLAY_WIDTH - wRect) / 2;
    y = DISPLAY_HEIGHT - hRect;
    display.setCursor(x, y);
    display.fillRect(x, y, wRect, hRect, INKPLATE_WHITE);

    // Add the battery voltage text
    x = (DISPLAY_WIDTH - w) / 2;
    y = DISPLAY_HEIGHT - ((5 * h) / 4);
    display.setCursor(x, y);
    display.setTextColor(INKPLATE_BLACK);
    display.print(batteryVoltageString);
}

//----------------------------------------
// Draw text centered on the line
//----------------------------------------
void drawCenteredText(int16_t y, const char * text)
{
    uint16_t h;
    uint16_t w;
    int16_t x;
    int16_t x1;
    int16_t y1;

    // Calculate bounds starting at dummy coordinate (0, 0)
    display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

    // Center the text horizontally
    x = (DISPLAY_WIDTH - w) / 2;
    display.setCursor(x, y);
    display.print(text);
}

//----------------------------------------
// Dump a buffer in hex and ASCII
//----------------------------------------
void dumpBuffer(size_t offset, const uint8_t *buffer, size_t length, Print * display = &Serial)
{
    int bytes;
    const uint8_t *end;
    int index;

    end = &buffer[length];
    while (buffer < end)
    {
        // Determine the number of bytes to display on the line
        bytes = end - buffer;
        if (bytes > (16 - (offset & 0xf)))
            bytes = 16 - (offset & 0xf);

        // Display the offset
        display->printf("0x%08lx: ", offset);

        // Skip leading bytes
        for (index = 0; index < (offset & 0xf); index++)
            display->printf("   ");

        // Display the data bytes
        for (index = 0; index < bytes; index++)
            display->printf("%02X ", buffer[index]);

        // Separate the data bytes from the ASCII
        for (; index < (16 - (offset & 0xf)); index++)
            display->printf("   ");
        display->printf(" ");

        // Skip leading bytes
        for (index = 0; index < (offset & 0xf); index++)
            display->printf(" ");

        // Display the ASCII values
        for (index = 0; index < bytes; index++)
            display->printf("%c", ((buffer[index] < ' ') || (buffer[index] >= 0x7f)) ? '.' : buffer[index]);
        display->printf("\r\n");

        // Set the next line of data
        buffer += bytes;
        offset += bytes;
    }
}

//----------------------------------------
// Get the battery voltage
//----------------------------------------
void getBatteryVoltage()
{
    uint16_t h;
    const int loopCount = 8;
    float previousBatteryVoltage;
    uint16_t w;
    int16_t x;
    int16_t x1;
    int16_t y;
    int16_t y1;

    // Get previous battery voltage
    previousBatteryVoltage = batteryVoltage;

    // Compute the voltage
    batteryVoltage = 0;
    for (int i = 0; i < loopCount; i++)
        batteryVoltage += display.readBattery(); // Read battery voltage
    batteryVoltage = batteryVoltage / loopCount;

    // Determine if it is time to charge the battery
    // Below critical voltage and not charging
    Serial.printf("Battery Voltage: %4.2fV\r\n", batteryVoltage);
    sprintf(batteryVoltageString, "Battery: %4.2fV", batteryVoltage);
    if ((batteryVoltage < CHARGE_VOLTAGE) && (previousBatteryVoltage >= batteryVoltage))
        requestUsbCable(batteryVoltageString);
}

//----------------------------------------
// Display the fatal error
//----------------------------------------
void reportFatalError(const char * errorMessage)
{
    uint32_t milliseconds;
    uint32_t minutes;
    uint32_t seconds;
    uint32_t startMsec;

    // Display the error
    Serial.printf("%s\r\n", errorMessage);

    // Create the message in the frame buffer
    startMsec = millis();
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(INKPLATE_BLACK);
    drawCenteredText(200, errorMessage);

    // Display the time required to update the frame buffer
    milliseconds = millis() - startMsec;
    seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds to write the frame buffer\r\n",
                  seconds, milliseconds);

    // Display the error message on the e-paper display
    startMsec = millis();
    display.display();

    // Display the time required to update the e-paper display
    milliseconds = millis() - startMsec;
    seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds to copy the frame buffer to e-paper\r\n",
                  seconds, milliseconds);

    // Sleep
    deepSleep();
}

//----------------------------------------
// Print available heap
//----------------------------------------
void reportHeapNow(bool includePsram)
{
    if (includePsram)
        Serial.printf("FreeHeap: %d / HeapLowestPoint: %d / LargestBlock: %d / Used PSRAM: %d\r\n",
                      ESP.getFreeHeap(), xPortGetMinimumEverFreeHeapSize(),
                      heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), ESP.getPsramSize() - ESP.getFreePsram());
    else
        Serial.printf("FreeHeap: %d / HeapLowestPoint: %d / LargestBlock: %d\r\n", ESP.getFreeHeap(),
                      xPortGetMinimumEverFreeHeapSize(), heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

//----------------------------------------
// Request the USB cable
//----------------------------------------
void requestUsbCable(const char * batteryVoltageString)
{
    uint32_t milliseconds;
    uint32_t seconds;
    uint32_t startMsec;
    int16_t x = 25;
    int16_t y = 0;
    int16_t vSpacing = 200;

    // Request USB cable
    startMsec = millis();
    y += vSpacing;
    display.clearDisplay();     // Clear the frame buffer (does NOT clear the physical screen)
    display.setTextSize(20);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, "Plug In");

    y += vSpacing;
    drawCenteredText(y, "USB Cable");

    // Display the voltage
    y += vSpacing;
    y += vSpacing;
    display.setTextSize(18);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, batteryVoltageString);

    // Display the time required to update the frame buffer
    milliseconds = millis() - startMsec;
    seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds to write the frame buffer\r\n",
                  seconds, milliseconds);

    // Refresh the e-paper display to show changes
    startMsec = millis();
    display.display();

    // Display the time required to update the e-paper display
    milliseconds = millis() - startMsec;
    seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds to copy the frame buffer to e-paper\r\n",
                  seconds, milliseconds);

    // Enter sleep mode
    deepSleep();
}
