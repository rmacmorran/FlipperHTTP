/* gopher_client.cpp - Gopher Protocol Support for FlipperHTTP
Author: rmacmorran (based on FlipperHTTP by JBlanked)
Github: https://github.com/rmacmorran/FlipperHTTP
Info: Implements Gopher protocol (RFC 1436) for browsing Gopherspace
Created: 2025-12-04
*/

#include "gopher_client.hpp"

GopherClient::GopherClient()
{
    lastError[0] = '\0';
    connectTime = 0;
    timedOut = false;
}

GopherClient::~GopherClient()
{
    close();
}

bool GopherClient::connect(const char *host, uint16_t port)
{
    if (client.connected())
    {
        close();
    }

    connectTime = millis();
    timedOut = false;

    // WiFiClient.connect() can block for 30+ seconds on ESP32
    // We need to check if the connection succeeds within reasonable time
    client.setTimeout(3000); // 3 second socket timeout for read/write
    
    // Stop any existing connection first
    client.stop();
    
    // Try DNS resolution first to see if that's the issue
    // DEBUG: This might hang
    IPAddress serverIP;
    // Try to resolve hostname
    if (WiFi.hostByName(host, serverIP))
    {
        // DNS worked, try connecting to IP
        int result = client.connect(serverIP, port);
        if (result == 1)
        {
            return true;
        }
        setError("Connect to IP failed");
        return false;
    }
    
    // DNS failed, try direct hostname connect anyway
    setError("DNS resolution failed");
    unsigned long startTime = millis();
    int result = client.connect(host, port);
    unsigned long elapsed = millis() - startTime;
    
    if (result == 1)
    {
        return true;
    }
    else
    {
        // Connection failed
        if (elapsed > 10000)
        {
            setError("Connection timeout");
        }
        else
        {
            setError("Failed to connect to server");
        }
        return false;
    }
}

bool GopherClient::sendRequest(const char *selector)
{
    if (!client.connected())
    {
        setError("Not connected");
        return false;
    }

    // Send selector (empty string for root directory)
    if (selector && strlen(selector) > 0)
    {
        client.print(selector);
    }

    // Send CRLF to complete request
    client.print("\r\n");
    client.flush();

    return true;
}

int GopherClient::receiveLine(char *buffer, int maxLen)
{
    if (!buffer || maxLen <= 0)
    {
        return -1;
    }

    if (!client.connected())
    {
        return 0;
    }

    if (checkTimeout())
    {
        setError("Connection timeout");
        close();
        return -1;
    }

    // Wait briefly for data
    int retries = 0;
    while (!client.available() && client.connected() && retries < 100)
    {
        delay(10);
        retries++;
        if (checkTimeout())
        {
            setError("Connection timeout");
            close();
            return -1;
        }
    }

    if (!client.available())
    {
        // No data available, but still connected
        if (!client.connected())
        {
            return 0;
        }
        return 0;
    }

    // Read line until \n or maxLen
    int bytesRead = 0;
    while (bytesRead < maxLen - 1 && client.available())
    {
        char c = client.read();
        
        if (c == '\n')
        {
            // End of line
            buffer[bytesRead] = '\0';
            
            // Remove trailing \r if present
            if (bytesRead > 0 && buffer[bytesRead - 1] == '\r')
            {
                buffer[bytesRead - 1] = '\0';
            }
            
            return bytesRead;
        }
        else if (c != '\r')  // Skip \r, we'll handle it at end
        {
            buffer[bytesRead++] = c;
        }
    }

    buffer[bytesRead] = '\0';
    return bytesRead;
}

bool GopherClient::isConnected()
{
    return client.connected();
}

void GopherClient::close()
{
    if (client.connected())
    {
        client.stop();
    }
}

const char *GopherClient::getLastError()
{
    return lastError;
}

void GopherClient::setError(const char *error)
{
    strncpy(lastError, error, sizeof(lastError) - 1);
    lastError[sizeof(lastError) - 1] = '\0';
}

bool GopherClient::checkTimeout()
{
    if (millis() - connectTime > GOPHER_TIMEOUT)
    {
        timedOut = true;
        return true;
    }
    return false;
}

// Parse a Gopher menu line
// Format: <type><text>\t<selector>\t<host>\t<port>\r\n
bool parseGopherLine(
    const char *line,
    char *type,
    char *text, int textMaxLen,
    char *selector, int selectorMaxLen,
    char *host, int hostMaxLen,
    uint16_t *port)
{
    if (!line || !type || !text || !selector || !host || !port)
    {
        return false;
    }

    // Initialize outputs
    *type = '\0';
    text[0] = '\0';
    selector[0] = '\0';
    host[0] = '\0';
    *port = 0;

    // Check for minimum length (at least type character)
    int len = strlen(line);
    if (len == 0)
    {
        return false;
    }

    // Extract type (first character)
    *type = line[0];

    // Find tab positions
    const char *tab1 = strchr(line, '\t');
    if (!tab1)
    {
        // No tabs - treat entire line after type as display text
        strncpy(text, line + 1, textMaxLen - 1);
        text[textMaxLen - 1] = '\0';
        return true;  // Valid info line
    }

    // Extract display text (between type and first tab)
    int textLen = tab1 - (line + 1);
    if (textLen > textMaxLen - 1)
        textLen = textMaxLen - 1;
    strncpy(text, line + 1, textLen);
    text[textLen] = '\0';

    // Find second tab (after selector)
    const char *tab2 = strchr(tab1 + 1, '\t');
    if (!tab2)
    {
        // Only one tab - extract selector
        strncpy(selector, tab1 + 1, selectorMaxLen - 1);
        selector[selectorMaxLen - 1] = '\0';
        return true;
    }

    // Extract selector (between first and second tab)
    int selectorLen = tab2 - (tab1 + 1);
    if (selectorLen > selectorMaxLen - 1)
        selectorLen = selectorMaxLen - 1;
    strncpy(selector, tab1 + 1, selectorLen);
    selector[selectorLen] = '\0';

    // Find third tab (after host)
    const char *tab3 = strchr(tab2 + 1, '\t');
    if (!tab3)
    {
        // Only two tabs - extract host
        strncpy(host, tab2 + 1, hostMaxLen - 1);
        host[hostMaxLen - 1] = '\0';
        return true;
    }

    // Extract host (between second and third tab)
    int hostLen = tab3 - (tab2 + 1);
    if (hostLen > hostMaxLen - 1)
        hostLen = hostMaxLen - 1;
    strncpy(host, tab2 + 1, hostLen);
    host[hostLen] = '\0';

    // Extract port (after third tab)
    *port = (uint16_t)atoi(tab3 + 1);

    return true;
}

// Check if line is the Gopher terminator
bool isGopherTerminator(const char *line)
{
    return (line && strcmp(line, ".") == 0);
}
