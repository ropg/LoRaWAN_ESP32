#ifndef LoRaWAN_ESP32_h
#define LoRaWAN_ESP32_h

// Uncomment this is you do not want to compile in the storing/managing of provisioning data
// #define PERSIST_LOAD_SAVE_SESSION_ONLY

#define MAX_BAND_NAME_LEN   (10)

#include <RadioLib.h>

class NodePersistence {

  public:

    /**
     * @brief persist.loadSession hooks the node up to persistent storage and
     *        restores session data and nonces.
     *
     * Registers the RadioLib buffer callbacks, so that from then on the node
     * itself saves its session to RTC RAM (survives deep sleep) and its
     * nonces to RTC RAM and NVS flash (survive reset and power loss). Then
     * restores the session if waking up from sleep, or at least the nonces
     * (to be able to start a new session) if fresh boot.
     *
     * Call after node->beginOTAA(), which clears whatever was restored.
     *
     * @param node  Pointer to LoRaWANNode instance.
     * @return      `true` if session data restored, `false` if this was a fresh
     *              boot, nonces or no nonces.
    */
    bool loadSession(LoRaWANNode* node);

    /**
     * @brief persist.saveSession makes sure the nonces are stored in NVS flash.
     *
     * The node already saves its session and nonces through the callbacks
     * registered by loadSession, so calling this before deep sleep is not
     * strictly needed, but it doesn't hurt: flash is only written if the data
     * changed.
     *
     * @param node Pointer to LoRaWANNode instance.
     * @return `true` if successfully saved, `false` if there was a problem.
     */
    bool saveSession(LoRaWANNode* node);

#ifndef PERSIST_LOAD_SAVE_SESSION_ONLY 

    /**
     * @brief persist.setConsole selects the Stream device on which the
     *        provisioning dialog takes place.
     * @param console Stream instance
     *
     * Set this to USBserial if your board uses the ESP32s built-in USB serial.
    */
    void setConsole(Stream& newConsole);

    /**
     * @brief persist.isProvisioned tells whether or not there's stored
     *        and complete provisioning information.
     *
     * Also copies the provisioning information from flash to the internal
     * buffer, where it can be retrieved by the getXXX functions. The data these
     * return can only be considered valid if persist.isProvisioned() returned
     * true.
     *
     * @return `true` is there is a complete set of provisioning information 
    */
    bool isProvisioned();

    /**
     * @brief persist.manage is the workhorse of the state persistence. It
     *        returns a pointer to a new, fully provisioned and (hopefully)
     *        joined LoRaWANNode instance.
     *
     * Use node->isActivated() to find out if joining succeeded.
     *
     * If no provisioning information is found in flash, the user is prompted to
     * enter this via de serial console. Since that essentially halts the system
     * if there's nobody at the serial port, use `persist.isProvisioned()`
     * before calling `persist.manage()` if that's not what you want.
     *
     * @param   phy       Pointer to PhysicalLayer instance to be used. (Usually
     *                    &radio)
     * @param   autoJoin  Whether to try joining or just return a node pointer
     *                    with the right band and subBand configured. (Default
     *                    is to try joining)
     * @return            Pointer to the newly created LoRaWANNode instance
     */
    LoRaWANNode* manage(PhysicalLayer* phy, bool autoJoin = true);

    /**
     * @brief persist.wipe wipes all the stored LoRaWAN provisioning and session
     *        information from flash.
     */
    void wipe();

    /**
     * @brief persist.provision without any arguments asks user for endpoint
     *        provisioning information on serial console and saves it to flash.
     *
     * The serial dialog will only accept valid parameters (e.g. for band).
     * Serial dialog is endless until properly completed: that is, questions
     * will be repeated until the answer is acceptable.
     *
     * @return Presently always returns `true`
     */
    bool provision();

    /**
     * @brief persist.provision can also take the provisioning data as arguments
     *        and store it in flash.
     *
     * @param band The LoRaWAN band as text, so "EU868", not &EU868. 
     * @param subBand The sub-band within the LoRaWAN band to use, zero if none.
     * @param joinEUI The JoinEUI (Join Identifier) for the node.
     * @param devEUI The DevEUI (Device Identifier) for the node.
     * @param appKey The application key for the node.
     * @param nwkKey The network key for the node.
     * @return `false` if band does not specify a valid band, true otherwise.
     */
    bool provision(
      const char* band,
      const uint8_t subBand,
      const uint64_t joinEUI,
      const uint64_t devEUI,
      const uint8_t* appKey,
      const uint8_t* nwkKey
    );

    /*
      These will only hold valid data after you have called isProvisioned()
      and it has returned `true`
    */
    char* getBand();
    uint8_t getSubBand();
    uint64_t getJoinEUI();
    uint64_t getDevEUI();
    uint8_t* getAppKey();
    uint8_t* getNwkKey();

    /**
     * @brief persist.bandToPtr turns a textual representation of a LoRaWAN band
     *        into its pointer. Returns `nullptr` if not a valid band name.
     *
     * You could use this to check if band name is valid if your device provides
     * an alternative interface for provisioning.
     *
     * @param band    The band name, e.g. "EU868"
     * @return        Pointer to the LoRaWANBand_t struct with band information
     */
    const LoRaWANBand_t* bandToPtr(const char* band);

    /**
     * @brief persist.numberOfBands returns the number of LoRaWAN bands
     *        currently supported.
     *
     * Can be used in conjunction with bandName to get a list of band names,
     * which could be used to populate selection dialogs, etc. 
     *
     * @return The number of bands
    */
    uint16_t numberOfBands();

    /**
     * @brief persist.bandName returns char* for the name of the LoRaWAN band
     *        indicated by the number.
     *
     * Number from zero to one less than the number returned by
     * `numberOfBands()`
     *
     * @return char* of name, or `nullptr` if number out of range
    */
    const char* bandName(uint16_t number);

  private:

    char band[MAX_BAND_NAME_LEN + 1];
    uint8_t subBand;
    uint64_t joinEUI;
    uint64_t devEUI;
    uint8_t appKey[16];
    uint8_t nwkKey[16];
    Stream* console = &Serial;
    bool parseHexString(int num_bytes, const char* input_str, uint8_t* data);
    bool parseHexToUint64(const char* input_str, uint64_t& result);
    String getStringFromConsole();

#endif  // PERSIST_LOAD_SAVE_SESSION_ONLY 

};

extern NodePersistence persist;

#endif
