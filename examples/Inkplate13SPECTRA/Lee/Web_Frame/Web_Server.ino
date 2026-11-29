/**
 **************************************************
 * @file        Web_Server.ino
 * @brief       Web server support routines
 *
 * @details     The web server supports Web_Frame configuration
 *
 * @author      Lee Leahy
 * @date        2026-11-14
 **************************************************/

//----------------------------------------
// Constants
//----------------------------------------

static const char *TAG = "WEB_SERVER";

#define WEB_PAGE_CSV_FILE_URL_SAVE          "CSV_File_URL_Save"
#define WEB_PAGE_FIRMWARE_URL_SAVE          "Firmware_URL_Save"
#define WEB_PAGE_NETWORK_SAVE               "Network_Save"
#define WEB_PAGE_PASSWORD_SAVE              "Password_Save"

#define WEB_SERVER_PARAMETER_CSV_FILE_URL   "CSV_File_URL"
#define WEB_SERVER_PARAMETER_FIRMWARE_URL   "Firmware_URL"
#define WEB_SERVER_PARAMETER_PASSWORD       "Password"
#define WEB_SERVER_PARAMETER_SSID           "SSID"

//----------------------------------------
// Locals
//----------------------------------------

static httpd_handle_t webServerHandle;

static WEB_PAGE_HANDLER webServerRootPageRoutine;

//----------------------------------------
// Display the WiFi data
//----------------------------------------
void webServerDisplayWifiData()
{
    IPAddress ipAddress;

    // Get the WiFi information
    ipAddress = WiFi.localIP();

    // Update the e-paper display
    displaySoftApData(ssid[0], password[0], ipAddress.toString().c_str());
}

//----------------------------------------
// Get parameters from the request
//----------------------------------------
esp_err_t webServeGetParameters(httpd_req_t *req,
                                char * &buffer,
                                size_t &length)
{
    int bytesReceived;
    esp_err_t requestStatus;

    do
    {
        requestStatus = ESP_FAIL;

        // Get the size of the parameters
        length = req->content_len;

        // Allocate the buffer
        buffer = (char *)malloc(length + 1);
        if (buffer == nullptr)
            break;

        // Copy the parameters
        bytesReceived = httpd_req_recv(req, buffer, req->content_len);
        if (bytesReceived <= 0)
            break;

        // Zero terminate the parameter string
        buffer[length] = 0;
        requestStatus = ESP_OK;
    } while (0);
    return requestStatus;
}

//----------------------------------------
// Generate the Not Found page
//----------------------------------------
esp_err_t webServerHandlerPageNotFound(httpd_req_t *req, httpd_err_code_t err)
{
    String logMessage;
    char *pos;
    String redirectLocation;
    esp_err_t requestStatus;

    // Set the 404 status code
    const char *statusText = "Error 404, page not found";
    httpd_resp_set_status(req, statusText);

    // Set the content type
    httpd_resp_set_type(req, "text/html");

    // Send the response
    String htmlResponse = "<h1>";
    htmlResponse += statusText;
    htmlResponse += "</h1><p>The requested page (";
    htmlResponse += req->uri;
    htmlResponse += ") was not found.</p>";
    requestStatus = httpd_resp_send(req, htmlResponse.c_str(), htmlResponse.length());

    // Return ESP_OK to indicate the error was handled successfully
    return requestStatus;
}

//----------------------------------------
// Request CSV file URL
//----------------------------------------
esp_err_t webServerPageCsvFileUrlGet(httpd_req_t *req)
{
    String page;
    esp_err_t requestStatus;

    // Build the web page
    page = "<html>\n";
    page += "  <head>\n";
    page += "    <title>Get CSV File URL</title>\n";
    page += "  </head>\n";
    page += "  <body>\n";
    page += "    <h1>Get CSV File URL</h1>\n";
    page += "    <form action=\"";
    page += WEB_PAGE_CSV_FILE_URL_SAVE;
    page += "\" method=\"post\">\n";
    page += "      <label for=\"";
    page += WEB_SERVER_PARAMETER_CSV_FILE_URL;
    page += "\">Enter the CSV file URL:</label>\n";
    page += "      <input type=\"text\" id=\"";
    page += WEB_SERVER_PARAMETER_CSV_FILE_URL;
    page += "\" name=\"";
    page += WEB_SERVER_PARAMETER_CSV_FILE_URL;
    page += "\" placeholder=\"Enter the CSV file URL\">\n";
    page += "      <button type=\"submit\">Save</button>\n";
    page += "    </form>\n";
    page += "  </body>\n";
    page += "</html>\n";

    // Send the web page
    requestStatus = httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);
    return requestStatus;
}

