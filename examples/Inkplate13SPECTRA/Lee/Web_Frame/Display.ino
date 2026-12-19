/**
 **************************************************
 * @file        Display.ino
 * @brief       Display images and text on the e-paper device.
 *
 * @details     Support routines to display images and text on the e-paper
 *              device.
 *
 * @author      Lee Leahy
 * @date        2026-10-16
 **************************************************/

//----------------------------------------
// Display battery charging
//----------------------------------------
void displayBatteryCharging()
{
    uint32_t startMsec;
    int16_t vSpacing = 200;
    int16_t x = 25;
    int16_t y = 0;

    // Request USB cable
    startMsec = millis();
    y += vSpacing;
    display.clearDisplay();     // Clear the frame buffer (does NOT clear the physical screen)
    display.setTextSize(20);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, "Battery");

    y += vSpacing;
    drawCenteredText(y, "Charging");

    // Display the voltage
    y += vSpacing;
    y += vSpacing;
    display.setTextSize(18);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, batteryVoltageString);

    // Refresh the e-paper display to show changes
    displayEpaperUpdateTimes(startMsec);

    // Display this screen for at least 15 seconds
    displayHoldMsec = millis() + (15 * MILLISECONDS_IN_A_SECOND);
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
// Display the first boot
//----------------------------------------
void displayFirstBoot()
{
    uint64_t gBytes;
    char line[32];
    uint32_t startMsec;
    int16_t vSpacing = 200;
    int16_t x = 25;
    int16_t y = 0;

    // Build the version number
    sprintf(line, "v%d.%02d", firmwareVersionMajor, firmwareVersionMinor);

    // Display the first boot message
    startMsec = millis();
    y += vSpacing;
    display.clearDisplay();     // Clear the frame buffer (does NOT clear the physical screen)
    display.setTextSize(20);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, line);

    y += vSpacing;
    drawCenteredText(y, "First Boot");

    y += vSpacing;
    gBytes = (sdCardBytes + (512ull * 1000ull * 1000ull)) / (1000ull * 1000ull * 1000ull);
    sprintf(line, "%lldGB uSD card\r\n", gBytes);
    display.setTextSize(15);
    drawCenteredText(y, line);

    // Display the voltage
    y += vSpacing;
    display.setTextSize(18);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, batteryVoltageString);

    // Refresh the e-paper display to show changes
    displayEpaperUpdateTimes(startMsec);

    // Display this screen for at least 15 seconds
    displayHoldMsec = millis() + (15 * MILLISECONDS_IN_A_SECOND);
}

//----------------------------------------
// Display the soft AP data
//----------------------------------------
void displaySoftApData(const char * ssid, const char * password, const char * ipAddress)
{
    char line[80];
    uint32_t startMsec;
    int vSpacing;
    int x;
    int y;

    // Initialize the display
    startMsec = millis();
    display.clearDisplay();     // Clear the frame buffer (does NOT clear the physical screen)
    vSpacing = 50;
    x = vSpacing;
    display.setTextSize(vSpacing / 10); // Set text size (uint8_t, default is 1)

    // Display the header
    y = vSpacing;
    drawText(x, y, "Use a phone, tablet or computer");
    y += vSpacing;
    drawText(x, y, "Connect to the following WiFi network:");
    y += 2 * vSpacing;

    // Display the SSID
    sprintf(line, "SSID:     %s", ssid);
    Serial.println(line);
    drawText(x, y, line);
    y += vSpacing;

    // Display the password
    sprintf(line, "Password: %s", password);
    Serial.println(line);
    drawText(x, y, line);
    y += 2 * vSpacing;

    // Display the URL header
    drawText(x, y, "Open the following URL in the web browser:");
    y += 2 * vSpacing;

    // Display the IP address
    sprintf(line, "URL: http://%s", ipAddress);
    Serial.println(line);
    drawText(x, y, line);

    // Refresh the e-paper display to show changes
    displayEpaperUpdateTimes(startMsec);
}

