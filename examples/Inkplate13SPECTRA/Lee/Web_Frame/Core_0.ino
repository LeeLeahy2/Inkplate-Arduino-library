/**
 **************************************************
 * @file        Core_0.ino
 * @brief       Routines running on the second processor
 *
 * @details     Core 0 performs the following tasks:
 *              * Get USB serial input for menu system
 *
 * @author      Lee Leahy
 * @date        2026-11-13
 **************************************************/

//----------------------------------------
// Setup for core 0
//----------------------------------------
void setupCore0(void *parameter)
{
    // Initialize the menus
    r4aMenuBegin(&serialMenu, menuTable, menuTableEntries);
//    serialMenu._debug = true;

    // Execute loopCore0 forever
    while (1)
        loopCore0();
}

//----------------------------------------
// Idle loop for core 0 the application
//----------------------------------------
void loopCore0()
{
    // Process USB serial input from the user
    if (serialMenuRunning)
    {
        // Process serial commands
        r4aSerialMenu(&serialMenu);
        serialMenuRunning = (serialMenu._menu != nullptr);
    }
    else
        serialMenuRunning = Serial.available() ? true : false;
}

