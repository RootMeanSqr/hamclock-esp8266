/* handle remote firmware updating
 */

#include <ESP8266httpUpdate.h>
#include <WiFiUdp.h>


#include "HamClock.h"

#if defined(_IS_ESP8266)
#include <Updater.h>
#include <WiFiClientSecure.h>
#include "ota_pubkey.h"
#endif

// host that serves our updates, plain http. this is separate from backend_host, which only provides data.
static const char ota_host[] = "hamclock.sixrf.dev";
#define OTA_PORT        80

// pages that name the newest version on the first line, followed by a list of changes.
// release candidates use their own page so they are never offered to normal versions.
static const char v_page[] PROGMEM = "/version.txt";
static const char v_rc_page[] PROGMEM = "/version-rc.txt";


#define ASK_TO          60000U                          // ask timeout, millis()
#define BOX_W           120                             // box width
#define BOX_H           40                              // box height
#define INDENT          20                              // indent
#define Q_Y             40                              // question y
#define LH              30                              // line height
#define BOX_Y           (Q_Y+LH)                        // yes/no boxes y
#define INFO_Y          (BOX_Y+2*LH)                    // first info y

#define PBAR_INDENT     30                              // left and right indent
#define PBAR_H          30                              // progress bar height
#define PBAR_W          (tft.width()-2*PBAR_INDENT)     // progress bar width

static uint16_t pbar_x0, pbar_y0;                       // lower left of progress bar


#if defined(_IS_ESP8266)

#define FLASHBPS        60000                           // approx flash rate, b/s

/* called by ESPhttpUpdate during download with bytes so far and total.
 */
static void onProgressCB (int sofar, int total)
{
    if (sofar > 49*total/50) {
        // report estimate for overwrite program -- can't run then!
        tft.setCursor (pbar_x0+PBAR_W/2, pbar_y0-3);
        tft.printf (_FX(" ... about %d more seconds ... "), total/FLASHBPS);
    } else {
        // progressively fill to half
        tft.drawRect (pbar_x0, pbar_y0-PBAR_H, PBAR_W, PBAR_H, RA8875_WHITE);
        int w = sofar*PBAR_W/total/2;
        if (w > 0)              // avoid 0-width bug
            tft.fillRect (pbar_x0, pbar_y0-PBAR_H, w, PBAR_H, RA8875_WHITE);
    }
}

#else

/* called by ESPhttpUpdate during download with bytes so far and total.
 */
static void onProgressCB (int sofar, int total)
{
    tft.drawRect (pbar_x0, pbar_y0-PBAR_H, PBAR_W, PBAR_H, RA8875_WHITE);
    tft.fillRect (pbar_x0, pbar_y0-PBAR_H, sofar*PBAR_W/total, PBAR_H, RA8875_WHITE);
    checkWebServer (true);
}

#endif




// components of a version string such as 3.11, 3.11.1 or 3.12rc1, most significant first
#define N_VPARTS        4                               // major, minor, patch, rc
#define VPART_NORC      9999                            // rc value if not a candidate, ie, newer than any rc

/* crack the given version string into its numeric parts.
 * return whether the entire string is a well-formed version.
 */
static bool crackVersion (const char *str, int parts[N_VPARTS])
{
    parts[2] = 0;
    parts[3] = VPART_NORC;

    for (int i = 0; i < N_VPARTS; i++) {

        // require 1-4 digits
        int n_digits = 0;
        int value = 0;
        while (isdigit((uint8_t)*str) && ++n_digits <= 4)
            value = 10*value + (*str++ - '0');
        if (n_digits < 1 || n_digits > 4)
            return (false);
        parts[i] = value;

        // what comes next, if anything
        if (*str == '\0')
            return (i >= 1);
        if (*str == '.' && i < 2)
            str += 1;
        else if (str[0] == 'r' && str[1] == 'c' && (i == 1 || i == 2)) {
            str += 2;
            i = 2;                                      // rc is next
        } else
            return (false);
    }

    return (false);
}