//----------------------------------------
// Display the times to display data on the e-paper screen
//----------------------------------------
void displayComputeDeltaTime(uint32_t startMsec, const char * text)
{
    uint32_t milliseconds;

    // Display the time required to update the frame buffer
    milliseconds = millis() - startMsec;
    displayDeltaTime(milliseconds, text);
}

//----------------------------------------
// Display the times to display data on the e-paper screen
//----------------------------------------
void displayDeltaTime(uint32_t milliseconds, const char * text)
{
    uint32_t seconds;

    // Display the time required to update the frame buffer
    seconds = milliseconds / MILLISECONDS_IN_A_SECOND;
    milliseconds -= seconds * MILLISECONDS_IN_A_SECOND;
    Serial.printf("%d.%03d seconds%s\r\n", seconds, milliseconds, text);
}

//----------------------------------------
// Display the times to display data on the e-paper screen
//----------------------------------------
void displayEpaperUpdateTimes(uint32_t startMsec)
{
    // Display the time required to update the frame buffer
    displayComputeDeltaTime(startMsec, " to write the frame buffer");

    // Display the error message on the e-paper display
    startMsec = millis();
    display.display();

    // Display the time required to update the e-paper display
    displayComputeDeltaTime(startMsec, " to copy the frame buffer to e-paper");
}

//----------------------------------------
// Display the verifying files message
//----------------------------------------
void displayVerifyingFiles()
{
    uint64_t gBytes;
    char line[32];
    uint32_t startMsec;
    int16_t vSpacing = 200;
    int16_t x = 25;
    int16_t y = 0;

    // Request USB cable
    startMsec = millis();
    y += vSpacing;
    display.clearDisplay();     // Clear the frame buffer (does NOT clear the physical screen)
    display.setTextSize(20);    // Set text size (uint8_t, default is 1)
    drawCenteredText(y, "Verifying");

    y += vSpacing;
    drawCenteredText(y, "Files on");

    // Display the voltage
    y += vSpacing;
    gBytes = (sdCardBytes + (512ull * 1000ull * 1000ull)) / (1000ull * 1000ull * 1000ull);
    sprintf(line, "%lldGB uSD card\r\n", gBytes);
    display.setTextSize(15);
    drawCenteredText(y, line);

    // Refresh the e-paper display to show changes
    displayEpaperUpdateTimes(startMsec);
}

//----------------------------------------
// Draw text centered on the line
//----------------------------------------
uint16_t drawCenteredText(int16_t y, const char * text)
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
    return w;
}

//----------------------------------------
// Draw text centered on the line
//----------------------------------------
uint16_t drawText(int16_t x, int16_t y, const char * text)
{
    uint16_t h;
    uint16_t w;
    int16_t x1;
    int16_t y1;

    // Calculate bounds starting at dummy coordinate (0, 0)
    display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);

    // Display the text
    display.setCursor(x, y);
    display.print(text);
    return w;
}

//----------------------------------------
// Display the fatal error
//----------------------------------------
void reportFatalError(const char * errorMessage)
{
    uint32_t startMsec;

    // Display the error
    Serial.printf("%s\r\n", errorMessage);

    // Create the message in the frame buffer
    startMsec = millis();
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(INKPLATE_BLACK);
    drawCenteredText(200, errorMessage);

    // Display the error message on the e-paper display
    displayEpaperUpdateTimes(startMsec);

    // Sleep
    deepSleep(0);
}

//----------------------------------------
// Request the USB cable
//----------------------------------------
void requestUsbCable(const char * batteryVoltageString)
{
    uint32_t startMsec;
    int16_t vSpacing = 200;
    int16_t x = 25;
    int16_t y = 0;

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

    // Refresh the e-paper display to show changes
    displayEpaperUpdateTimes(startMsec);
}
