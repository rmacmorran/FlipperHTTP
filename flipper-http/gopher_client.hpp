/* gopher_client.hpp - Gopher Protocol Support for FlipperHTTP
Author: rmacmorran (based on FlipperHTTP by JBlanked)
Github: https://github.com/rmacmorran/FlipperHTTP
Info: Implements Gopher protocol (RFC 1436) for browsing Gopherspace
Created: 2025-12-04
*/

#pragma once
#include <Arduino.h>

#ifndef BOARD_BW16
#include <WiFi.h>
#else
#include <WiFiNINA.h>
#endif

#define GOPHER_DEFAULT_PORT 70
#define GOPHER_BUFFER_SIZE 512
#define GOPHER_TIMEOUT 10000  // 10 second timeout

class GopherClient
{
public:
    GopherClient();
    ~GopherClient();

    // Connect to Gopher server
    bool connect(const char *host, uint16_t port = GOPHER_DEFAULT_PORT);

    // Send Gopher request (selector + CRLF)
    bool sendRequest(const char *selector);

    // Receive response line by line
    // Returns number of bytes read, 0 if no more data, -1 on error
    int receiveLine(char *buffer, int maxLen);

    // Check if connection is still active
    bool isConnected();

    // Close connection
    void close();

    // Get last error message
    const char *getLastError();

private:
#ifndef BOARD_BW16
    WiFiClient client;
#else
    WiFiClient client;
#endif
    char lastError[128];
    unsigned long connectTime;
    bool timedOut;

    void setError(const char *error);
    bool checkTimeout();
};

// Gopher menu item types (from RFC 1436)
enum GopherType
{
    GOPHER_TYPE_FILE = '0',       // Text file
    GOPHER_TYPE_DIRECTORY = '1',  // Directory/menu
    GOPHER_TYPE_ERROR = '3',      // Error
    GOPHER_TYPE_BINHEX = '4',     // BinHex Macintosh file
    GOPHER_TYPE_DOS_BIN = '5',    // DOS binary archive
    GOPHER_TYPE_UUENCODED = '6',  // Unix uuencoded file
    GOPHER_TYPE_SEARCH = '7',     // Index-Search server
    GOPHER_TYPE_TELNET = '8',     // Telnet session
    GOPHER_TYPE_BINARY = '9',     // Binary file
    GOPHER_TYPE_GIF = 'g',        // GIF image
    GOPHER_TYPE_IMAGE = 'I',      // Image file
    GOPHER_TYPE_INFO = 'i',       // Information line (non-selectable)
};

// Parse a Gopher menu line
// Format: <type><text>\t<selector>\t<host>\t<port>
// Returns true if valid menu line, false otherwise
bool parseGopherLine(
    const char *line,
    char *type,
    char *text, int textMaxLen,
    char *selector, int selectorMaxLen,
    char *host, int hostMaxLen,
    uint16_t *port);

// Check if a line is the Gopher terminator (".")
bool isGopherTerminator(const char *line);