/* return whether version string a is newer than b, false if either is malformed.
 */
static bool versionIsNewer (const char *a, const char *b)
{
    int a_parts[N_VPARTS], b_parts[N_VPARTS];
    if (!crackVersion (a, a_parts) || !crackVersion (b, b_parts))
        return (false);

    for (int i = 0; i < N_VPARTS; i++)
        if (a_parts[i] != b_parts[i])
            return (a_parts[i] > b_parts[i]);

    return (false);
}

/* connect to ota_host, request the version page and read the first line, which is the newest version.
 * return whether ok, if so client is ready to read the list of changes.
 */
static bool openVersionPage (WiFiClient &client, char line[], uint16_t line_len)
{
    const char *page = strstr (hc_version, "rc") ? v_rc_page : v_page;

    Serial.printf (_FX("%s%s\n"), ota_host, _FX_helper(page));
    if (!wifiOk() || !client.connect (ota_host, OTA_PORT)) {
        Serial.println (F("Version connection failed"));
        return (false);
    }
    resetWatchdog();

    // query page
    httpHCPGET (client, ota_host, page);

    // skip header. N.B. don't use the short form because it would erase remote_addr
    if (!httpSkipHeader (client, NULL, NULL, 0)) {
        Serial.println (F("Version query header is short"));
        return (false);
    }

    // next line is new version number
    if (!getTCPLine (client, line, line_len, NULL)) {
        Serial.println (F("Version query timed out"));
        return (false);
    }

    return (true);
}


/* return whether a new version is available.
 * if so pass back the name in new_ver[new_verl]
 * default no if error.
 */
bool newVersionIsAvailable (char *new_ver, uint16_t new_verl)
{
  #if defined(_IS_ESP8266)

    WiFiClient v_client;
    char line[100];
    bool found_newer = false;

    if (openVersionPage (v_client, line, sizeof(line))) {
        // N.B. an error page is not a valid version so it is never newer
        Serial.printf (_FX("found version %s\n"), line);
        if (versionIsNewer (line, hc_version)) {
            found_newer = true;
            snprintf (new_ver, new_verl, "%s", line);
        }
    }

    // finished with connection
    v_client.stop();

    return (found_newer);

  #else

    // we only publish updates for the ESP8266
    (void) new_ver;
    (void) new_verl;
    return (false);

  #endif
}

/* ask and return whether to install the given (presumably newer) version.
 * default no if trouble of no user response.
 */