//----------------------------------------
// Save the CSV file URL
//----------------------------------------
esp_err_t webServerPageCsvFileUrlSave(httpd_req_t *req)
{
    esp_err_t requestStatus;
    char temp[128];
    char * value;

    // Get the CSV file URL parameter
    requestStatus = webServerPageProcessParameter(req,
                                                  WEB_SERVER_PARAMETER_CSV_FILE_URL,
                                                  temp,
                                                  sizeof(temp),
                                                  &value);
    if (requestStatus == ESP_OK)
    {
        char * csvUrl;
        const R4A_ESP32_NVM_PARAMETER * nvmParam;

        // Replace special characters in URL
        csvUrl = (char *)malloc(strlen(value) + 1);
        webServerReplaceSpecialCharacters(value, csvUrl);

        // Save the CSV file URL value
        nvmParam = r4aEsp32NvmParameterLookup(nvmParameters,
                                              nvmParameterCount,
                                              "csvFileUrl",
                                              nullptr);
        requestStatus = r4aEsp32NvmParameterSet(parameterFilePath,
                                                nvmParameters,
                                                nvmParameterCount,
                                                nvmParam,
                                                csvUrl,
                                                nullptr,
                                                false) ? ESP_OK : ESP_FAIL;
        free(csvUrl);

        // Display the get firmware URL page
        requestStatus = webServerPageFirmwareUrlGet(req);
    }
    else
        // Display the get CSV file URL page
        requestStatus = webServerPageCsvFileUrlGet(req);

    return requestStatus;
}

//----------------------------------------
// Request Firmware URL
//----------------------------------------
esp_err_t webServerPageFirmwareUrlGet(httpd_req_t *req)
{
    char defaultFirmwareUrl[strlen((const char *)csvFileUrl) + strlen(APP_NAME) + 1];
    int i;
    String page;
    esp_err_t requestStatus;

    // Build the default firmware URL
    strcpy(defaultFirmwareUrl, (const char *)csvFileUrl);
    for (i = strlen(defaultFirmwareUrl) - 1; i >= 0; i--)
    {
        if (defaultFirmwareUrl[i] == '/')
            break;
    }
    defaultFirmwareUrl[++i] = 0;
    strcat(defaultFirmwareUrl, APP_NAME);

    // Build the web page
    page = "<html>\n";
    page += "  <head>\n";
    page += "    <title>Get Firmware URL</title>\n";
    page += "  </head>\n";
    page += "  <body>\n";
    page += "    <h1>Get Firmware URL</h1>\n";
    page += "    <form action=\"";
    page += WEB_PAGE_FIRMWARE_URL_SAVE;
    page += "\" method=\"post\">\n";
    page += "      <label for=\"";
    page += WEB_SERVER_PARAMETER_FIRMWARE_URL;
    page += "\">Enter the Firmware URL:</label>\n";
    page += "      <input type=\"text\" id=\"";
    page += WEB_SERVER_PARAMETER_FIRMWARE_URL;
    page += "\" name=\"";
    page += WEB_SERVER_PARAMETER_FIRMWARE_URL;
    page += "\" placeholder=\"";
    page += defaultFirmwareUrl;
    page += "\">\n";
    page += "      <button type=\"submit\">Save</button>\n";
    page += "    </form>\n";
    page += "  </body>\n";
    page += "</html>\n";

    // Send the web page
    requestStatus = httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);
    return requestStatus;
}

