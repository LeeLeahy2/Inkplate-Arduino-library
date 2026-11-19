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

#define WEB_PAGE_NETWORK_SAVE               "Network_Save"

#define WEB_SERVER_PARAMETER_SSID           "SSID"

//----------------------------------------
// Locals
//----------------------------------------

static httpd_handle_t webServerHandle;

static WEB_PAGE_HANDLER webServerRootPageRoutine;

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
            success = (status == ESP_OK);
        } while (0);
    }
    return success;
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