bool askOTAupdate(char *new_ver)
{
    // prep
    eraseScreen();
    hideClocks();
    selectFontStyle (BOLD_FONT, SMALL_FONT);
    tft.setTextColor (RA8875_WHITE);
    char line[128];

    // ask whether to install
    tft.setCursor (INDENT, Q_Y);
    snprintf (line, sizeof(line), _FX("New version %s is available. Update now?  ... "), new_ver);
    tft.print (line);
    uint16_t count_x = tft.getCursorX();
    uint16_t count_y = tft.getCursorY();
    uint8_t count_s = ASK_TO/1000U;
    tft.print(count_s);

    // draw yes/no boxes
    SBox no_b =  {INDENT, BOX_Y, BOX_W, BOX_H};
    SBox yes_b = {(uint16_t)(tft.width()-INDENT-BOX_W), BOX_Y, BOX_W, BOX_H};
    bool active_yes = false;
    drawStringInBox ("No", no_b, !active_yes, RA8875_WHITE);
    drawStringInBox ("Yes", yes_b, active_yes, RA8875_WHITE);

    // prep for potentially long wait
    closeDXCluster();           // prevent inbound msgs from clogging network
    closeGimbal();              // avoid dangling connection

    // list changes
    WiFiClient v_client;
    uint16_t liney = INFO_Y;
    selectFontStyle (LIGHT_FONT, SMALL_FONT);
    if (openVersionPage (v_client, line, sizeof(line))) {

        // remaining lines are changes, reserce last for 'more info' message if all won't fit
        while (getTCPLine (v_client, line, sizeof(line), NULL)) {
            liney += LH;
            tft.setCursor (INDENT, liney);
            if (liney >= tft.height()-LH) {
                tft.print(F("    for more information see github.com/RootMeanSqr/hamclock-esp8266"));
                break;
            }
            (void) maxStringW (line, tft.width()-2*INDENT);
            tft.print(line);
        }
    }
    v_client.stop();

    // wait for response or time out
    selectFontStyle (BOLD_FONT, SMALL_FONT);
    drainTouch();
    uint32_t t0 = millis();
    Serial.println (F("Waiting for update y/n ..."));
    while (count_s > 0) {

        // update countdown
        wdDelay(100);
        if (timesUp(&t0,1000)) {
            tft.fillRect (count_x, count_y-30, 60, 40, RA8875_BLACK);
            tft.setCursor (count_x, count_y);
            tft.print(--count_s);
        }

        // switch active button if type tab or accept current if Enter or bale if esc
        char c = tft.getChar(NULL,NULL);
        if (c == '\t') {
            active_yes = !active_yes;
            drawStringInBox ("Yes", yes_b, active_yes, RA8875_WHITE);
            drawStringInBox ("No", no_b, !active_yes, RA8875_WHITE);
        } else if (c == 27) {
            return (false);
        } else if (c == '\r' || c == '\n') {
            return (active_yes);
        }

        // check buttons
        SCoord s;
        if (readCalTouchWS(s) != TT_NONE) {
            if (inBox (s, yes_b)) {
                drawStringInBox ("Yes", yes_b, true, RA8875_WHITE);
                return (true);
            }
            if (inBox (s, no_b)) {
                drawStringInBox ("No", no_b, false, RA8875_WHITE);
                return (false);
            }
        }
    }

    // if get here we timed out
    return (false);
}

/* reload HamClock with the given version.
 * we never return regardless of success or fail.
 */
void doOTAupdate(const char *newver)
{
    Serial.println (F("Begin download"));

    // inform user
    eraseScreen();
    selectFontStyle (BOLD_FONT, SMALL_FONT);
    tft.setCursor (0, 100);
    tft.setTextColor (RA8875_WHITE);
    tft.println (F("  Performing remote update..."));
    tft.println (F("  Do not interrupt power or network during this process."));
    tft.println();

    // save cursor as progress bar location
    pbar_x0 = tft.getCursorX() + PBAR_INDENT;
    pbar_y0 = tft.getCursorY();

    // connect progress callback
    ESPhttpUpdate.onProgress (onProgressCB);

  #if defined(_IS_ESP8266)
    // only accept an image signed with our private key.
    // N.B. do this here, not with the core's public.key build option, because that permanently costs 6 KB of heap.
    static BearSSL::PublicKey pubkey (ota_pubkey);
    if (!pubkey.isRSA())
        fatalError (_FX("Update failed: bad public key"));
    static BearSSL::HashSHA256 hash;
    static BearSSL::SigningVerifier verifier (&pubkey);
    Update.installSignature (&hash, &verifier);
    Serial.printf (_FX("OTA: free heap %u\n"), ESP.getFreeHeap());
  #endif

    // build url
    resetWatchdog();
    WiFiClient client;
    char url[200];
    snprintf (url, sizeof(url), _FX("http://%s/ham/HamClock/ESPHamClock-%s.ino.bin"), ota_host, newver);
    Serial.println (url);

    // go
    t_httpUpdate_return ret = ESPhttpUpdate.update(client, url);
    resetWatchdog();

    // show error message and exit
    switch (ret) {
    case HTTP_UPDATE_FAILED:
        fatalError (_FX("Update failed: Error %d\n%s\n"),
                        ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str());
        break;

    case HTTP_UPDATE_NO_UPDATES:
        fatalError (_FX("No updates found"));
        break;

    case HTTP_UPDATE_OK:
        fatalError (_FX("Update Ok??"));
        break;

    default:
        fatalError (_FX("Unknown failure code: "));
        tft.println (ret);
        break;
    }
}