//----------------------------------------
// Save the firmware URL
//----------------------------------------
esp_err_t webServerPageFirmwareUrlSave(httpd_req_t *req)
{
    esp_err_t requestStatus;
    char temp[128];
    char * value;

    // Get the firmware URL parameter
    requestStatus = webServerPageProcessParameter(req,
                                                  WEB_SERVER_PARAMETER_FIRMWARE_URL,
                                                  temp,
                                                  sizeof(temp),
                                                  &value);
    if (requestStatus == ESP_OK)
    {
        char * defaultFirmwareUrl;
        const R4A_ESP32_NVM_PARAMETER * nvmParam;

        // Replace special characters in URL
        defaultFirmwareUrl = (char *)malloc(strlen(value) + 1);
        webServerReplaceSpecialCharacters(value, defaultFirmwareUrl);

        // Save the CSV file URL value
        nvmParam = r4aEsp32NvmParameterLookup(nvmParameters,
                                              nvmParameterCount,
                                              "firmwareUrl",
                                              nullptr);
        requestStatus = r4aEsp32NvmParameterSet(parameterFilePath,
                                                nvmParameters,
                                                nvmParameterCount,
                                                nvmParam,
                                                defaultFirmwareUrl,
                                                nullptr,
                                                false) ? ESP_OK : ESP_FAIL;
        free(defaultFirmwareUrl);

        // Start displaying the pictures
        requestStatus = webServerStartStation(req);
    }
    else
        // Display the get CSV file URL page
        requestStatus = webServerPageCsvFileUrlGet(req);

    return requestStatus;
}

//----------------------------------------
// Save the WiFi network (SSID)
//----------------------------------------
esp_err_t webServerPageNetworkSave(httpd_req_t *req)
{
    int index;
    esp_err_t requestStatus;
    char temp[128];
    char * value;

    // Get the SSID parameter
    requestStatus = webServerPageProcessParameter(req,
                                                  WEB_SERVER_PARAMETER_SSID,
                                                  temp,
                                                  sizeof(temp),
                                                  &value);
    if ((requestStatus == ESP_OK) && (sscanf(value, "%d", &index) == 1)
        && (index >= 0) && (index < wifiNetworkScanCount))
    {
        const R4A_ESP32_NVM_PARAMETER * nvmParam;

        // Save the SSID value
        nvmParam = r4aEsp32NvmParameterLookup(nvmParameters,
                                              nvmParameterCount,
                                              "wifiSsid1",
                                              nullptr);
        requestStatus = r4aEsp32NvmParameterSet(parameterFilePath,
                                                nvmParameters,
                                                nvmParameterCount,
                                                nvmParam,
                                                wifiNetworks[index],
                                                nullptr,
                                                false) ? ESP_OK : ESP_FAIL;

        // Display the get password page
        requestStatus = webServerPagePasswordGet(req);
    }
    else
        // Display the select network page
        requestStatus = webServerPageNetworkSelect(req);

    return requestStatus;
}

//----------------------------------------
// Select network web page
//----------------------------------------
esp_err_t webServerPageNetworkSelect(httpd_req_t *req)
{
    String page;
    esp_err_t requestStatus;

    // Build the web page
    page = "<html>\n"
           "  <head>\n"
           "    <title>Select Network</title>\n"
           "  </head>\n"
           "  <body>\n"
           "    <h1>Select Network</h1>\n"
           "    <form action=\""
           WEB_PAGE_NETWORK_SAVE
           "\" method=\"post\">\n"
           "      <label for=\""
           WEB_SERVER_PARAMETER_SSID
           "\">Choose a WiFi Network SSID:</label>\n"
           "      <select id=\""
           WEB_SERVER_PARAMETER_SSID
           "\" name=\""
           WEB_SERVER_PARAMETER_SSID
           "\">\n";;
    for (int i = 0; i < wifiNetworkScanCount; i++)
    {
        page += "        <option value=\"";
        page += String(i);
        page += "\">";
        page += wifiNetworks[i];
        page += "</option>\n";
    }
    page += "      </select>\n"
            "      <button type=\"submit\">Select</button>\n"
            "    </form>\n"
            "  </body>\n"
            "</html>\n";

    // Send the web page
    requestStatus = httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);

    // Display the WiFi SSIDs
    Serial.println("Displaying the WiFi networks");
    networkDisplayWifiSsids();

    return requestStatus;
}

