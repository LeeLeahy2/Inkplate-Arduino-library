/**
 **************************************************
 * @file        Parameter.ino
 * @brief       Parameter support routines for Web_Frame
 *
 * @details     Extract parameters from the CSV control file
 *
 * @author      Lee Leahy
 * @date        2026-10-22
 **************************************************/

//----------------------------------------
// Get the required parameters
//----------------------------------------
void parameterGetRequired()
{
    bool connected;
    HTTPClient https;
    char * url;

    // Count the number of SSIDs and passwords
    networkCountWiFiSsidsAndPasswords();

    // Assume none of the data is available
    connected = false;
    networkCredentialsAvailable = false;
    csvFileUrlAvailable = false;
    firmwareUrlAvailable = false;

    // Determine if the SSID and password are valid
    if (wifiNetworkCount)
    {
        // Verify the WiFi network (SSID and password)
        Serial.println("Verifying the WiFi network credentials");
        connected = networkStart(WIFI_CONNECT_SECONDS);
    }

    // Get a valid set of WiFi network credentials
    while (connected == false)
    {
        // Select soft AP mode
        Serial.println("Switching to soft AP mode");
        WiFi.mode(WIFI_AP);

        // Start the soft AP
        Serial.println("Starting soft AP");
        networkStartAp(1);

        // Get the list of WiFi networks (SSIDs)
        Serial.println("Scanning WiFi networks");
        networkGetWifiSsidList();

        // No available credentials
        networkCredentialsAvailable = false;

        // Start the web server
        Serial.println("Starting the web-server");
        webServerStart(webServerPageNetworkSelect);

        // Wait for network credentials
        Serial.println("Waiting for network credentials");
        while (networkCredentialsAvailable == false)
            delay(100);
        delay(500);

        // Stop the web server
        Serial.println("Stopping the web-server");
        webServerStop();

        // Stop the AP
        Serial.println("Stopping the soft AP");
        WiFi.AP.end();
        delay(5 * 1000);

        // Update the count of SSIDs and passwords
        networkCountWiFiSsidsAndPasswords();

        // Verify the WiFi network (SSID and password)
        Serial.println("Verifying the WiFi network credentials");
        connected = networkStart(WIFI_CONNECT_SECONDS);
    }

    // Mark the WiFi network credentials as verified
    Serial.printf("WiFi network credentials verified\r\n");
    networkCredentialsVerified = true;

    // Verify the CSV file URL
    while (csvFileUrlVerified == false)
    {
        if (csvFileUrl)
        {
            Serial.println("Verifying the CSV file URL");
            csvFileUrlVerified = https.begin((const char *)csvFileUrl);
            https.end();
            if (csvFileUrlVerified)
                break;
        }

        // The CSV file URL is invalid
        // Displaying the WiFi network credentials
        webServerDisplayWifiData();

        // Start the web server
        Serial.println("Starting the web-server");
        csvFileUrlAvailable = false;
        if (webServerStart(webServerPageCsvFileUrlGet) == false)
            Serial.printf("ERROR: Failed to start the web server!\r\n");

        // Wait for CSV file URL
        Serial.println("Waiting for CSV file URL");
        while (csvFileUrlAvailable == false)
            delay(100);
        delay(500);

        // Stop the web server
        Serial.println("Stopping the web-server");
        webServerStop();
    }

    // Mark the CSV file URL as verified
    Serial.printf("CSV file URL verified\r\n");

    // Verify the firmware URL
    url = nullptr;
    while (firmwareUrlVerified == false)
    {
        // Free the URL
        if (url)
        {
            free(url);
            url = nullptr;
        }

        // Copy the firmware URL
        if (firmwareUrl)
        {
            int pos;

            url = (char *)malloc(strlen((const char *)firmwareUrl) + 1);
            if (url)
            {
                strcpy(url, (const char *)firmwareUrl);

                // Remove the APP name
                pos = strlen(url) + 1;
                while (pos && (url[pos - 1] != '/'))
                    pos -= 1;
                url[pos] = 0;
            }
        }

        if (url)
        {
            Serial.println("Verifying the firmware URL");
            firmwareUrlVerified = https.begin((const char *)url);
            https.end();
            if (firmwareUrlVerified)
                break;
        }

        // The firmware URL is invalid
        // Displaying the WiFi network credentials
        webServerDisplayWifiData();

        // Start the web server
        Serial.println("Starting the web-server");
        firmwareUrlAvailable = false;
        if (webServerStart(webServerPageFirmwareUrlGet) == false)
            Serial.printf("ERROR: Failed to start the web server!\r\n");

        // Wait for firmware URL
        Serial.println("Waiting for firmware URL");
        while (firmwareUrlAvailable == false)
            delay(100);
        delay(500);

        // Stop the web server
        Serial.println("Stopping the web-server");
        webServerStop();
    }

    // Free the URL
    if (url)
    {
        free(url);
        url = nullptr;
    }

    // Mark the firmware URL as verified
    Serial.printf("Firmware URL verified\r\n");

    // Mark the required parameters as available
    requiredParametersVerified = true;
}

//----------------------------------------
// Set a parameter's value
//----------------------------------------
bool parameterSetValue(int parameter, const char * parameterValueString)
{
    char errorMessage[80];
    float fValue;
    int iValue;
    const char * parameterName;
    int parameterType;
    bool success;
    union
    {
        bool * b;
        char * c;
        double * d;
        float * f;
        int * i;
        int8_t * i8;
        int16_t * i16;
        int32_t * i32;
        int64_t * i64;
        uint8_t * u8;
        uint16_t * u16;
        uint32_t * u32;
        uint64_t * u64;
        void * v;
    } variable;

    // Get the numeric parameter value
    success = true;
    parameterName = csvParameterTable[parameter]._parameterName;
    parameterType = csvParameterTable[parameter]._parameterType;
    variable.v = csvParameterTable[parameter]._parameterVariable;
    if ((parameterType != TYPE_STRING)
        && (sscanf(parameterValueString, "0x%x", &iValue) != 1)
        && (sscanf(parameterValueString, "%d", &iValue) != 1))
    {
        success = false;
        sprintf(errorMessage, "ERROR: Invalid value (%s) for parameter %s\r\n",
                parameterValueString, parameterName);
        Serial.printf("%s\r\n", errorMessage);
    }

    // Process the parameter
    switch (parameterType)
    {
        // Handle unknown types
        default:
            sprintf(errorMessage, "Parameter %s, type not implemented", parameterName);
            Serial.printf("%s\r\n", errorMessage);
            reportFatalError(errorMessage);
            break;

        case TYPE_BOOL:
            *variable.b = (bool)iValue;
            break;

        case TYPE_TENTHS:
            fValue = iValue;
            *variable.f = fValue / 10.;
            break;

        case TYPE_UINT16:
            *variable.u16 = (uint16_t)iValue;
            break;
    }
    return success;
}