//----------------------------------------
// Request WiFi password
//----------------------------------------
esp_err_t webServerPagePasswordGet(httpd_req_t *req)
{
    String page;
    esp_err_t requestStatus;

    // Build the web page
    page = "<html>\n";
    page += "  <head>\n";
    page += "    <title>Get ";
    page += ssid[0];
    page += " Password</title>\n";
    page += "  </head>\n";
    page += "  <body>\n";
    page += "    <h1>Get Password</h1>\n";
    page += "    <form action=\"";
    page += WEB_PAGE_PASSWORD_SAVE;
    page += "\" method=\"post\">\n";
    page += "      <label for=\"";
    page += WEB_SERVER_PARAMETER_PASSWORD;
    page += "\">Enter the WiFi password:</label>\n";
    page += "      <input type=\"text\" id=\"";
    page += WEB_SERVER_PARAMETER_PASSWORD;
    page += "\" name=\"";
    page += WEB_SERVER_PARAMETER_PASSWORD;
    page += "\" placeholder=\"Enter your Wifi Password\">\n";
    page += "      <button type=\"submit\">Save</button>\n";
    page += "    </form>\n";
    page += "  </body>\n";
    page += "</html>\n";

    // Send the web page
    requestStatus = httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);
    return requestStatus;
}

//----------------------------------------
// Save the WiFi password
//----------------------------------------
esp_err_t webServerPagePasswordSave(httpd_req_t *req)
{
    esp_err_t requestStatus;
    char temp[128];
    char * value;

    // Get the password parameter
    requestStatus = webServerPageProcessParameter(req,
                                                  WEB_SERVER_PARAMETER_PASSWORD,
                                                  temp,
                                                  sizeof(temp),
                                                  &value);
    if (requestStatus == ESP_OK)
    {
        char * networkPassword;
        const R4A_ESP32_NVM_PARAMETER * nvmParam;

        // Replace special characters in URL
        networkPassword = (char *)malloc(strlen(value) + 1);
        webServerReplaceSpecialCharacters(value, networkPassword);

        // Save the password value
        nvmParam = r4aEsp32NvmParameterLookup(nvmParameters,
                                              nvmParameterCount,
                                              "wifiPass1",
                                              nullptr);
        requestStatus = r4aEsp32NvmParameterSet(parameterFilePath,
                                                nvmParameters,
                                                nvmParameterCount,
                                                nvmParam,
                                                networkPassword,
                                                nullptr,
                                                false) ? ESP_OK : ESP_FAIL;
        free(networkPassword);

        // Display the get CSV file URL page
        if (requestStatus == ESP_OK)
            requestStatus = webServerPageCsvFileUrlGet(req);
    }
    else
        // Display the password page
        requestStatus = webServerPagePasswordGet(req);

    return requestStatus;
}

//----------------------------------------
// Process the parameter
//----------------------------------------
esp_err_t webServerPageProcessParameter(httpd_req_t *req,
                                        const char * parameterName,
                                        char * value,
                                        size_t valueBytes,
                                        char ** parameterValueAddress
                                        )
{
    char * buffer;
    size_t length;
    esp_err_t requestStatus;

    // Get the parameter string from the URL
    *parameterValueAddress = nullptr;
    requestStatus = webServeGetParameters(req, buffer, length);
    if ((requestStatus == ESP_OK) && length)
    {
        // Get the parameter value
        requestStatus = httpd_query_key_value(buffer,
                                              parameterName,
                                              value,
                                              valueBytes);
        if (requestStatus == ESP_OK)
            // Set the parameter value
            *parameterValueAddress = value;
    }

    // Done with the parameter string
    if (buffer)
        free(buffer);
    return requestStatus;
}

//----------------------------------------
// Display the root ("/") web page
//----------------------------------------
esp_err_t webServerPageRoot(httpd_req_t *req)
{
    esp_err_t requestStatus;

    // Call the root page routine
    if (webServerRootPageRoutine == nullptr)
    {
        Serial.printf("webServerRootPageRoutine: nullptr\r\n");
        requestStatus = webServerHandlerPageNotFound(req, HTTPD_404_NOT_FOUND);
    }
    else
        requestStatus = webServerRootPageRoutine(req);
    return requestStatus;
}

//----------------------------------------
// URI handler structures
//----------------------------------------

// Root URL, select network
const httpd_uri_t uriRoot =
{
    .uri      = "/",
    .method   = HTTP_GET,
    .handler  = webServerPageRoot,
    .user_ctx = NULL
};

// Get CSV file URL
const httpd_uri_t uriCsvFileUrlSave =
{
    .uri      = "/"WEB_PAGE_CSV_FILE_URL_SAVE,
    .method   = HTTP_POST,
    .handler  = webServerPageCsvFileUrlSave,
    .user_ctx = NULL
};

// Save Firmware URL
const httpd_uri_t uriFirmwareUrlSave =
{
    .uri      = "/"WEB_PAGE_FIRMWARE_URL_SAVE,
    .method   = HTTP_POST,
    .handler  = webServerPageFirmwareUrlSave,
    .user_ctx = NULL
};

// Save WiFi network SSID
const httpd_uri_t uriNetworkSave =
{
    .uri      = "/"WEB_PAGE_NETWORK_SAVE,
    .method   = HTTP_POST,
    .handler  = webServerPageNetworkSave,
    .user_ctx = NULL
};

// Save WiFi password
const httpd_uri_t uriPasswordSave =
{
    .uri      = "/"WEB_PAGE_PASSWORD_SAVE,
    .method   = HTTP_POST,
    .handler  = webServerPagePasswordSave,
    .user_ctx = NULL
};

//----------------------------------------
// Replace special characters in URL
//----------------------------------------
void webServerReplaceSpecialCharacters(const char * value, char * url)
{
    int pos = 0;
    for (int i = 0; i < strlen(value); i++)
    {
        // Locate a special character
        if (value[i] != '%')
        {
            // Save this character
            url[pos++] = value[i];
            continue;
        }

        // Skip over the percent sign (%)
        i += 1;

        // Get the special character value
        int hexNumber;
        sscanf(&value[i], "%2x", &hexNumber);
        i += 1;

        // Save the character
        url[pos++] = (char)hexNumber;
    }

    // Zero-terminate the URL string
    url[pos] = 0;
}

//----------------------------------------
// Start the web server
//----------------------------------------
bool webServerStart(WEB_PAGE_HANDLER pageRoutine)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    esp_err_t status;
    bool success;

    webServerHandle = NULL;
    webServerRootPageRoutine = pageRoutine;

    config.stack_size = 8 * 1024;
    success = (httpd_start(&webServerHandle, &config) == ESP_OK);
    if (success == false)
        Serial.printf("ERROR: Failed to start the web server\r\n");
    else
    {
        do
        {
            success = false;

            // Register the page not found (404) error handler
            Serial.println("Registering the page not found handler");
            status = httpd_register_err_handler(webServerHandle,
                                                HTTPD_404_NOT_FOUND,
                                                webServerHandlerPageNotFound);
            if (status != ESP_OK)
                break;

            // Register the web pages
            Serial.println("Registering the web page handlers");
            status = httpd_register_uri_handler(webServerHandle, &uriRoot);
            if (status != ESP_OK)
                break;
            status = httpd_register_uri_handler(webServerHandle, &uriNetworkSave);
            if (status != ESP_OK)
                break;
            status = httpd_register_uri_handler(webServerHandle, &uriPasswordSave);
            if (status != ESP_OK)
                break;
            status = httpd_register_uri_handler(webServerHandle, &uriCsvFileUrlSave);
            if (status != ESP_OK)
                break;
            status = httpd_register_uri_handler(webServerHandle, &uriFirmwareUrlSave);
            success = (status == ESP_OK);
        } while (0);
    }
    return success;
}

//----------------------------------------
// Connect to the specified access point
//----------------------------------------
esp_err_t webServerStartStation(httpd_req_t *req)
{
    String page;
    esp_err_t requestStatus;

    // Build the web page
    page = "<html>\n";
    page += "  <head>\n";
    page += "    <title>Connect to WiFi network (SSID)</title>\n";
    page += "  </head>\n";
    page += "  <body>\n";
    page += "    <h1>Connecting to ";
    page += ssid[0];
    page += "</h1>\n";
    page += "  </body>\n";
    page += "</html>\n";

    // Send the web page
    requestStatus = httpd_resp_send(req, page.c_str(), HTTPD_RESP_USE_STRLEN);

    // Tell the upper layer that it time to verify the connection
    if (requestStatus == ESP_OK)
    {
        networkCredentialsAvailable = true;
        csvFileUrlAvailable = true;
        firmwareUrlAvailable = true;
    }

    return requestStatus;
}

//----------------------------------------
// Stop the web server
//----------------------------------------
bool webServerStop(void)
{
    httpd_handle_t handle;
    bool success;

    // Stop the web server
    handle = webServerHandle;
    webServerHandle = nullptr;
    success == httpd_stop(handle);
    if (success == false)
        webServerHandle = handle;
    return success;
}
